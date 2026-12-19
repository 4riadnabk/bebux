/* SPDX-License-Identifier: GPL-3.0-only
 * Bebux: the sound engine. Eight voices shared by five tracks; each voice runs its track's circuit, a state-variable
 * filter with its own envelope, an amp envelope and the track's LFO. Then a synced delay, a reverb, the performance
 * effects on the master, a DC blocker and a soft clip. Control values are worked out every CH frames. */
#include "engine.h"
#include "plat.h"
#include "fastmath.h"
#include "fe.h"

#ifdef PLAT_HOST
#define POOL
#else
#define POOL __attribute__((section(".pool")))
#endif

#define CH 32                            /* control rate: every 32 frames (0.7 ms) */
#define TWO_PI 6.2831853f

sound_t eng_snd[NTRK];
fx_t eng_fx;
volatile uint8_t eng_perf;
volatile float eng_spb = SR / 2.0f;
volatile uint8_t eng_maxvol = 110;
volatile float eng_peak[NTRK];

/* ------------------------------------------------------------ the queue --- */
typedef struct { int8_t trk; uint8_t note, vel; } ev_t;
#define QN 64u
static ev_t q[QN];
static volatile uint32_t q_head, q_tail;
static volatile uint8_t click_req;
static volatile uint8_t panic_req;

void eng_note(int trk, int note, int vel)
{
    uint32_t h = q_head;
    if (((h + 1u) & (QN - 1u)) == q_tail)
        return;                          /* full: drop (never block the main loop) */
    q[h].trk = (int8_t)trk;
    q[h].note = (uint8_t)(note < 0 ? 0 : note > 127 ? 127 : note);
    q[h].vel = (uint8_t)vel;
    q_head = (h + 1u) & (QN - 1u);
}
void eng_click(int accent) { click_req = (uint8_t)(accent ? 2 : 1); }
void eng_all_off(void) { panic_req = 1; }

/* ------------------------------------------------------------- the voices --- */
#define KS_N 1024
typedef struct {
    int8_t trk;
    uint8_t note, gate, st, st2, dtype;
    uint32_t age, rng;
    float vel, freq, ftarget;
    float ph[3], env, env2, menv;
    float ic1, ic2;                      /* the filter */
    float fb;                            /* FM feedback */
    float d0, d1, d2;                    /* drum states */
    float b1a, b1b, b2a, b2b;            /* formant band-passes */
    float hold, holdc;                   /* lo-fi sample and hold */
    int ks_len, ks_pos;
    float ks_last;
} voice_t;
static voice_t vo[NVOICE];
static int16_t ks_buf[NVOICE][KS_N] POOL;
static uint32_t age_now, rng_g = 0x9E3779B9u;

static inline float rnd(uint32_t *s)    /* -1 .. 1 */
{
    *s ^= *s << 13;
    *s ^= *s >> 17;
    *s ^= *s << 5;
    return (float)(int32_t)*s * (1.0f / 2147483648.0f);
}
static inline float p01(uint8_t v) { return (float)v * (1.0f / 127.0f); }
static inline float note_hz(float n) { return 440.0f * fm_exp2f((n - 69.0f) * (1.0f / 12.0f)); }
/* a time knob: 1 ms .. ~8 s, exponential */
static inline float knob_time(uint8_t v) { return 0.001f * fm_exp2f(p01(v) * 13.0f); }

/* the track's LFO, shared by its voices */
static float lfo_ph[NTRK], lfo_val[NTRK], lfo_rnd[NTRK];
static float mono_last[NTRK];

static int8_t transpose;                 /* Oct up / Oct down */

static void voice_start(voice_t *v, int trk, int note, int vel)
{
    const sound_t *s = &eng_snd[trk];
    float f = note_hz((float)note + 12.0f * ((float)s->oct - 2.0f) + (p01(s->fine) - 0.5f));
    int legato = v->gate && v->trk == trk && s->mono;
    v->trk = (int8_t)trk;
    v->note = (uint8_t)note;
    v->gate = 1;
    v->age = ++age_now;
    v->vel = 1.0f - p01(s->velsens) * (1.0f - (float)vel / 127.0f);
    v->ftarget = f;
    if (!(s->mono && s->glide && v->freq > 0.0f && (legato || mono_last[trk] > 0.0f)))
        v->freq = f;
    mono_last[trk] = f;
    if (!legato) {
        v->st = 1;
        v->st2 = 1;
        v->menv = 1.0f;
        if (s->circ != CI_PHYS)
            v->env = 0.0f;
        v->env2 = 0.0f;
        v->fb = 0.0f;
        v->d0 = v->d1 = v->d2 = 0.0f;
        if (s->circ == CI_DRUM) {
            v->dtype = (uint8_t)((note % 12) % 6);   /* C kick, C# snare, D hat, D# open hat, E clap, F tom ... */
            v->ph[0] = 0.0f;
            v->env = 1.0f;
            v->d0 = 1.0f;                  /* the pitch sweep */
        }
        if (s->circ == CI_PHYS) {          /* Karplus-Strong: the string, excited by a burst shaped by BRIGHT */
            int i, len = (int)(SR / f);
            float lp = 0.0f, br = 0.15f + 0.85f * p01(s->cp[1]);
            if (len > KS_N - 1)
                len = KS_N - 1;
            if (len < 2)
                len = 2;
            v->ks_len = len;
            v->ks_pos = 0;
            v->ks_last = 0.0f;
            for (i = 0; i < len; i++) {
                lp += (rnd(&v->rng) - lp) * br;
                ks_buf[v - vo][i] = (int16_t)(lp * 20000.0f * v->vel);
            }
            v->env = 1.0f;
            v->st = 3;
        }
    }
}

static void note_on_now(int trk, int note, int vel)
{
    const sound_t *s = &eng_snd[trk];
    int i, best = -1;
    uint32_t oldest = 0xFFFFFFFFu;
    note += transpose;
    if (s->circ >= CI_FE) {              /* a Felucca circuit: its own voices */
        int v = 127 - (int)((float)s->velsens / 127.0f * (float)(127 - vel));
        fe_note(trk, s->circ - CI_FE, s->fep, note, v < 1 ? 1 : v, s->mono);
        return;
    }
    if (s->mono) {                       /* one voice for the track */
        for (i = 0; i < NVOICE; i++)
            if (vo[i].trk == trk && (vo[i].st || vo[i].gate)) {
                voice_start(&vo[i], trk, note, vel);
                return;
            }
    }
    for (i = 0; i < NVOICE; i++)         /* a silent voice */
        if (!vo[i].st) {
            best = i;
            break;
        }
    if (best < 0)                        /* the oldest released one, else the oldest */
        for (i = 0; i < NVOICE; i++)
            if (!vo[i].gate && vo[i].age < oldest) {
                oldest = vo[i].age;
                best = i;
            }
    if (best < 0)
        for (i = 0, oldest = 0xFFFFFFFFu; i < NVOICE; i++)
            if (vo[i].age < oldest) {
                oldest = vo[i].age;
                best = i;
            }
    vo[best].gate = 0;
    vo[best].trk = -1;
    voice_start(&vo[best], trk, note, vel);
}
static void note_off_now(int trk, int note)
{
    int i;
    note += transpose;
    if (eng_snd[trk].circ >= CI_FE) {
        fe_note(trk, eng_snd[trk].circ - CI_FE, eng_snd[trk].fep, note, 0, 0);
        return;
    }
    for (i = 0; i < NVOICE; i++)
        if (vo[i].gate && vo[i].trk == trk && (vo[i].note == note || eng_snd[trk].mono)) {
            if (eng_snd[trk].mono && vo[i].note != note)
                continue;
            vo[i].gate = 0;
            if (vo[i].st && vo[i].st < 4)
                vo[i].st = 4;
            vo[i].st2 = 4;
        }
}

/* ---------------------------------------------------------------- the fx --- */
#define DL_N 32768
static int16_t dl[DL_N] POOL;
static uint32_t dl_w;
static float dl_lp;
#define RV_NC 4
static const int RV_LEN[RV_NC] = {1116, 1188, 1277, 1356};
static const int AP_LEN[2] = {556, 441};
#define RV_SPREAD 23
static float rv_c[2][RV_NC][1356 + RV_SPREAD] POOL;
static float rv_a[2][2][556 + RV_SPREAD] POOL;
static int rv_ci[2][RV_NC], rv_ai[2][2];
static float rv_st[2][RV_NC];
#define RB_N 12288                       /* the performance ring, stereo (0.28 s) */
static int16_t rb[RB_N][2] POOL;
static uint32_t rb_w;
static float rb_r, rb_rate;
static uint32_t rb_start, rb_len;
static uint8_t perf_now;
static float perf_t;
static float ph_ap[2][4], ph_lfo;
static float sw_ic1[2], sw_ic2[2], sw_cut;
static float dc_x[2], dc_y[2];
static float click_env, click_ph, click_f;

void eng_init(void)
{
    int i;
    for (i = 0; i < NVOICE; i++) {
        vo[i].trk = -1;
        vo[i].rng = 2654435761u * (uint32_t)(i + 7);
    }
    sw_cut = 1.0f;
}

static inline float rv_proc(int ch, float in, float fbk, float damp)
{
    float out = 0.0f;
    int c, a;
    for (c = 0; c < RV_NC; c++) {
        int len = RV_LEN[c] + (ch ? RV_SPREAD : 0), *ip = &rv_ci[ch][c];
        float y = rv_c[ch][c][*ip];
        rv_st[ch][c] = y + (rv_st[ch][c] - y) * damp;
        rv_c[ch][c][*ip] = in + rv_st[ch][c] * fbk;
        if (++*ip >= len)
            *ip = 0;
        out += y;
    }
    for (a = 0; a < 2; a++) {
        int len = AP_LEN[a] + (ch ? RV_SPREAD : 0), *ip = &rv_ai[ch][a];
        float b = rv_a[ch][a][*ip], o = b - out;
        rv_a[ch][a][*ip] = out + b * 0.5f;
        if (++*ip >= len)
            *ip = 0;
        out = o;
    }
    return out;
}

static const float DL_FRAC[8] = {0.125f, 0.25f, 0.375f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f};   /* of a beat */

/* --------------------------------------------------------------- the render --- */
static inline float svf(voice_t *v, float x, float a1, float a2, float a3, float k, int type)
{
    float v3 = x - v->ic2, v1 = a1 * v->ic1 + a2 * v3, v2 = v->ic2 + a2 * v->ic1 + a3 * v3;
    v->ic1 = 2.0f * v1 - v->ic1;
    v->ic2 = 2.0f * v2 - v->ic2;
    return type == 0 ? v2 : type == 2 ? v1 : x - k * v1 - v2;
}
static inline float bpf(float *a, float *b, float x, float a1, float a2, float a3)
{
    float v3 = x - *b, v1 = a1 * *a + a2 * v3, v2 = *b + a2 * *a + a3 * v3;
    *a = 2.0f * v1 - *a;
    *b = 2.0f * v2 - *b;
    return v1;
}
static inline float blep(float t, float dt)
{
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}
static inline float env_step(uint8_t *st, float e, float att, float dec, float sus, float rel)
{
    switch (*st) {
    case 1: e += att; if (e >= 1.0f) { e = 1.0f; *st = 2; } break;
    case 2: e = sus + (e - sus) * dec; if (e - sus < 0.001f) *st = 3; break;
    case 3: e = sus; if (sus < 0.0005f) { e = 0.0f; *st = 0; } break;
    case 4: e *= rel; if (e < 0.0005f) { e = 0.0f; *st = 0; } break;
    default: break;
    }
    return e;
}

static const float FM_RATIO[10] = {0.5f, 1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f};
static const float VOWEL[5][2] = {{800, 1150}, {400, 2000}, {300, 2600}, {450, 800}, {330, 700}};   /* a e i o u */

/* one voice for n frames (n <= CH), added into l / r and the sends */
static void voice_run(voice_t *v, float *l, float *r, float *sd, float *sr, int n)
{
    const sound_t *s = &eng_snd[v->trk];
    int i, type = s->ftype > 2 ? 0 : s->ftype, circ = s->circ;
    float lfo = lfo_val[v->trk] * p01(s->ldepth), att, dec, sus, rel, att2, dec2, sus2, rel2;
    float fa1, fa2, fa3, ba[3] = {0, 0, 0}, bb[3] = {0, 0, 0};
    float fpitch, g, k, drive, panl, panr, gain, dt, peak = 0.0f, glide;
    float c0 = p01(s->cp[0]), c1 = p01(s->cp[1]), c2 = p01(s->cp[2]), c3 = p01(s->cp[3]);
    /* control values for this chunk */
    att = 1.0f / (knob_time(s->a) * SR * 0.5f);
    dec = fm_expf(-1.0f / (knob_time(s->d) * SR * 0.3f));
    sus = p01(s->s);
    rel = fm_expf(-1.0f / (knob_time(s->r) * SR * 0.3f));
    att2 = 1.0f / (knob_time(s->a2) * SR * 0.5f);
    dec2 = fm_expf(-1.0f / (knob_time(s->d2) * SR * 0.3f));
    sus2 = p01(s->s2);
    rel2 = fm_expf(-1.0f / (knob_time(s->r2) * SR * 0.3f));
    if (circ == CI_DRUM) {                 /* drums: one decay, no sustain */
        att = 1.0f;
        sus = 0.0f;
        dec = fm_expf(-1.0f / ((0.03f + 0.9f * c1 * c1) * SR * (v->dtype == 0 ? 0.35f : v->dtype == 3 ? 0.4f : 0.15f)));
        rel = dec;
    }
    glide = s->mono && s->glide ? fm_expf(-1.0f / (knob_time((uint8_t)(s->glide / 2)) * SR / CH)) : 0.0f;
    v->freq = v->ftarget + (v->freq - v->ftarget) * glide;
    fpitch = v->freq * (s->ldest == 0 ? fm_exp2f(lfo * 0.5f) : 1.0f);
    {
        float e2amt = (p01(s->fenv) - 0.5f) * 2.0f;   /* -1 .. 1 */
        float co = p01(s->cutoff) * 9.5f + e2amt * v->env2 * 6.0f + (s->ldest == 1 ? lfo * 3.0f : 0.0f);
        float fc = 20.0f * fm_exp2f(fm_clampf(co, 0.0f, 9.9f));
        if (fc > 18000.0f)
            fc = 18000.0f;
        g = fm_tanf(3.14159265f * fc / SR);
        k = 2.0f - 1.96f * p01(s->res);
    }
    drive = 1.0f + p01(s->drive) * 6.0f;
    {
        float d = 1.0f / (1.0f + g * (g + k));
        fa1 = d;
        fa2 = g * d;
        fa3 = g * fa2;
    }
    if (circ == CI_VOICE) {               /* the formants, from VOWEL and SHIFT */
        float pos = c0 * 3.999f, fr = pos - fm_floorf(pos), sh = 0.7f + c1 * 0.8f, f1, f2, ga, gb, d;
        int vi = (int)pos;
        f1 = (VOWEL[vi][0] + (VOWEL[vi + 1][0] - VOWEL[vi][0]) * fr) * sh;
        f2 = (VOWEL[vi][1] + (VOWEL[vi + 1][1] - VOWEL[vi][1]) * fr) * sh;
        ga = fm_tanf(3.14159265f * f1 / SR);
        gb = fm_tanf(3.14159265f * fm_minf(f2, 9000.0f) / SR);
        d = 1.0f / (1.0f + ga * (ga + 0.15f));
        ba[0] = d; ba[1] = ga * d; ba[2] = ga * ba[1];
        d = 1.0f / (1.0f + gb * (gb + 0.2f));
        bb[0] = d; bb[1] = gb * d; bb[2] = gb * bb[1];
    } else if (circ == CI_NOISE) {       /* the band, from COLOR, RESO and TRACK */
        float fcn = c2 > 0.5f ? v->freq * (0.5f + c0 * 3.0f) : 300.0f + c0 * 6000.0f;
        float gn = fm_tanf(3.14159265f * fm_minf(fcn, 16000.0f) / SR), kn = 2.0f - 1.97f * c1, d = 1.0f / (1.0f + gn * (gn + kn));
        ba[0] = d; ba[1] = gn * d; ba[2] = gn * ba[1];
    }
    {
        float p = p01(s->pan) + (s->ldest == 3 ? lfo * 0.5f : 0.0f) + ((v - vo) & 1 ? 0.25f : -0.25f) * p01(s->spread);
        p = fm_clampf(p, 0.0f, 1.0f);
        panl = fm_sqrtf(1.0f - p);
        panr = fm_sqrtf(p);
    }
    gain = v->vel * p01(s->level) * 0.35f * (s->ldest == 2 ? 1.0f + lfo * 0.6f : 1.0f);
    dt = fpitch / SR;
    for (i = 0; i < n; i++) {
        float x = 0.0f, e;
        v->env = e = env_step(&v->st, v->env, att, dec, sus, rel);
        v->env2 = env_step(&v->st2, v->env2, att2, dec2, sus2, rel2);
        switch (circ) {
        case CI_ANALOG: {                  /* SHAPE (saw → square → narrow pulse), DETUNE, SUB, NOISE */
            int o;
            float pw = c0 < 0.5f ? 0.5f : 0.5f - (c0 - 0.5f) * 0.8f, mixsq = c0 < 0.5f ? c0 * 2.0f : 1.0f;
            for (o = 0; o < 2; o++) {
                float d = dt * (o ? 1.0f + c1 * 0.03f : 1.0f), t = v->ph[o], saw, sq;
                t += d;
                if (t >= 1.0f)
                    t -= 1.0f;
                v->ph[o] = t;
                saw = 2.0f * t - 1.0f - blep(t, d);
                sq = (t < pw ? 1.0f : -1.0f) + blep(t, d) - blep(t + (1.0f - pw) - (t + 1.0f - pw >= 1.0f ? 1.0f : 0.0f), d);
                x += (saw + (sq - saw) * mixsq) * (o ? c1 > 0.01f ? 0.5f : 0.0f : 0.6f);
            }
            v->ph[2] += dt * 0.5f;
            if (v->ph[2] >= 1.0f)
                v->ph[2] -= 1.0f;
            x += (v->ph[2] < 0.5f ? 0.5f : -0.5f) * c2;
            x += rnd(&v->rng) * c3 * 0.5f;
        } break;
        case CI_FM: {                      /* RATIO, INDEX, FEEDBACK, MOD DECAY */
            float ratio = FM_RATIO[(int)(c0 * 9.0f + 0.5f)], idx, m;
            v->menv *= 1.0f - (0.00002f + (1.0f - c3) * (1.0f - c3) * 0.002f);
            idx = c1 * 6.0f * (0.25f + 0.75f * v->menv);
            v->ph[1] += dt * ratio;
            if (v->ph[1] >= 1.0f)
                v->ph[1] -= 1.0f;
            m = fm_sinf(TWO_PI * v->ph[1] + v->fb * c2 * 2.5f);
            v->fb = m;
            v->ph[0] += dt;
            if (v->ph[0] >= 1.0f)
                v->ph[0] -= 1.0f;
            x = fm_sinf(TWO_PI * v->ph[0] + m * idx);
        } break;
        case CI_DRUM: {                    /* TUNE, DECAY, TONE, SNAP */
            float tune = 0.5f + c0 * 1.5f, nz = rnd(&v->rng);
            switch (v->dtype) {
            case 0:                        /* kick */
            case 5: {                      /* tom */
                float base = v->dtype ? 110.0f : 48.0f;
                v->d0 *= 0.9985f;
                v->ph[0] += base * tune * (1.0f + 3.0f * v->d0 * (0.5f + c3)) / SR;
                if (v->ph[0] >= 1.0f)
                    v->ph[0] -= 1.0f;
                x = fm_sin_turns(v->ph[0]) * 1.4f + nz * v->d0 * v->d0 * c3 * 0.3f;
            } break;
            case 1: {                      /* snare */
                v->ph[0] += 185.0f * tune / SR;
                if (v->ph[0] >= 1.0f)
                    v->ph[0] -= 1.0f;
                x = fm_sin_turns(v->ph[0]) * (1.0f - c2) * 0.8f + nz * (0.4f + c2 * 0.6f);
            } break;
            case 2: case 3:                /* closed and open hat: noise, high-passed */
                v->d1 += (nz - v->d1) * 0.6f;
                x = (nz - v->d1) * (0.6f + 0.4f * c2);
                break;
            default: {                     /* clap: three bursts, then the tail */
                float t = v->d2, burst;
                v->d2 += 1.0f / SR;
                burst = t < 0.03f ? 1.0f - (t * 100.0f - fm_floorf(t * 100.0f)) : 0.8f;
                v->d1 += (nz - v->d1) * 0.25f;
                x = (nz - v->d1) * burst * 1.2f;
            } break;
            }
        } break;
        case CI_PHYS: {                    /* DECAY, BRIGHT, BODY, PICK */
            int16_t *b = ks_buf[v - vo];
            int p = v->ks_pos, q = p + 1 >= v->ks_len ? 0 : p + 1;
            float a = (float)b[p] * (1.0f / 20000.0f), c = (float)b[q] * (1.0f / 20000.0f);
            float damp = 0.9f + 0.0999f * fm_sqrtf(c0), y = (a + c) * 0.5f * damp;
            y += (a - y) * (1.0f - c1) * 0.3f;
            if (!v->gate)
                y *= 0.995f - (1.0f - c0) * 0.01f;
            b[p] = (int16_t)(fm_clampf(y, -1.5f, 1.5f) * 20000.0f);
            v->ks_pos = q;
            v->ks_last += (a - v->ks_last) * (0.2f + 0.6f * c2);
            x = a + (v->ks_last - a) * c3 * 0.8f;
            e = 1.0f;
            if (fm_fabsf(a) < 0.00005f && !v->gate)
                v->st = 0;
        } break;
        case CI_VOICE: {                   /* VOWEL, SHIFT, BREATH, VIBRATO */
            float src;
            v->ph[1] += 5.5f / SR;
            if (v->ph[1] >= 1.0f)
                v->ph[1] -= 1.0f;
            v->ph[0] += dt * (1.0f + fm_sin_turns(v->ph[1]) * c3 * 0.02f);
            if (v->ph[0] >= 1.0f)
                v->ph[0] -= 1.0f;
            src = 2.0f * v->ph[0] - 1.0f + rnd(&v->rng) * c2;
            x = bpf(&v->b1a, &v->b1b, src, ba[0], ba[1], ba[2]) * 1.4f + bpf(&v->b2a, &v->b2b, src, bb[0], bb[1], bb[2]);
        } break;
        case CI_LOFI: {                    /* BITS, RATE, SHAPE, WOW */
            float w, bits = 2.0f + c0 * 10.0f, q;
            v->ph[1] += 0.7f / SR;
            if (v->ph[1] >= 1.0f)
                v->ph[1] -= 1.0f;
            v->ph[0] += dt * (1.0f + fm_sin_turns(v->ph[1]) * c3 * 0.015f);
            if (v->ph[0] >= 1.0f)
                v->ph[0] -= 1.0f;
            w = 4.0f * fm_fabsf(v->ph[0] - 0.5f) - 1.0f;
            w += ((v->ph[0] < 0.5f ? 1.0f : -1.0f) - w) * c2;
            v->holdc += 1.0f - c1 * 0.97f;
            if (v->holdc >= 1.0f) {
                v->holdc -= 1.0f;
                q = fm_exp2f(bits);
                v->hold = fm_floorf(w * q) / q;
            }
            x = v->hold;
        } break;
        case CI_NOISE: {                   /* COLOR, RESO, TRACK, GRIT */
            float nz = rnd(&v->rng);
            if (c3 > 0.0f && (v->rng & 255u) < (uint32_t)(c3 * 40.0f))
                nz *= 4.0f;
            x = bpf(&v->b1a, &v->b1b, nz, ba[0], ba[1], ba[2]) * (1.0f + c1 * 3.0f);
        } break;
        default: {                         /* PHASE: AMOUNT, SHAPE, ENV, DETUNE */
            float d, t, amt = 0.5f - 0.48f * fm_clampf(c0 + c2 * v->env2 - c2 * 0.5f, 0.0f, 1.0f), wph;
            v->ph[0] += dt * (1.0f + c3 * 0.01f);
            if (v->ph[0] >= 1.0f)
                v->ph[0] -= 1.0f;
            t = v->ph[0];
            d = amt;
            wph = t < d ? t * 0.5f / d : 0.5f + (t - d) * 0.5f / (1.0f - d);
            x = -fm_cosf(TWO_PI * wph);
            if (c1 > 0.5f)                 /* resonant shape: a window over a faster cosine */
                x = fm_cosf(TWO_PI * t * (1.0f + (c1 - 0.5f) * 14.0f)) * (1.0f - t);
        } break;
        }
        x = svf(v, x * drive, fa1, fa2, fa3, k, type);
        if (drive > 1.05f)
            x = fm_tanhf(x) * (1.0f + (drive - 1.0f) * 0.05f);
        x *= e * gain;
        if (fm_fabsf(x) > peak)
            peak = fm_fabsf(x);
        l[i] += x * panl;
        r[i] += x * panr;
        sd[i] += x * p01(s->sdly);
        sr[i] += x * p01(s->srev);
    }
    if (peak > eng_peak[v->trk])
        eng_peak[v->trk] = peak;
}

/* a Felucca track: its part rendered, then Bebux's filter (open by default), LFO, pan, level and sends */
static float ft_ic1[NTRK], ft_ic2[NTRK];
static void fe_track(int t, float *l, float *r, float *sd, float *sr, int n)
{
    const sound_t *s = &eng_snd[t];
    float buf[CH], lfo = lfo_val[t] * p01(s->ldepth), panl, panr, gain, peak = 0.0f, g = 0.0f, k = 2.0f;
    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    int i, filt = s->cutoff < 124 || s->res > 2, cut = s->ldest == 1 ? (int)(lfo * 40.0f) : 0;
    if (s->mute) {
        fe_kill(t);
        return;
    }
    for (i = 0; i < n; i++)
        buf[i] = 0.0f;
    if (!fe_render(t, s->circ - CI_FE, s->fep, buf, n, s->a, s->d, s->s, s->r, cut) && !filt)
        return;
    if (filt) {
        float fc = 20.0f * fm_exp2f(p01(s->cutoff) * 9.5f);
        if (fc > 18000.0f)
            fc = 18000.0f;
        g = fm_tanf(3.14159265f * fc / SR);
        k = 2.0f - 1.96f * p01(s->res);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    {
        float p = fm_clampf(p01(s->pan) + (s->ldest == 3 ? lfo * 0.5f : 0.0f), 0.0f, 1.0f);
        panl = fm_sqrtf(1.0f - p);
        panr = fm_sqrtf(p);
    }
    gain = p01(s->level) * 1.3f * (s->ldest == 2 ? 1.0f + lfo * 0.6f : 1.0f);
    for (i = 0; i < n; i++) {
        float x = buf[i];
        if (filt) {
            float v3 = x - ft_ic2[t], v1 = a1 * ft_ic1[t] + a2 * v3, v2 = ft_ic2[t] + a2 * ft_ic1[t] + a3 * v3;
            ft_ic1[t] = 2.0f * v1 - ft_ic1[t];
            ft_ic2[t] = 2.0f * v2 - ft_ic2[t];
            x = s->ftype == 0 ? v2 : s->ftype == 2 ? v1 : x - k * v1 - v2;
        }
        if (s->drive > 2)
            x = fm_tanhf(x * (1.0f + p01(s->drive) * 6.0f)) * 0.5f;
        x *= gain;
        if (fm_fabsf(x) > peak)
            peak = fm_fabsf(x);
        l[i] += x * panl;
        r[i] += x * panr;
        sd[i] += x * p01(s->sdly);
        sr[i] += x * p01(s->srev);
    }
    ft_ic1[t] = fm_flush(ft_ic1[t]);
    ft_ic2[t] = fm_flush(ft_ic2[t]);
    if (peak > eng_peak[t])
        eng_peak[t] = peak;
}

static void perf_begin(uint8_t p)
{
    float spb = eng_spb;
    uint32_t len = 0;
    perf_t = 0.0f;
    rb_rate = 1.0f;
    transpose = p == PF_OCTUP ? 12 : p == PF_OCTDN ? -12 : 0;
    if (p == PF_REP8 || p == PF_REP16 || p == PF_REP32 || p == PF_FREEZE) {
        len = (uint32_t)(spb * (p == PF_REP8 ? 0.5f : p == PF_REP16 ? 0.25f : p == PF_REP32 ? 0.125f : 0.0625f));
        if (len > RB_N - 64)
            len = RB_N - 64;
        if (len < 64)
            len = 64;
    }
    rb_len = len;
    rb_start = (rb_w + RB_N - len) % RB_N;
    rb_r = (float)rb_start;
    if (p == PF_REVERSE)
        rb_r = (float)((rb_w + RB_N - 1u) % RB_N);
    if (p == PF_TAPESTOP)
        rb_r = (float)((rb_w + RB_N - 12000u) % RB_N);
    if (p == PF_SWEEP)
        sw_cut = 1.0f;
}

void eng_render(float *l, float *r, int n)
{
    static float sd[CH], sr[CH];
    int off, i, t;
    if (panic_req) {
        panic_req = 0;
        for (i = 0; i < NVOICE; i++) {
            vo[i].st = vo[i].st2 = 0;
            vo[i].gate = 0;
            vo[i].env = 0.0f;
        }
        for (i = 0; i < NTRK; i++)
            fe_kill(i);
    }
    while (q_tail != q_head) {           /* the queued notes */
        ev_t e = q[q_tail];
        if (e.vel)
            note_on_now(e.trk, e.note, e.vel);
        else
            note_off_now(e.trk, e.note);
        q_tail = (q_tail + 1u) & (QN - 1u);
    }
    if (click_req) {
        click_f = click_req == 2 ? 2000.0f : 1400.0f;
        click_env = 1.0f;
        click_ph = 0.0f;
        click_req = 0;
    }
    if (eng_perf != perf_now) {
        perf_now = eng_perf;
        perf_begin(perf_now);
    }
    for (off = 0; off < n; off += CH) {
        int m = n - off < CH ? n - off : CH;
        float *L = l + off, *R = r + off;
        float spb = eng_spb, fbk, damp, dtime, dfb, dtone, dmix, rmix, rsend_force, dsend_force;
        for (t = 0; t < NTRK; t++) {       /* the tracks' LFOs */
            const sound_t *s = &eng_snd[t];
            float rate = 0.05f * fm_exp2f(p01(s->lrate) * 8.5f), ph = lfo_ph[t] + rate * (float)m / SR;
            if (ph >= 1.0f) {
                ph -= fm_floorf(ph);
                lfo_rnd[t] = rnd(&rng_g);
            }
            lfo_ph[t] = ph;
            switch (s->lshape & 3u) {
            case 0: lfo_val[t] = fm_sin_turns(ph); break;
            case 1: lfo_val[t] = 4.0f * fm_fabsf(ph - 0.5f) - 1.0f; break;
            case 2: lfo_val[t] = ph < 0.5f ? 1.0f : -1.0f; break;
            default: lfo_val[t] = lfo_rnd[t]; break;
            }
        }
        for (i = 0; i < m; i++)
            sd[i] = sr[i] = 0.0f;
        for (i = 0; i < NVOICE; i++)
            if (vo[i].st && vo[i].trk >= 0 && !eng_snd[vo[i].trk].mute && eng_snd[vo[i].trk].circ < CI_FE)
                voice_run(&vo[i], L, R, sd, sr, m);
            else if (vo[i].st && vo[i].trk >= 0)
                vo[i].st = 0;
        for (t = 0; t < NTRK; t++)
            if (eng_snd[t].circ >= CI_FE)
                fe_track(t, L, R, sd, sr, m);
        /* the metronome */
        for (i = 0; i < m && click_env > 0.0005f; i++) {
            click_ph += click_f / SR;
            if (click_ph >= 1.0f)
                click_ph -= 1.0f;
            L[i] += fm_sin_turns(click_ph) * click_env * 0.25f;
            R[i] += fm_sin_turns(click_ph) * click_env * 0.25f;
            click_env *= 0.996f;
        }
        /* delay and reverb */
        dtime = spb * DL_FRAC[eng_fx.time / 16u];
        if (dtime > DL_N - 2)
            dtime = DL_N - 2;
        dfb = p01(eng_fx.fdbk) * 0.92f;
        dtone = 0.1f + 0.85f * p01(eng_fx.tone);
        dmix = p01(eng_fx.mix);
        rmix = p01(eng_fx.rmix);
        fbk = 0.7f + 0.28f * p01(eng_fx.decay) * (0.6f + 0.4f * p01(eng_fx.size));
        damp = 0.05f + 0.6f * (1.0f - p01(eng_fx.rtone));
        rsend_force = perf_now == PF_REVTHROW ? 1.0f : 0.0f;
        dsend_force = perf_now == PF_ECHOTHROW ? 1.0f : 0.0f;
        for (i = 0; i < m; i++) {
            uint32_t rp = (dl_w + DL_N - (uint32_t)dtime) & (DL_N - 1u), rp2 = (dl_w + DL_N - (uint32_t)(dtime * 0.75f)) & (DL_N - 1u);
            float d = (float)dl[rp] * (1.0f / 16384.0f), d2 = (float)dl[rp2] * (1.0f / 16384.0f), in, rv;
            float dsend = sd[i] + dsend_force * (L[i] + R[i]) * 0.5f;
            dl_lp += (d - dl_lp) * dtone;
            in = fm_clampf(dsend + dl_lp * dfb, -1.9f, 1.9f);
            dl[dl_w] = (int16_t)(in * 16384.0f);
            dl_w = (dl_w + 1u) & (DL_N - 1u);
            L[i] += d * dmix * 1.2f;
            R[i] += d2 * dmix * 1.2f;
            in = (sr[i] + rsend_force * (L[i] + R[i]) * 0.5f) * 0.12f;
            rv = rv_proc(0, in, fbk, damp);
            L[i] += rv * rmix * 1.5f;
            rv = rv_proc(1, in, fbk, damp);
            R[i] += rv * rmix * 1.5f;
        }
        /* the performance effects, on the master */
        for (i = 0; i < m; i++) {
            float xl = L[i], xr = R[i];
            int frozen = rb_len || perf_now == PF_REVERSE || perf_now == PF_TAPESTOP;
            if (!frozen) {
                rb[rb_w][0] = (int16_t)(fm_clampf(xl, -1.9f, 1.9f) * 16384.0f);
                rb[rb_w][1] = (int16_t)(fm_clampf(xr, -1.9f, 1.9f) * 16384.0f);
                rb_w = (rb_w + 1u) % RB_N;
            }
            if (rb_len) {                  /* repeat / freeze: loop the last slice, faded at its edges */
                uint32_t p = (uint32_t)rb_r % RB_N, pos = ((uint32_t)rb_r + RB_N - rb_start) % RB_N;
                float w = 1.0f, fade = 64.0f;
                if ((float)pos < fade)
                    w = (float)pos / fade;
                else if ((float)(rb_len - pos) < fade)
                    w = (float)(rb_len - pos) / fade;
                xl = (float)rb[p][0] * (1.0f / 16384.0f) * w;
                xr = (float)rb[p][1] * (1.0f / 16384.0f) * w;
                rb_r += 1.0f;
                if (pos + 1u >= rb_len)
                    rb_r = (float)rb_start;
            } else if (perf_now == PF_REVERSE || perf_now == PF_TAPESTOP) {
                uint32_t p = (uint32_t)rb_r % RB_N, p2 = (p + 1u) % RB_N;
                float fr = rb_r - fm_floorf(rb_r);
                xl = ((float)rb[p][0] + ((float)rb[p2][0] - (float)rb[p][0]) * fr) * (1.0f / 16384.0f);
                xr = ((float)rb[p][1] + ((float)rb[p2][1] - (float)rb[p][1]) * fr) * (1.0f / 16384.0f);
                if (perf_now == PF_REVERSE) {
                    rb_r -= 1.0f;
                } else {                   /* the tape slows down and stops */
                    rb_rate *= 0.99988f;
                    xl *= fm_minf(1.0f, rb_rate * 3.0f);
                    xr *= fm_minf(1.0f, rb_rate * 3.0f);
                    rb_r += rb_rate;
                }
                if (rb_r < 0.0f)
                    rb_r += (float)RB_N;
                if (rb_r >= (float)RB_N)
                    rb_r -= (float)RB_N;
            } else if (perf_now == PF_SWEEP) {   /* a low-pass closing while held */
                int c;
                float fc, gg, kk = 2.0f - 1.6f;
                sw_cut *= 0.99996f;
                fc = 80.0f * fm_exp2f(sw_cut * 7.8f);
                gg = fm_tanf(3.14159265f * fc / SR);
                for (c = 0; c < 2; c++) {
                    float x = c ? xr : xl;
                    float a1 = 1.0f / (1.0f + gg * (gg + kk)), a2 = gg * a1, a3 = gg * a2;
                    float v3 = x - sw_ic2[c], v1 = a1 * sw_ic1[c] + a2 * v3, v2 = sw_ic2[c] + a2 * sw_ic1[c] + a3 * v3;
                    sw_ic1[c] = 2.0f * v1 - sw_ic1[c];
                    sw_ic2[c] = 2.0f * v2 - sw_ic2[c];
                    if (c)
                        xr = v2;
                    else
                        xl = v2;
                }
            } else if (perf_now == PF_FLANGER) {
                float dly;
                uint32_t p;
                ph_lfo += 0.25f / SR;
                if (ph_lfo >= 1.0f)
                    ph_lfo -= 1.0f;
                dly = 40.0f + 180.0f * (0.5f + 0.5f * fm_sin_turns(ph_lfo));
                p = (rb_w + RB_N - (uint32_t)dly) % RB_N;
                xl = (xl + (float)rb[p][0] * (1.0f / 16384.0f)) * 0.6f;
                xr = (xr + (float)rb[p][1] * (1.0f / 16384.0f)) * 0.6f;
            } else if (perf_now == PF_PHASER) {
                int c, st;
                float a;
                ph_lfo += 0.4f / SR;
                if (ph_lfo >= 1.0f)
                    ph_lfo -= 1.0f;
                a = 0.3f + 0.6f * (0.5f + 0.5f * fm_sin_turns(ph_lfo));
                for (c = 0; c < 2; c++) {
                    float x = c ? xr : xl, y = x;
                    for (st = 0; st < 4; st++) {
                        float o = -a * y + ph_ap[c][st];
                        ph_ap[c][st] = y + a * o;
                        y = o;
                    }
                    if (c)
                        xr = (x + y) * 0.6f;
                    else
                        xl = (x + y) * 0.6f;
                }
            }
            L[i] = xl;
            R[i] = xr;
        }
        /* DC blocker, volume ceiling, soft clip */
        {
            float vmax = 0.3f + 0.7f * p01(eng_maxvol);
            for (i = 0; i < m; i++) {
                float yl = L[i] - dc_x[0] + 0.995f * dc_y[0], yr = R[i] - dc_x[1] + 0.995f * dc_y[1];
                dc_x[0] = L[i];
                dc_x[1] = R[i];
                dc_y[0] = fm_flush(yl);
                dc_y[1] = fm_flush(yr);
                L[i] = fm_tanhf(yl * 2.4f) * vmax;
                R[i] = fm_tanhf(yr * 2.4f) * vmax;
            }
        }
        for (i = 0; i < NVOICE; i++) {     /* denormals out of the filters */
            vo[i].ic1 = fm_flush(vo[i].ic1);
            vo[i].ic2 = fm_flush(vo[i].ic2);
        }
    }
}
