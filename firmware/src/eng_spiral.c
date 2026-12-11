/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 SPIRAL contributors */
/* SPIRAL: the firmware's own voice, made for industrial sounds.
 *
 * Two-operator FM with a feedback loop, a fast pitch drop at the note's start and a noise
 * source, through a low-pass filter, a drive stage and a DC blocker. One structure, two
 * characters:
 *   - with RATIO below 2, DROP and GRIT up it is the growling bass and the muted guitar chug:
 *     the pitch falls into the note (a pick, a palm mute) and the feedback makes the FM rasp;
 *   - with RATIO above 2.5 and NOISE up it is metal: hits, clangs, sirens and industrial noise.
 *
 * Parameters (EDIT 1 / EDIT 2):
 *   RATIO  modulator : carrier, 0.5 .. 8.0
 *   FM     modulation index: the modulator bends the carrier's phase, 0 = a plain sine
 *   FB     feedback: the carrier's own last sample bends its phase (growl, rasp; it saturates)
 *   TONE   low-pass cutoff after the mix
 *   GRIT   drive into a soft clipper (a tanh table): 0 = clean, 127 = about 8x, hard
 *   DROP   the pitch drop at the note's start, up to about three octaves, gone in ~60 ms
 *   SUB    a sine one octave down (Q15 level)
 *   NOISE  white noise mixed in (metal, breath, air)
 *
 * The track's FLT moves TONE, SHP moves FM, PIT the key. State: s[0] s[1] the filter,
 * s[2] the feedback sample, s[3] the pitch drop (Q15), s[4] the noise generator,
 * s[5] s[6] the DC blocker; ph[0] the carrier, ph[1] the modulator, ph[2] the sub. */
static void spiral_note_on(track_t *t, voice_t *v)
{
    uint32_t seed = (v->note + 1u) * 0x9E3779B9u ^ (uint32_t)v->fine * 0x85EBCA6Bu;   /* UNISON: each its own */
    (void)t;
    v->ph[0] = 0;
    v->ph[1] = 0;
    v->ph[2] = 0;
    v->s[0] = v->s[1] = 0;                  /* the filter */
    v->s[2] = 0;                            /* the feedback sample */
    v->s[3] = 32767;                        /* the pitch drop: full depth, then down */
    v->s[4] = (int32_t)(seed ? seed : 1u);
    v->s[5] = v->s[6] = 0;                  /* the DC blocker */
}

static void spiral_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int32_t ratio = 16384 + (int32_t)p[P_E0] * 3870;          /* Q16, 0.5 .. 8.0 */
    int32_t fmi = (int32_t)p[P_E1] * 258;                     /* Q16 of the phase's share, 0 .. 32766 */
    int32_t fbq = (int32_t)p[P_E2] * 193;                     /* Q16, 0 .. 24511 (it saturates earlier) */
    int32_t grit = 4096 + (int32_t)p[P_E4] * 226;             /* Q12, 1x .. 8x */
    int32_t drop = (int32_t)p[P_E5] * 6;                      /* 1/16 st of drop at full depth, 0 .. 762 */
    int32_t sub = (int32_t)p[P_E6] * 258;                     /* Q15 */
    int32_t nz = (int32_t)p[P_E7] * 129;                      /* Q15 of half-scale noise */
    uint32_t ph0 = v->ph[0], ph1 = v->ph[1], ph2 = v->ph[2], i;
    int32_t ic1 = v->s[0], ic2 = v->s[1], fb = v->s[2], pe = v->s[3], rng = v->s[4];
    int32_t x1 = v->s[5], hp = v->s[6], inc2 = (int32_t)(m->inc >> 1);
    uint32_t inc = m->inc, incm = mulq16((int32_t)(inc >> 1), (uint32_t)ratio) << 1;
    tsvf_t fl;
    tsvf_coef_k(&fl, clamp((int32_t)clamp(p[P_E3], 0, 127) * 256 + m->cutoff, 0, 127 << 8),
                8192 - 1200);                                 /* a gentle resonance: it shapes, it does not ring */
    for (i = 0; i < n; i++) {
        uint32_t ci;
        int32_t mod, car, y, d;
        if (drop) {                                           /* the pitch drop: ~60 ms to nothing */
            pe -= pe >> 9;
            ci = pitch_inc((uint32_t)clamp((int32_t)m->pitch16 + ((pe * drop) >> 15), 0, 2047));
        } else {
            ci = inc;
        }
        mod = sine_i(ph1);
        ph1 += incm;
        /* the modulator and the feedback bend the carrier's phase; the feedback is clamped so
         * a hard FB rasps instead of hissing into noise (its own table lookup saturates) */
        car = sine_i(ph0 + (uint32_t)mulq16(mod, (uint32_t)fmi)
                     + (uint32_t)mulq16(clamp(fb, -29491, 29491), (uint32_t)fbq));
        ph0 += ci;
        fb = car;
        y = car;
        if (nz) {
            int32_t w = (int32_t)(noise32(&rng) >> 17) - 16384;
            y += mulq15(w, nz);
        }
        if (sub) {
            ph2 += (uint32_t)inc2;
            y += mulq15(osc_sine(ph2), sub);
        }
        y = tsvf_lp(&fl, clamp(y, -32767, 32767), &ic1, &ic2);
        if (grit > 4096)
            y = softclip((y * grit) >> 12);                   /* into the table: a saturated rasp */
        /* a DC blocker (~12 Hz): FM and the clipper leave an offset that would eat the headroom */
        d = y - x1;
        hp = clamp(d + ((hp * 32500) >> 15), -32767, 32767);
        x1 = y;
        out[i] += voice_amp(clamp(hp, -32767, 32767), m, i);
    }
    v->ph[0] = ph0;
    v->ph[1] = ph1;
    v->ph[2] = ph2;
    v->s[0] = ic1;
    v->s[1] = ic2;
    v->s[2] = clamp(fb, -29491, 29491);
    v->s[3] = pe;
    v->s[4] = rng;
    v->s[5] = x1;
    v->s[6] = hp;
}

/* {RATIO, FM, FB, TONE, GRIT, DROP, SUB, NOISE} */
static const preset_t SPIRAL_PRESETS[] = {
    /* the basses: mono, the drop is the pick, the feedback the rasp */
    {"RUST BASS", {16, 74, 30, 74, 22, 14, 26, 0}, {1, 62, 96, 34}, 0, 1, FX(18, 0, 0, 10), PAT(14)},
    {"PIG IRON", {11, 96, 54, 60, 44, 22, 8, 4}, {0, 55, 90, 28}, 0, 1, FX(30, 0, 0, 8), PAT(15)},
    {"SUBFLOOR", {8, 44, 10, 44, 10, 0, 84, 0}, {2, 90, 127, 40}, 0, 1, FX(10, 0, 0, 0), PAT(16)},
    /* the guitars: a pick and a palm mute are the drop, GRIT is the amp */
    {"CHUG", {13, 92, 66, 68, 78, 34, 0, 8}, {0, 44, 40, 22}, 0, 1, FX(46, 0, 6, 12), PAT(15)},
    {"RIFF", {19, 106, 74, 84, 92, 18, 0, 12}, {2, 62, 70, 30}, 0, 1, FX(52, 0, 10, 14), PAT(15)},
    {"SCRAPE", {26, 88, 48, 96, 110, 10, 0, 34}, {6, 78, 44, 46}, 0, 0, FX(38, 20, 14, 26), PAT(18)},
    /* the leads: growls and sirens */
    {"SIREN", {9, 100, 40, 92, 58, 96, 0, 10}, {0, 80, 100, 40}, 0, 1, FX(28, 24, 26, 40), PAT(18)},
    {"RIOT", {33, 112, 60, 108, 104, 30, 12, 20}, {4, 96, 90, 34}, 0, 0, FX(40, 16, 20, 30), PAT(18)},
    {"WIRE", {52, 84, 36, 116, 64, 0, 0, 46}, {10, 90, 60, 60}, 0, 0, FX(24, 40, 30, 50), PAT(18)},
    /* metal: hits and clangs, played from the keys or a drum pattern */
    {"SHEET", {44, 120, 30, 104, 70, 74, 0, 96}, {0, 40, 0, 30}, 0, 0, FX(20, 0, 24, 44), PAT(17)},
    {"ANVIL", {29, 116, 88, 78, 120, 60, 30, 60}, {0, 50, 10, 26}, 0, 0, FX(50, 0, 12, 30), PAT(17)},
    {"GLASS", {47, 70, 0, 120, 0, 0, 0, 0}, {30, 100, 100, 80}, 0, 0, FX(0, 60, 40, 70), PAT(19)},
};

static const engine_t ENG_SPIRAL = {
    .name = "SPIRAL",
    .page_title = {"OP", "GRIT"},
    .edit = {
        {"RATIO", F_PCT, 0, 127, 16, 0, 0},
        {"FM", F_PCT, 0, 127, 74, 0, 0},
        {"FB", F_PCT, 0, 127, 0, 0, 0},
        {"TONE", F_CUTOFF, 0, 127, 100, 0, 0},
        {"GRIT", F_PCT, 0, 127, 0, 0, 0},
        {"DROP", F_PCT, 0, 127, 0, 0, 0},
        {"SUB", F_PCT, 0, 127, 0, 0, 0},
        {"NOISE", F_PCT, 0, 127, 0, 0, 0},
    },
    .presets = SPIRAL_PRESETS,
    .npresets = NELEM(SPIRAL_PRESETS),
    .note_on = spiral_note_on,
    .render = spiral_render,
    .knob = {P_E0, P_E1, P_E2, P_REL},
    .keep = 0x63,                /* filter and DC blocker: a retrigger does not click */
};
