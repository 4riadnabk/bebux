/* SPDX-License-Identifier: GPL-3.0-only
 * Bebux: the host of Felucca-Engines (app/fe, MIT): parts, voices, an ADSR, the parameters each block. Built as
 * its own unit (fm1.toml o2), as the engines ask: the host's definitions, the header, the tables, dsp.c, the
 * engines. */
#include <stdint.h>
#include "fe.h"
#include "fastmath.h"

#define NVOICE 6                         /* voices per part */
#define NPART FE_NPART
#include "fe_tables.h"
#include "fe/src/felucca_engine.h"
enum { P_ATK, P_REL, P_FTYPE, P_E0, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_E7, P_COUNT };
typedef struct track {
    int16_t p[P_COUNT];
    voice_t v[NVOICE];
} track_t;
static track_t trk[NPART];
/* (the device build has no C library for this unit: its own zero and copy) */
static void zero(void *d, uint32_t n) { uint8_t *p = (uint8_t *)d; while (n--) *p++ = 0; }
#include "fe/src/dsp.c"
#include "fe/src/eng_analog.c"
#include "fe/src/eng_phase.c"
#include "fe/src/eng_lofi.c"
#include "fe/src/eng_trio.c"
#include "fe/src/eng_wheel.c"
#include "fe/src/eng_noise.c"

static const engine_t *const FE[FE_NENG] = {&ENG_ANALOG, &ENG_LOFI, &ENG_TRIO, &ENG_WHEEL, &ENG_NOISE, &ENG_PHASE};
static int8_t part_eng[NPART] = {-1, -1, -1, -1, -1};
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
void fe_preset(int e, int p, uint8_t *fep, uint8_t *env4, uint8_t *mono, uint8_t *dly, uint8_t *rev)
{
    const engine_t *E = FE[ei(e)];
    const preset_t *P = &E->presets[p < 0 || p >= E->npresets ? 0 : p];
    int k;
    for (k = 0; k < 8; k++)
        fep[k] = (uint8_t)clamp(P->e[k] - E->edit[k].min, 0, E->edit[k].max - E->edit[k].min);
    for (k = 0; k < 4; k++)
        env4[k] = (uint8_t)clamp(P->env[k], 0, 127);
    *mono = P->mono;
    *dly = P->fx[2] ? (uint8_t)clamp(P->fx[2] - 1, 0, 127) : 0;
    *rev = P->fx[3] ? (uint8_t)clamp(P->fx[3] - 1, 0, 127) : 20;
}

/* ------------------------------------------------------------------ voices --- */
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
    if (sounding) {                      /* a retrigger keeps the phases and the engine's kept state */
        v->ph[0] = ph0;
        v->ph[1] = ph1;
        v->ph[2] = ph2;
        for (k = 0; k < 8; k++)
            if (k != 2 && k != 3 && (E->keep >> k & 1u))
                v->s[k] = s[k];
    }
}

static void part_switch(int part, int e)
{
    if (part_eng[part] == e)
        return;
    zero(trk[part].v, sizeof trk[part].v);
    if (FE[e] == &ENG_WHEEL || part_eng[part] >= 0) {
        zero(drw_t, sizeof drw_t);
        zero(drw_v, sizeof drw_v);
    }
    part_eng[part] = (int8_t)e;
}

void fe_note(int part, int e, int note, int vel, int mono)
{
    track_t *t;
    const engine_t *E;
    int i, best = -1;
    uint32_t oldest = 0xFFFFFFFFu;
    if (part < 0 || part >= NPART)
        return;
    e = ei(e);
    part_switch(part, e);
    t = &trk[part];
    E = FE[e];
    if (!vel) {
        for (i = 0; i < NVOICE; i++)
            if (t->v[i].active && t->v[i].gate && t->v[i].note == note) {
                t->v[i].gate = 0;
                t->v[i].stage = 3;
            }
        return;
    }
    if (mono) {
        voice_on(t, E, &t->v[0], note, vel);
        return;
    }
    for (i = 0; i < NVOICE; i++)
        if (!t->v[i].active) {
            best = i;
            break;
        }
    if (best < 0)
        for (i = 0; i < NVOICE; i++)
            if (!t->v[i].gate && t->v[i].age < oldest) {
                oldest = t->v[i].age;
                best = i;
            }
    if (best < 0)
        for (i = 0, oldest = 0xFFFFFFFFu; i < NVOICE; i++)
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
        zero(trk[part].v, sizeof trk[part].v);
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
    return (int32_t)(e * 32767.0f) * (32 + v->vel) / 159;   /* Q15, a little velocity */
}

int fe_render(int part, int e, const uint8_t *fep, float *out, int n, int a, int d, int s, int r, int cut)
{
    track_t *t;
    const engine_t *E;
    int32_t buf[CTL];
    int i, k, any = 0;
    if (part < 0 || part >= NPART || n <= 0)
        return 0;
    if (n > CTL)
        n = CTL;
    e = ei(e);
    part_switch(part, e);
    t = &trk[part];
    E = FE[e];
    for (k = 0; k < 8; k++)
        t->p[P_E0 + k] = (int16_t)clamp(E->edit[k].min + fep[k], E->edit[k].min, E->edit[k].max);
    t->p[P_ATK] = (int16_t)a;
    t->p[P_REL] = (int16_t)r;
    t->p[P_FTYPE] = 0;
    if (E->block)
        E->block(t);
    for (i = 0; i < n; i++)
        buf[i] = 0;
    for (k = 0; k < NVOICE; k++) {
        voice_t *v = &t->v[k];
        vmod_t m;
        int32_t amp;
        uint32_t base;
        if (!v->active)
            continue;
        amp = env_tick(v, n, a, d, s, r);
        if (E->amp)
            amp = E->amp(t, v, amp);
        if (!v->active)
            continue;
        base = pitch_inc((uint32_t)clamp(v->pitch16, 0, 2047));
        zero(&m, sizeof m);
        m.pitch16 = v->pitch16;
        m.inc = base;
        m.amp0 = v->env_out;
        m.amp1 = amp;
        m.envq15 = amp;
        m.cutoff = cut * 256;
        m.shape = 64 << 8;
        v->env_out = amp;
        E->render(t, v, buf, (uint32_t)n, &m);
        any = 1;
    }
    if (any)
        for (i = 0; i < n; i++)
            out[i] += (float)buf[i] * (1.0f / 32768.0f) * 0.55f;
    return any;
}
