/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 SPIRAL contributors */
/* A standalone host for SPIRAL (firmware/src/eng_spiral.c): renders every factory sound through one
 * fixed phrase on a minimal track, voice and envelope, and prints a stable line per sound:
 *
 *   <index> <name> peak <peak> rms <rms> dc <dc> hash <FNV-1a 64>
 *
 * tests/run.sh compares the lines with tests/golden.txt, so an unintended change of a sound fails a
 * build. --wav DIR also writes one 16-bit WAV per sound (for listening and for the spectral checks in
 * tools/sound_report.py).
 *
 *   cc -O2 -std=c99 -I <dir with fe_tables.h> -o spiral_host tests/spiral_host.c
 *   (fe_tables.h: <felucca>/firmware/engines/tools/gen_engine_tables.py)
 *   SPIRAL_ENGINE=<path to eng_spiral.c> picks another copy of the engine (default: ../firmware/src) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------- the host's part --- */
#define NVOICE 8
#define NPART 4
#include "fe_tables.h"
#include "felucca_engine.h"

enum { P_ATK, P_REL, P_FTYPE, P_E0, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_E7, P_COUNT };
typedef struct track {
    int16_t p[P_COUNT];
    voice_t v[NVOICE];
} track_t;
static track_t trk[NPART];

#include "dsp.c"
#ifndef SPIRAL_ENGINE
#define SPIRAL_ENGINE "../firmware/src/eng_spiral.c"
#endif
#include SPIRAL_ENGINE

#define NBLK 200                 /* 200 x CTL samples: about 145 ms at 44.1 kHz */
static uint32_t isqrt64(uint64_t x);

static uint32_t vage;
static int16_t wavbuf[NBLK * CTL];

static void voice_on(track_t *t, const engine_t *e, voice_t *v, uint32_t note, int32_t fine)
{
    int sounding = v->active && v->stage != 0;
    uint32_t ph0 = v->ph[0], ph1 = v->ph[1], ph2 = v->ph[2];
    int32_t s[8];
    memcpy(s, v->s, sizeof s);
    v->note = (uint8_t)note;
    v->vel = 100;
    v->gate = 1;
    v->active = 1;
    v->stage = 1;
    v->age = ++vage;
    v->pitch16 = v->pitch_cur = (int32_t)note * 16;
    v->fine = fine;
    if (!sounding)
        v->env = v->env_out = 0;
    e->note_on(t, v);
    if (sounding) {
        uint32_t k;
        v->ph[0] = ph0;
        v->ph[1] = ph1;
        v->ph[2] = ph2;
        for (k = 0; k < 8u; k++)
            if (k != 2u && k != 3u && (e->keep >> k & 1u))
                v->s[k] = s[k];
    }
}

/* a plain envelope, once per block: attack in 4 blocks, sustain 3/4, release by 1/16 a block */
static int32_t env_tick(voice_t *v)
{
    if (!v->active)
        return 0;
    switch (v->stage) {
    case 1:
        v->env += 1 << 22;
        if (v->env >= 1 << 24) {
            v->env = 1 << 24;
            v->stage = 2;
        }
        break;
    case 2:
        v->env -= (v->env - (3 << 22)) >> 3;
        break;
    case 3:
        v->env -= v->env >> 4;
        if (v->env < (1 << 24) / 1000) {
            v->env = 0;
            v->stage = 0;
            v->active = 0;
        }
        break;
    default:
        break;
    }
    return v->env >> 9;                                     /* Q15 */
}

/* the phrase: the root, then a fifth above it, the root again, a third up detuned, all released,
 * the tails; the filter opens and closes, the shape moves (a lower note for the metal sounds, so a
 * hit's drop and a bass's rasp both come through) */
static void render(const engine_t *e, const preset_t *pr, uint32_t *n_out, uint64_t *h_out,
                   int32_t *peak_out, int32_t *rms_out, int32_t *dc_out)
{
    track_t *t = &trk[0];
    int32_t out[CTL];
    int32_t last[NVOICE] = {0};
    uint32_t b, i, k, n = 0;
    uint64_t h = 14695981039346656037ull;
    int64_t sumsq = 0, sum = 0;
    int32_t peak = 0;
    memset(t, 0, sizeof *t);
    vage = 0;
    for (k = 0; k < 8u; k++)
        t->p[P_E0 + k] = pr->e[k];
    t->p[P_ATK] = pr->env[0];
    t->p[P_REL] = pr->env[3];
    for (b = 0; b < NBLK; b++) {
        if (b == 0)
            voice_on(t, e, &t->v[0], 45, 0);                 /* A2 */
        if (b == 24)
            voice_on(t, e, &t->v[1], 55, 21);
        if (b == 48)
            voice_on(t, e, &t->v[0], 45, 0);
        if (b == 72)
            voice_on(t, e, &t->v[2], 64, -19);
        if (b == 110)
            for (k = 0; k < NVOICE; k++)
                if (t->v[k].active) {
                    t->v[k].gate = 0;
                    t->v[k].stage = 3;
                }
        if (e->block)
            e->block(t);
        memset(out, 0, sizeof out);
        for (k = 0; k < NVOICE; k++) {
            voice_t *v = &t->v[k];
            vmod_t m;
            int32_t a;
            uint32_t base;
            if (!v->active)
                continue;
            a = env_tick(v);
            if (e->amp)
                a = e->amp(t, v, a);
            if (!v->active)
                continue;
            base = pitch_inc((uint32_t)clamp(v->pitch16, 0, 2047));
            memset(&m, 0, sizeof m);
            m.pitch16 = v->pitch16;
            m.inc = base + (uint32_t)((int32_t)(base >> 12) * v->fine);
            m.fine = v->fine;
            m.amp0 = last[k];
            m.amp1 = a;
            m.envq15 = a;
            m.cutoff = 0;
            m.shape = 64 << 8;
            last[k] = a;
            e->render(t, v, out, CTL, &m);
        }
        for (i = 0; i < CTL; i++) {
            uint32_t x = (uint32_t)out[i];
            int32_t a = out[i] < 0 ? -out[i] : out[i];
            for (k = 0; k < 4u; k++) {
                h ^= (x >> (8u * k)) & 0xFFu;
                h *= 1099511628211ull;
            }
            if (a > peak)
                peak = a;
            if (n < NBLK * CTL) {
                int32_t s = out[i] > 32767 ? 32767 : out[i] < -32768 ? -32768 : out[i];
                wavbuf[n++] = (int16_t)s;
                sum += s;
                sumsq += (int64_t)s * s;
            }
        }
    }
    *n_out = n;
    *h_out = h;
    *peak_out = peak;
    *rms_out = n ? (int32_t)isqrt64((uint64_t)(sumsq / (int64_t)n)) : 0;
    *dc_out = n ? (int32_t)(sum / (int64_t)n) : 0;
}

static uint32_t isqrt64(uint64_t x)
{
    uint64_t r = 0, b = 1ull << 62;
    while (b > x)
        b >>= 2;
    while (b) {
        if (x >= r + b) {
            x -= r + b;
            r = (r >> 1) + b;
        } else {
            r >>= 1;
        }
        b >>= 2;
    }
    return (uint32_t)r;
}

static void put16(FILE *f, uint16_t v) { fputc((int)(v & 0xFF), f); fputc((int)(v >> 8), f); }
static void put32(FILE *f, uint32_t v)
{
    put16(f, (uint16_t)(v & 0xFFFF));
    put16(f, (uint16_t)(v >> 16));
}

/* 16-bit mono, the board's rate (FS) */
static void write_wav(const char *dir, const char *name, const int16_t *s, uint32_t n)
{
    char path[512];
    FILE *f;
    uint32_t bytes = n * 2u, i;
    snprintf(path, sizeof path, "%s/%s.wav", dir, name);
    f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "cannot write %s\n", path);
        return;
    }
    fwrite("RIFF", 1, 4, f);
    put32(f, 36u + bytes);
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16u);
    put16(f, 1u);                                            /* PCM */
    put16(f, 1u);                                            /* mono */
    put32(f, (uint32_t)FS);
    put32(f, (uint32_t)FS * 2u);
    put16(f, 2u);
    put16(f, 16u);
    fwrite("data", 1, 4, f);
    put32(f, bytes);
    for (i = 0; i < n; i++)
        put16(f, (uint16_t)s[i]);
    fclose(f);
    printf("wav %s\n", path);
}

int main(int argc, char **argv)
{
    const char *wavdir = 0;
    uint32_t j;
    int a;
    for (a = 1; a < argc; a++)
        if (!strcmp(argv[a], "--wav") && a + 1 < argc)
            wavdir = argv[++a];
    for (j = 0; j < ENG_SPIRAL.npresets; j++) {
        const preset_t *pr = &ENG_SPIRAL.presets[j];
        uint32_t n;
        uint64_t h;
        int32_t peak, rms, dc;
        render(&ENG_SPIRAL, pr, &n, &h, &peak, &rms, &dc);
        printf("%u %-9s peak %6d rms %6d dc %5d hash %016llx\n", j, pr->name, peak, rms, dc,
               (unsigned long long)h);
        if (wavdir)
            write_wav(wavdir, pr->name, wavbuf, n);
    }
    return 0;
}
