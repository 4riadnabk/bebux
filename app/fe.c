/* SPDX-License-Identifier: GPL-3.0-only
 * Bebux: the host of Felucca's engines. The six of Felucca-Engines (app/fe, MIT: ANALOG LOFI TRIO WHEEL NOISE PHASE)
 * and four of Felucca itself (app/felucca, GPL-3.0: FM6 DRUM PHYS VOICE), by Leo Kuroshita, Hügelton Instruments.
 * One part per Bebux track: its voices, an ADSR, the parameters each block, as Felucca's voice.c does. Built as its
 * own unit (fm1.toml o2). The few things of Felucca's core the four reach for are defined here. */
#include <stdint.h>
#include "fe.h"
#include "fastmath.h"

/* (no C library in this unit on the device: its own copies) */
static void *fe_memcpy(void *d, const void *s, unsigned long n)
{
    uint8_t *a = (uint8_t *)d;
    const uint8_t *b = (const uint8_t *)s;
    while (n--)
        *a++ = *b++;
    return d;
}
static void *fe_memset(void *d, int c, unsigned long n)
{
    uint8_t *a = (uint8_t *)d;
    while (n--)
        *a++ = (uint8_t)c;
    return d;
}
static int fe_memcmp(const void *x, const void *y, unsigned long n)
{
    const uint8_t *a = (const uint8_t *)x, *b = (const uint8_t *)y;
    for (; n; n--, a++, b++)
        if (*a != *b)
            return *a < *b ? -1 : 1;
    return 0;
}
#define memcpy fe_memcpy
#define memset fe_memset
#define memcmp fe_memcmp

#ifndef PLAT_HOST
/* PHYS divides 64 bits once a note (phys_dsp.c px_modal_exciter); the FM-1's toolchain has no library for it.
 * Shift and subtract, never in the audio loop's per-sample path. */
uint64_t __udivdi3(uint64_t n, uint64_t d);
int64_t __divdi3(int64_t n, int64_t d);
uint64_t __umoddi3(uint64_t n, uint64_t d);
int64_t __moddi3(int64_t n, int64_t d);
static uint64_t udivmod64(uint64_t n, uint64_t d, uint64_t *rem)
{
    uint64_t q = 0, r = 0;
    int i;
    if (!d) {
        *rem = 0;
        return ~(uint64_t)0;
    }
    for (i = 63; i >= 0; i--) {
        r = r << 1 | (n >> i & 1u);
        if (r >= d) {
            r -= d;
            q |= (uint64_t)1 << i;
        }
    }
    *rem = r;
    return q;
}
uint64_t __udivdi3(uint64_t n, uint64_t d)
{
    uint64_t r;
    return udivmod64(n, d, &r);
}
uint64_t __umoddi3(uint64_t n, uint64_t d)
{
    uint64_t r;
    udivmod64(n, d, &r);
    return r;
}
int64_t __divdi3(int64_t n, int64_t d)
{
    uint64_t r, q = udivmod64(n < 0 ? (uint64_t)-n : (uint64_t)n, d < 0 ? (uint64_t)-d : (uint64_t)d, &r);
    return (n < 0) != (d < 0) ? -(int64_t)q : (int64_t)q;
}
int64_t __moddi3(int64_t n, int64_t d)
{
    uint64_t r;
    udivmod64(n < 0 ? (uint64_t)-n : (uint64_t)n, d < 0 ? (uint64_t)-d : (uint64_t)d, &r);
    return n < 0 ? -(int64_t)r : (int64_t)r;
}
#endif

#define NVOICE 8                         /* voices per part */
#define NPART FE_NPART
#define NTRK NPART
#include "felucca/felucca_tables.h"
#include "fe/src/felucca_engine.h"

/* Felucca's parameters, as far as the engines read them */
enum { P_ATK, P_REL, P_FTYPE, P_E0, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_E7, P_ROOT, P_VOICE,
       P_LN0, P_LN1, P_LN2, P_LN3, P_LN4, P_LN5, P_LN6, P_LN7, P_COUNT };
enum { V_POLY, V_MONO, V_LEGATO, V_UNISON };
#define NLANE 8
#define DRUM_KIT_E {0, 64, 70, 64, 64, 100, 0, 0}
enum { ST_NOTE = 1 };
#define SF_ACCENT 1u
typedef struct { uint8_t time, n, note[4], hit, acc, flags; } step_t;   /* (DRUM's grid helpers: not used here) */
static struct { int8_t octave; } song;
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
typedef struct track {
    int16_t p[P_COUNT];
    voice_t v[NVOICE];
    uint8_t eng_req;
} track_t;
static track_t trk[NPART];
static uint32_t rng_s = 0x2545F491u;
static uint32_t rng(void)
{
    rng_s ^= rng_s << 13;
    rng_s ^= rng_s >> 17;
    rng_s ^= rng_s << 5;
    return rng_s;
}

#include "fe/src/dsp.c"

/* the parts' engine memory: one region each, the state of the engine that claimed it last */
#define ENG_MEM_PART 12888u
static union {
    uint64_t align;
    uint8_t b[ENG_MEM_PART];
} eng_mem[NPART] __attribute__((section(".pool")));
static uint8_t eng_mem_owner[NPART];
#define ENG_MEM(p) ((void *)eng_mem[p].b)
#define ENG_MEM_FITS(name, size) _Static_assert((size) <= ENG_MEM_PART, name " state over ENG_MEM_PART")

#include "fe/src/eng_analog.c"
#include "fe/src/eng_phase.c"
#include "fe/src/eng_lofi.c"
#include "fe/src/eng_trio.c"
#include "fe/src/eng_wheel.c"
#include "fe/src/eng_noise.c"
#include "felucca/eng_formant.c"
#include "felucca/eng_phys.c"
#include "felucca/eng_drum.c"
#include "felucca/eng_fm6.c"

static const engine_t *const FE[FE_NENG] = {&ENG_ANALOG, &ENG_LOFI, &ENG_TRIO, &ENG_WHEEL, &ENG_NOISE, &ENG_PHASE,
                                            &ENG_FM6, &ENG_DRUM, &ENG_PHYS, &ENG_FORMANT};
#define FE_FM6 6                         /* FM6's place in FE (eng_fm6.c knows it as Felucca's ENGI_FM6) */
static int8_t part_eng[NPART] = {-1, -1, -1, -1, -1};
static uint8_t fm6_ready;
static void fe_start(void)               /* once: every part FM6's init voice, as Felucca at power-on */
{
    if (!fm6_ready) {
        fm6_ready = 1;
        fm6_init();
    }
}
static uint32_t vage;

static inline int ei(int e) { return e < 0 || e >= FE_NENG ? 0 : e; }
int fe_npresets(int e) { return FE[ei(e)]->npresets; }
const char *fe_eng_name(int e) { return FE[ei(e)]->name; }
const char *fe_preset_name(int e, int p)
{
    const engine_t *E = FE[ei(e)];
    return p >= 0 && p < E->npresets ? E->presets[p].name : "";
}
const char *fe_page_title(int e, int pg) { return FE[ei(e)]->page_title[pg & 1]; }
const char *fe_label(int e, int k) { return FE[ei(e)]->edit[k & 7].label; }
int fe_min(int e, int k) { return FE[ei(e)]->edit[k & 7].min; }
int fe_max(int e, int k) { return FE[ei(e)]->edit[k & 7].max; }
const char *fe_value_name(int e, int k, int v)
{
    const param_desc_t *d = &FE[ei(e)]->edit[k & 7];
    if (d->fmt == F_ONOFF)
        return v ? "ON" : "OFF";
    if (d->fmt != F_ENUM || !d->names || v < d->min || v > d->max)
        return 0;
    return d->names[v - d->min];
}
int fe_is_drum(int e) { return FE[ei(e)]->oneshot; }
int fe_key_note(int e, int k)            /* a key on this engine (DRUM: the GM map, the first C the kick); -1: as usual */
{
    const engine_t *E = FE[ei(e)];
    return E->keys ? (int)E->keys(&trk[0], (uint32_t)k) : -1;
}
void fe_preset(int e, int p, uint8_t *fep, uint8_t *env4, uint8_t *mono, uint8_t *dly, uint8_t *rev)
{
    const engine_t *E = FE[ei(e)];
    const preset_t *P = &E->presets[p < 0 || p >= E->npresets ? 0 : p];
    int k;
    for (k = 0; k < 8; k++)
        fep[k] = (uint8_t)clamp(P->e[k] - E->edit[k].min, 0, E->edit[k].max - E->edit[k].min);
    for (k = 0; k < 4; k++)
        env4[k] = (uint8_t)clamp(P->env[k], 0, 127);
    *mono = E->oneshot ? 0 : P->mono;
    *dly = P->fx[2] ? (uint8_t)clamp(P->fx[2] - 1, 0, 127) : 0;
    *rev = P->fx[3] ? (uint8_t)clamp(P->fx[3] - 1, 0, 127) : 20;
}

/* main loop: FM6's patch follows its SLOT */
void fe_poll(void)
{
    fe_start();
    fm6_poll();
}

/* ------------------------------------------------------------------ voices --- */
static void part_params(int part, int e, const uint8_t *fep)
{
    track_t *t = &trk[part];
    const engine_t *E = FE[e];
    int k;
    for (k = 0; k < 8; k++)
        t->p[P_E0 + k] = (int16_t)clamp(E->edit[k].min + fep[k], E->edit[k].min, E->edit[k].max);
    t->p[P_ROOT] = 0;
    t->p[P_VOICE] = V_POLY;
    for (k = 0; k < 8; k++)
        t->p[P_LN0 + k] = 127;
    t->eng_req = (uint8_t)(e == FE_FM6 ? ENGI_FM6 : e + 100);   /* (only FM6 reads it) */
}

static void part_switch(int part, int e)
{
    const engine_t *E = FE[e];
    if (part_eng[part] == e)
        return;
    memset(trk[part].v, 0, sizeof trk[part].v);
    if (E->mem && eng_mem_owner[part] != e + 1) {   /* a new owner starts from zeros, as at power-on */
        memset(eng_mem[part].b, 0, ENG_MEM_PART);
        eng_mem_owner[part] = (uint8_t)(e + 1);
    }
    if (e == FE_FM6)
        fm6_slot[part] = 0xFFu;          /* (the patch loads again at the next poll) */
    part_eng[part] = (int8_t)e;
}

static void voice_on(track_t *t, const engine_t *E, voice_t *v, int note, int vel)
{
    int sounding = v->active && v->stage != 0, k;
    uint32_t ph0 = v->ph[0], ph1 = v->ph[1], ph2 = v->ph[2];
    int32_t s[8];
    for (k = 0; k < 8; k++)
        s[k] = v->s[k];
    v->note = (uint8_t)note;
    v->vel = (uint8_t)vel;
    v->gate = 1;
    v->active = 1;
    v->stage = 1;
    v->age = ++vage;
    v->pitch16 = v->pitch_cur = note * 16;
    v->fine = 0;
    if (!sounding)
        v->env = v->env_out = 0;
    E->note_on(t, v);
    if (sounding && !E->oneshot) {       /* a retrigger keeps the phases and the engine's kept state */
        v->ph[0] = ph0;
        v->ph[1] = ph1;
        v->ph[2] = ph2;
        for (k = 0; k < 8; k++)
            if (k != 2 && k != 3 && (E->keep >> k & 1u))
                v->s[k] = s[k];
    }
}

void fe_note(int part, int e, const uint8_t *fep, int note, int vel, int mono)
{
    track_t *t;
    const engine_t *E;
    int i, best = -1, cap;
    uint32_t oldest = 0xFFFFFFFFu;
    if (part < 0 || part >= NPART)
        return;
    e = ei(e);
    part_switch(part, e);
    part_params(part, e, fep);
    t = &trk[part];
    E = FE[e];
    cap = E->poly ? E->poly : NVOICE;
    if (cap > NVOICE)
        cap = NVOICE;
    if (!vel) {
        if (E->oneshot)
            return;                      /* hits end by themselves */
        for (i = 0; i < cap; i++)
            if (t->v[i].active && t->v[i].gate && t->v[i].note == note) {
                t->v[i].gate = 0;
                t->v[i].stage = 3;
            }
        return;
    }
    if (mono && !E->oneshot) {
        voice_on(t, E, &t->v[0], note, vel);
        return;
    }
    for (i = 0; i < cap; i++)
        if (!t->v[i].active) {
            best = i;
            break;
        }
    if (best < 0)
        for (i = 0; i < cap; i++)
            if (!t->v[i].gate && t->v[i].age < oldest) {
                oldest = t->v[i].age;
                best = i;
            }
    if (best < 0)
        for (i = 0, oldest = 0xFFFFFFFFu; i < cap; i++)
            if (t->v[i].age < oldest) {
                oldest = t->v[i].age;
                best = i;
            }
    t->v[best].active = 0;               /* a stolen voice starts afresh */
    t->v[best].stage = 0;
    voice_on(t, E, &t->v[best], note, vel);
}

void fe_kill(int part)
{
    if (part >= 0 && part < NPART)
        memset(trk[part].v, 0, sizeof trk[part].v);
}

/* Bebux's envelope knobs: 1 ms .. 8 s, as engine.c */
static float knob_s(int v) { return 0.001f * fm_exp2f((float)v / 127.0f * 13.0f); }

static int32_t env_tick(voice_t *v, int n, int a, int d, int s, int r)
{
    float e = (float)v->env / 16777216.0f, sus = (float)s / 127.0f;
    if (!v->active)
        return 0;
    switch (v->stage) {
    case 1:
        e += (float)n / (knob_s(a) * 0.5f * (float)FS);
        if (e >= 1.0f) {
            e = 1.0f;
            v->stage = 2;
        }
        break;
    case 2: {
        float k = (float)n / (knob_s(d) * 0.3f * (float)FS);
        e = sus + (e - sus) * (k >= 1.0f ? 0.0f : 1.0f - k);
        if (sus < 0.001f && e < 0.0005f) {
            e = 0.0f;
            v->stage = 0;
            v->active = 0;
        }
    } break;
    case 3: {
        float k = (float)n / (knob_s(r) * 0.3f * (float)FS);
        e *= k >= 1.0f ? 0.0f : 1.0f - k;
        if (e < 0.0005f) {
            e = 0.0f;
            v->stage = 0;
            v->active = 0;
        }
    } break;
    default:
        break;
    }
    v->env = (int32_t)(e * 16777216.0f);
    return (int32_t)(e * 32767.0f);
}

/* one whole control block of the part (FM6 renders whole blocks only) */
static int block_render(int part, int e, const uint8_t *fep, int32_t *buf, int a, int d, int s, int r, int cut)
{
    track_t *t;
    const engine_t *E;
    const int n = CTL;
    int i, k, any = 0;
    part_switch(part, e);
    part_params(part, e, fep);
    t = &trk[part];
    E = FE[e];
    t->p[P_ATK] = (int16_t)a;
    t->p[P_REL] = (int16_t)r;
    t->p[P_FTYPE] = 0;
    if (e != FE_FM6)
        fm6_eff_drop(t);
    if (E->block)
        E->block(t);
    for (i = 0; i < n; i++)
        buf[i] = 0;
    for (k = 0; k < NVOICE; k++) {
        voice_t *v = &t->v[k];
        vmod_t m;
        int32_t env;
        if (!v->active)
            continue;
        if (E->oneshot) {
            env = 32767;                 /* a hit: its length is the engine's (amp ends it) */
        } else {
            env = env_tick(v, n, a, d, s, r);
            if (E->ownenv && v->active) {   /* the engine's envelopes (FM6) end the voice */
                if (E->done(t, v)) {
                    v->active = v->gate = 0;
                    v->stage = 0;
                    v->env = v->env_out = 0;
                    continue;
                }
                v->env = 1 << 24;
                env = 32767;
            }
        }
        if (E->amp)
            env = E->amp(t, v, env);
        if (!v->active)
            continue;
        memset(&m, 0, sizeof m);
        m.envq15 = E->ownenv ? 0 : env;
        m.amp1 = E->ownenv ? env : mulq15(env, v->vel * 258);
        m.amp0 = v->env_out;
        v->env_out = m.amp1;
        m.pitch16 = clamp(v->pitch16, 0, 2047);
        m.inc = pitch_inc((uint32_t)m.pitch16);
        m.cutoff = cut * 256;
        m.shape = 64 << 8;
        E->render(t, v, buf, (uint32_t)n, &m);
        any = 1;
    }
    return any;
}

/* Bebux asks for any length up to 32: whole blocks are rendered and handed out (at most one block late) */
static int32_t cache[NPART][CTL];
static uint8_t cache_pos[NPART] = {CTL, CTL, CTL, CTL, CTL}, cache_any[NPART];
int fe_render(int part, int e, const uint8_t *fep, float *out, int n, int a, int d, int s, int r, int cut)
{
    int any = 0;
    if (part < 0 || part >= NPART || n <= 0)
        return 0;
    fe_start();
    e = ei(e);
    while (n > 0) {
        int m, i;
        if (cache_pos[part] >= CTL) {
            cache_any[part] = (uint8_t)block_render(part, e, fep, cache[part], a, d, s, r, cut);
            cache_pos[part] = 0;
        }
        m = CTL - cache_pos[part];
        if (m > n)
            m = n;
        if (cache_any[part]) {
            const int32_t *c = &cache[part][cache_pos[part]];
            for (i = 0; i < m; i++)
                out[i] += (float)c[i] * (1.0f / 32768.0f) * 0.55f;
            any = 1;
        }
        cache_pos[part] = (uint8_t)(cache_pos[part] + m);
        out += m;
        n -= m;
    }
    return any;
}
