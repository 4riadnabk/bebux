/* SPDX-License-Identifier: GPL-3.0-only
 * Bebux: a groovebox firmware for the M-VAVE FM-1, to sketch whole songs on the device. Five tracks, four sections
 * of sixteen steps, an arrangement, a recorder, the sound engine (engine.c) and the screens of design/ (exported to design/screens).
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope.
 * Build: BEBUX_EN for the English firmware; otherwise Spanish. Sound and effect terms are English in both. */
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"   /* (the knob tables name only what they set) */
#include "fastmath.h"
#include "engine.h"
#include "fe.h"

#ifdef BEBUX_EN
#define TR(es, en) en
#else
#define TR(es, en) es
#endif

/* ================================================================== the song === */
#define NSEC 4
#define NSTEP 16
#define SONG_MAGIC 0x42425833u           /* "BBX3" (BBX2 had no 1/32 positions) */
#define NFAM 8

typedef struct { uint8_t note, vel, flags, chance; } step_t;
/* flags */
#define SF_ACCENT 1u
#define SF_SLIDE 2u
#define SF_TIE 4u
#define SF_RATCH(f) (((f) >> 3) & 3u)    /* 0..3: x1..x4 */
#define SF_COND(f) ((f) >> 5)            /* 0..7 */
enum { CO_ALWAYS, CO_12, CO_22, CO_13, CO_14, CO_34, CO_FILL, CO_NOFILL, NCOND };

typedef struct {
    uint32_t magic;
    uint8_t bpm, swing, sec, metro;
    uint8_t len[NSEC];                   /* steps in each section, 1..16 */
    sound_t snd[NTRK];
    uint8_t pedal[NTRK], variant[NTRK], macro[NTRK][4];
    fx_t fx;
    step_t pat[NSEC][NTRK][NSTEP];
    uint8_t arr[16], rep[16], arr_len, song_mode;
    uint8_t root, scale, lock;
    uint8_t arp_on, arp_mode, arp_rate, arp_oct, arp_gate;
    uint8_t maxvol, velmode, midi_out, midi_ch;
    int8_t transp;
    uint8_t color[NFAM];
    uint16_t late[NSEC][NTRK];           /* bit i: step i plays half a step late (1/32) */
    uint8_t qgrid;                       /* recording grid: 0 1/4, 1 1/8, 2 1/16, 3 1/32 */
    uint8_t rsv[8];
} song_t;
static song_t song;
_Static_assert(sizeof(song_t) <= PLAT_STORE_MAX, "the song must fit one store object");
static uint8_t song_dirty;

/* ------------------------------------------------------------- the circuits --- */
static const char *const CIRC_NAME[NCIRC_OWN] = {"ANALOG", "FM", "DRUM", "PHYS", "VOICE", "LOFI", "NOISE", "PHASE"};
static const char *const CIRC_DESC[NCIRC_OWN] = {TR("Sinte", "Synth"), TR("FM", "FM"), TR("Batería", "Drums"),
                                             TR("Cuerdas", "Strings"), TR("Voces", "Voices"), TR("Lo-fi", "Lo-fi"),
                                             TR("Ruido", "Noise"), TR("Fase", "Phase")};
static const char *const CIRC_KNOB[NCIRC_OWN][4] = {
    {"SHAPE", "DETUNE", "SUB", "NOISE"}, {"RATIO", "INDEX", "FDBK", "DECAY"}, {"TUNE", "DECAY", "TONE", "SNAP"},
    {"DECAY", "BRIGHT", "BODY", "PICK"}, {"VOWEL", "SHIFT", "BREATH", "VIBRATO"}, {"BITS", "RATE", "SHAPE", "WOW"},
    {"COLOR", "RESO", "TRACK", "GRIT"}, {"AMOUNT", "SHAPE", "ENV", "DETUNE"}};
static const uint8_t CIRC_DEF[NCIRC_OWN][4] = {{20, 40, 30, 0}, {20, 50, 10, 60}, {64, 50, 50, 64}, {100, 80, 40, 20},
                                           {30, 64, 15, 40}, {70, 30, 20, 30}, {50, 80, 0, 0}, {60, 20, 50, 20}};

/* ------------------------------------------------------------- the pedals --- */
#define OFS(f) ((uint8_t)__builtin_offsetof(sound_t, f))
typedef struct { uint8_t ofs, lo, hi; } tgt_t;
typedef struct {
    const char *name, *what;
    uint8_t circ, cp[4], cutoff, res, fenv, a, d, s, r, drive, mono, glide, sdly, srev;
    const char *mlab[4];
    tgt_t m[4][2];
} pedal_t;
#define NONE_T {255, 0, 0}
static const pedal_t PEDALS[] = {
    {"COZY", "lo-fi keys", CI_LOFI, {90, 40, 10, 50}, 80, 20, 70, 2, 70, 60, 50, 10, 0, 0, 10, 50,
     {"TONE", "DUST", "WOW", "SPACE"},
     {{{OFS(cutoff), 40, 110}, NONE_T}, {{OFS(cp[1]), 0, 90}, {OFS(cp[0]), 120, 60}}, {{OFS(cp[3]), 0, 127}, NONE_T},
      {{OFS(srev), 0, 110}, {OFS(sdly), 0, 50}}}},
    {"ORBIT", "space", CI_ANALOG, {10, 70, 0, 5}, 70, 30, 64, 70, 90, 100, 90, 0, 0, 0, 40, 90,
     {"BLOOM", "SHIMMER", "DRIFT", "SPACE"},
     {{{OFS(a), 30, 110}, {OFS(r), 60, 120}}, {{OFS(cutoff), 50, 120}, NONE_T}, {{OFS(ldepth), 0, 40}, NONE_T},
      {{OFS(srev), 30, 127}, {OFS(sdly), 10, 70}}}},
    {"KOI", "mallets", CI_FM, {50, 60, 0, 30}, 110, 10, 64, 0, 70, 0, 70, 0, 0, 0, 20, 40,
     {"MALLET", "RIPPLE", "LINGER", "SINK"},
     {{{OFS(cp[1]), 20, 110}, NONE_T}, {{OFS(cp[3]), 0, 110}, NONE_T}, {{OFS(d), 40, 110}, {OFS(r), 40, 110}},
      {{OFS(cutoff), 120, 40}, NONE_T}}},
    {"TWANG", "strings", CI_PHYS, {100, 80, 40, 20}, 120, 0, 64, 0, 0, 127, 60, 0, 0, 0, 10, 30,
     {"PICK", "BODY", "RING", "BRIGHT"},
     {{{OFS(cp[3]), 0, 120}, NONE_T}, {{OFS(cp[2]), 0, 127}, NONE_T}, {{OFS(cp[0]), 60, 127}, NONE_T},
      {{OFS(cp[1]), 20, 127}, NONE_T}}},
    {"LAVA", "bass", CI_ANALOG, {40, 20, 80, 0}, 45, 50, 90, 0, 60, 80, 30, 40, 1, 20, 0, 0,
     {"FOLD", "GROWL", "DEPTH", "GLIDE"},
     {{{OFS(drive), 0, 120}, NONE_T}, {{OFS(res), 0, 100}, NONE_T}, {{OFS(cutoff), 20, 90}, NONE_T},
      {{OFS(glide), 0, 90}, NONE_T}}},
    {"TURBO", "80s", CI_ANALOG, {0, 90, 20, 0}, 85, 30, 80, 4, 70, 80, 50, 10, 0, 0, 30, 40,
     {"TAPE", "CHORUS", "BRIGHT", "PUNCH"},
     {{{OFS(ldepth), 0, 30}, NONE_T}, {{OFS(spread), 0, 127}, {OFS(cp[1]), 40, 127}}, {{OFS(cutoff), 40, 120}, NONE_T},
      {{OFS(fenv), 64, 120}, NONE_T}}},
    {"PIP", "chip", CI_LOFI, {20, 0, 127, 0}, 127, 0, 64, 0, 40, 80, 20, 0, 0, 0, 20, 10,
     {"CRUSH", "STEP", "DUTY", "DECAY"},
     {{{OFS(cp[0]), 127, 0}, NONE_T}, {{OFS(cp[1]), 0, 100}, NONE_T}, {{OFS(cp[2]), 0, 127}, NONE_T},
      {{OFS(d), 10, 110}, {OFS(s), 100, 0}}}},
    {"BONK", "drums", CI_DRUM, {64, 50, 50, 64}, 127, 0, 64, 0, 60, 0, 30, 20, 0, 0, 0, 20,
     {"TUNE", "DECAY", "TONE", "SNAP"},
     {{{OFS(cp[0]), 0, 127}, NONE_T}, {{OFS(cp[1]), 0, 127}, NONE_T}, {{OFS(cp[2]), 0, 127}, NONE_T},
      {{OFS(cp[3]), 0, 127}, NONE_T}}},
};
#define NPEDAL ((int)(sizeof PEDALS / sizeof PEDALS[0]))

/* ------------------------------------------------------------- the colours --- */
enum { FAM_TEMA, FAM_SECCION, FAM_ARREGLO, FAM_GRABAR, FAM_SONIDO, FAM_MEZCLA, FAM_GUARDAR, FAM_SISTEMA };
static const uint16_t PALETTE[] = {RGB(214, 226, 204), RGB(163, 146, 26), RGB(156, 195, 228), RGB(255, 91, 46),
                                   RGB(167, 155, 201), RGB(232, 160, 180), RGB(230, 210, 74), RGB(228, 228, 228),
                                   RGB(120, 200, 160), RGB(255, 170, 60), RGB(110, 140, 255), RGB(200, 120, 230)};
static const char *const PALETTE_NAME[] = {TR("Salvia", "Sage"), TR("Oliva", "Olive"), TR("Cielo", "Sky"),
                                           TR("Naranja", "Orange"), TR("Lavanda", "Lavender"), TR("Rosa", "Pink"),
                                           TR("Amarillo", "Yellow"), TR("Blanco", "White"), TR("Menta", "Mint"),
                                           TR("Mandarina", "Tangerine"), TR("Azul", "Blue"), TR("Violeta", "Violet")};
#define NPAL ((int)(sizeof PALETTE / sizeof PALETTE[0]))
static const char *const FAM_NAME[NFAM] = {TR("Tema", "Song"), TR("Sección y notas", "Section and notes"),
                                           TR("Arreglo", "Arrangement"), TR("Grabar", "Record"), TR("Sonido", "Sound"),
                                           TR("Mezcla y efectos", "Mix and effects"), TR("Guardar", "Save"),
                                           TR("Sistema", "System")};
static inline uint16_t famc(int f) { return PALETTE[song.color[f] % NPAL]; }

static const char *const SCALE_NAME[] = {TR("Mayor", "Major"), TR("Menor", "Minor"), TR("Dórica", "Dorian"),
                                         TR("Pentatónica", "Pentatonic"), TR("Pent. menor", "Minor pent."),
                                         TR("Blues", "Blues"), TR("Cromática", "Chromatic")};
static const uint16_t SCALE_MASK[] = {0xAB5, 0x5AD, 0x6AD, 0x295, 0x4A9, 0x4E9, 0xFFF};
#define NSCALE 7
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static void sound_circ_defaults(sound_t *s, int circ)
{
    int i;
    s->circ = (uint8_t)circ;
    for (i = 0; i < 4; i++)
        s->cp[i] = circ < CI_FE ? CIRC_DEF[circ][i] : 64;
    if (circ >= CI_FE) {
        uint8_t env[4], mono, dly, rev;
        fe_preset(circ - CI_FE, 0, s->fep, env, &mono, &dly, &rev);
    }
}

/* the Felucca presets, all engines in a row: Instrumento's third list */
#define FE_MAXP 80
static uint8_t fe_list_e[FE_MAXP], fe_list_p[FE_MAXP], fe_list_n;
static void fe_list_make(void)
{
    int e, p;
    fe_list_n = 0;
    for (e = 0; e < FE_NENG; e++)
        for (p = 0; p < fe_npresets(e) && fe_list_n < FE_MAXP; p++) {
            fe_list_e[fe_list_n] = (uint8_t)e;
            fe_list_p[fe_list_n] = (uint8_t)p;
            fe_list_n++;
        }
}
static int fe_list_index(int e, int p)
{
    int i;
    for (i = 0; i < fe_list_n; i++)
        if (fe_list_e[i] == e && fe_list_p[i] == p)
            return i;
    return 0;
}
static void sound_defaults(sound_t *s, int circ)
{
    static const sound_t D = {0, {0, 0, 0, 0}, 2, 64, 0, 100, 20, 0, 64, 2, 60, 90, 40, 2, 50, 40, 40,
                              40, 0, 0, 1, 0, 0, 30, 90, 100, 64, 0, 20, 0};
    *s = D;
    sound_circ_defaults(s, circ);
    if (circ == CI_DRUM) {
        s->s = 0;
        s->r = 40;
    }
}

static void sound_defaults(sound_t *s, int circ);
/* a Felucca preset on track t: the engine, its eight values, its envelope, MONO and sends; Bebux's filter open */
static void fe_apply(int t, int e, int p)
{
    sound_t *s = &eng_snd[t];
    uint8_t env[4], mono, dly, rev;
    sound_defaults(s, CI_FE + e);
    fe_preset(e, p, s->fep, env, &mono, &dly, &rev);
    s->a = env[0];
    s->d = env[1];
    s->s = env[2];
    s->r = env[3];
    s->mono = mono;
    s->sdly = dly;
    s->srev = rev;
    s->cutoff = 127;
    s->res = 0;
    s->fpre = (uint8_t)p;
    song.pedal[t] = 0;
}

static void pedal_apply(int t, int p, int keep_macros)
{
    const pedal_t *P = &PEDALS[p];
    sound_t *s = &eng_snd[t];
    uint8_t *b = (uint8_t *)s;
    int i, j, var = song.variant[t];
    sound_defaults(s, P->circ);
    for (i = 0; i < 4; i++)              /* the variant: each a small turn of the circuit's knobs */
        s->cp[i] = (uint8_t)clamp(P->cp[i] + ((var * (i == 0 ? 13 : i == 1 ? -9 : i == 2 ? 7 : -5)) % 40), 0, 127);
    s->cutoff = P->cutoff;
    s->res = P->res;
    s->fenv = P->fenv;
    s->a = P->a;
    s->d = P->d;
    s->s = P->s;
    s->r = P->r;
    s->drive = P->drive;
    s->mono = P->mono;
    s->glide = P->glide;
    s->sdly = P->sdly;
    s->srev = P->srev;
    s->ldest = 0;
    s->lrate = 40;
    if (!keep_macros)
        for (i = 0; i < 4; i++)
            song.macro[t][i] = 64;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 2; j++) {
            const tgt_t *g = &P->m[i][j];
            if (g->ofs < SOUND_N)
                b[g->ofs] = (uint8_t)(g->lo + ((int)g->hi - (int)g->lo) * song.macro[t][i] / 127);
        }
    song.pedal[t] = (uint8_t)(p + 1);
}
static const char *snd_name(int t)
{
    if (song.pedal[t])
        return PEDALS[song.pedal[t] - 1].name;
    if (eng_snd[t].circ >= CI_FE)
        return fe_preset_name(eng_snd[t].circ - CI_FE, eng_snd[t].fpre);
    return CIRC_NAME[eng_snd[t].circ % NCIRC_OWN];
}

static void pedal_macro(int t, int i)
{
    const pedal_t *P;
    uint8_t *b = (uint8_t *)&eng_snd[t];
    int j;
    if (!song.pedal[t])
        return;
    P = &PEDALS[song.pedal[t] - 1];
    for (j = 0; j < 2; j++) {
        const tgt_t *g = &P->m[i][j];
        if (g->ofs < SOUND_N)
            b[g->ofs] = (uint8_t)(g->lo + ((int)g->hi - (int)g->lo) * song.macro[t][i] / 127);
    }
}

static void song_defaults(void)
{
    int t, i;
    static const uint8_t KICK[16] = {48, 0, 0, 0, 48, 0, 0, 0, 48, 0, 0, 0, 48, 0, 0, 0};
    static const uint8_t SNARE[16] = {0, 0, 0, 0, 49, 0, 0, 0, 0, 0, 0, 0, 49, 0, 0, 0};
    static const uint8_t HAT[16] = {0, 0, 50, 0, 0, 0, 50, 0, 0, 0, 50, 0, 0, 0, 50, 50};
    static const uint8_t BASS[16] = {36, 0, 0, 36, 0, 0, 39, 0, 36, 0, 0, 34, 0, 0, 31, 0};
    for (i = 0; i < (int)sizeof song; i++)
        ((uint8_t *)&song)[i] = 0;
    song.magic = SONG_MAGIC;
    song.bpm = 110;
    song.swing = 0;
    for (i = 0; i < NSEC; i++)
        song.len[i] = 16;
    for (t = 0; t < NTRK; t++)
        sound_defaults(&eng_snd[t], CI_ANALOG);
    song.variant[0] = 0;
    pedal_apply(0, 7, 0);                /* P1 BONK, P2 LAVA, P3 COZY, P4 KOI, P5 ORBIT */
    pedal_apply(1, 4, 0);
    pedal_apply(2, 0, 0);
    pedal_apply(3, 2, 0);
    fe_apply(4, 0, 1);                   /* P5: Felucca's ANALOG, SOFT PAD */
    eng_fx = (fx_t){48, 50, 60, 30, 70, 60, 50, 35};
    for (i = 0; i < NSTEP; i++) {         /* a first loop, so the tracks sound at once */
        uint8_t n = KICK[i] ? KICK[i] : SNARE[i] ? SNARE[i] : HAT[i];
        if (n)
            song.pat[0][0][i] = (step_t){(uint8_t)(n + 12), 100, 0, 100};
        if (BASS[i])
            song.pat[0][1][i] = (step_t){BASS[i], 100, 0, 100};
    }
    for (i = 0; i < NSEC; i++)
        song.arr[i] = (uint8_t)i;
    for (i = 0; i < 16; i++)
        song.rep[i] = 1;
    song.arr_len = 0;
    song.scale = 1;
    song.root = 9;                       /* A minor */
    song.arp_mode = 0;
    song.arp_rate = 2;
    song.arp_oct = 1;
    song.arp_gate = 60;
    song.maxvol = 110;
    song.velmode = 2;
    song.midi_out = 1;
    song.midi_ch = 0;
    song.qgrid = 2;
    for (i = 0; i < NFAM; i++)
        song.color[i] = (uint8_t)i;
}

static void song_to_store(void)
{
    int t;
    for (t = 0; t < NTRK; t++)
        song.snd[t] = eng_snd[t];
    song.fx = eng_fx;
}

/* a loaded song is checked value by value: nothing out of range reaches the engine or the screens */
static int song_valid(void)
{
    int s, t, i;
    if (song.magic != SONG_MAGIC)
        return 0;
    song.bpm = (uint8_t)clamp(song.bpm, 40, 240);
    song.swing = (uint8_t)clamp(song.swing, 0, 100);
    song.sec %= NSEC;
    song.metro &= 1u;
    for (s = 0; s < NSEC; s++)
        song.len[s] = (uint8_t)clamp(song.len[s], 1, NSTEP);
    for (t = 0; t < NTRK; t++) {
        uint8_t *b = (uint8_t *)&song.snd[t];
        for (i = 0; i < SOUND_N; i++)
            b[i] = (uint8_t)clamp(b[i], 0, 127);
        song.snd[t].circ %= NCIRC;
        if (song.snd[t].circ >= CI_FE) {
            int e = song.snd[t].circ - CI_FE;
            for (i = 0; i < 8; i++)
                song.snd[t].fep[i] = (uint8_t)clamp(song.snd[t].fep[i], 0, fe_max(e, i) - fe_min(e, i));
            song.snd[t].fpre = (uint8_t)clamp(song.snd[t].fpre, 0, fe_npresets(e) - 1);
        }
        song.snd[t].oct = (uint8_t)clamp(song.snd[t].oct, 0, 4);
        song.snd[t].ftype %= 3u;
        song.snd[t].lshape &= 3u;
        song.snd[t].ldest &= 3u;
        song.snd[t].mono &= 1u;
        song.snd[t].mute &= 1u;
        if (song.pedal[t] > NPEDAL)
            song.pedal[t] = 0;
        song.variant[t] &= 7u;
        for (i = 0; i < 4; i++)
            song.macro[t][i] = (uint8_t)clamp(song.macro[t][i], 0, 127);
    }
    {
        uint8_t *b = (uint8_t *)&song.fx;
        for (i = 0; i < (int)sizeof(fx_t); i++)
            b[i] = (uint8_t)clamp(b[i], 0, 127);
    }
    for (s = 0; s < NSEC; s++)
        for (t = 0; t < NTRK; t++)
            for (i = 0; i < NSTEP; i++) {
                step_t *p = &song.pat[s][t][i];
                p->note = (uint8_t)clamp(p->note, 0, 127);
                p->vel = (uint8_t)clamp(p->vel, 1, 127);
                p->chance = (uint8_t)clamp(p->chance, 0, 100);
            }
    for (i = 0; i < 16; i++) {
        song.arr[i] %= NSEC;
        song.rep[i] = (uint8_t)clamp(song.rep[i], 1, 8);
    }
    song.arr_len = (uint8_t)clamp(song.arr_len, 0, 16);
    song.song_mode &= 1u;
    song.root %= 12u;
    song.scale %= NSCALE;
    song.lock &= 1u;
    song.arp_on &= 1u;
    song.arp_mode %= 4u;
    song.arp_rate %= 4u;
    song.arp_oct = (uint8_t)clamp(song.arp_oct, 1, 3);
    song.arp_gate = (uint8_t)clamp(song.arp_gate, 10, 100);
    song.maxvol = (uint8_t)clamp(song.maxvol, 0, 127);
    song.velmode %= 4u;
    song.midi_out &= 1u;
    song.midi_ch &= 15u;
    song.transp = (int8_t)clamp(song.transp, -12, 12);
    song.qgrid = (uint8_t)clamp(song.qgrid, 0, 3);
    for (i = 0; i < NFAM; i++)
        song.color[i] %= NPAL;
    return 1;
}

static void song_load(void)
{
    int t;
    if (plat_store_load(OBJ_SETTINGS, &song, sizeof song) != (int)sizeof song || !song_valid()) {
        song_defaults();
        return;
    }
    for (t = 0; t < NTRK; t++)
        eng_snd[t] = song.snd[t];
    eng_fx = song.fx;
}

static volatile uint8_t backup_held;    /* a backup streams the flash (app_backup_hold) */

/* save, then read it back and compare: "verified" means the flash holds this song */
static int song_save(void)
{
    static song_t back;
    const uint8_t *a = (const uint8_t *)&song, *b = (const uint8_t *)&back;
    int i;
    if (backup_held)                     /* a backup is streaming from the flash: SAVE after it */
        return -1;
    song_to_store();
    if (plat_store_save(OBJ_SETTINGS, &song, sizeof song) != 0)
        return -1;
    if (plat_store_load(OBJ_SETTINGS, &back, sizeof back) != (int)sizeof back)
        return -2;
    for (i = 0; i < (int)sizeof song; i++)
        if (a[i] != b[i])
            return -2;
    song_dirty = 0;
    return 0;
}

/* ============================================================= the sequencer === */
static struct {
    volatile uint8_t playing, rec, fill;
    volatile uint8_t step, sub;          /* the step playing, and its quarter */
    volatile uint32_t cycle;             /* how many times the section went round */
    volatile uint8_t arr_pos, arr_count;
    uint32_t left;                       /* frames to the next tick */
    int8_t active[NTRK];                 /* the note each track holds, -1 none */
    uint8_t ratch[NTRK];                 /* this step's ratchet, per track */
    uint8_t tie[NTRK];
    /* the arpeggiator: the held notes (main loop) and where it is (render) */
    volatile uint8_t arp_n;
    uint8_t arp_notes[8];
    int arp_i, arp_dir;
    int8_t arp_play;
    uint32_t arp_ticks;
    volatile int8_t trk;                 /* the track the keys play */
} sq;
static volatile uint8_t step_flash;      /* the render moved a step: the screen redraws the playhead */
static uint32_t rnd_seq = 0xB5297A4Du;
static uint32_t rnd_next(void)
{
    rnd_seq ^= rnd_seq << 13;
    rnd_seq ^= rnd_seq >> 17;
    rnd_seq ^= rnd_seq << 5;
    return rnd_seq;
}

static void midi_note(int on, int note, int vel)
{
    if (!song.midi_out)
        return;
    if (on)
        plat_midi_send(0x09u | (0x90u | song.midi_ch) << 8 | (uint32_t)(note & 127) << 16 | (uint32_t)vel << 24, TO_USB);
    else
        plat_midi_send(0x08u | (0x80u | song.midi_ch) << 8 | (uint32_t)(note & 127) << 16, TO_USB);
}

static uint32_t tick_frames(void)        /* a quarter of a step; swing stretches the even steps */
{
    float spb = SR * 60.0f / (float)song.bpm, q = spb / 16.0f, sw = (float)song.swing * 0.0033f;
    eng_spb = spb;
    return (uint32_t)(q * (sq.step & 1u ? 1.0f - sw : 1.0f + sw));
}

static int cond_ok(uint8_t c)
{
    uint32_t cy = sq.cycle;
    switch (c) {
    case CO_12: return cy % 2u == 0u;
    case CO_22: return cy % 2u == 1u;
    case CO_13: return cy % 3u == 0u;
    case CO_14: return cy % 4u == 0u;
    case CO_34: return cy % 4u == 2u;
    case CO_FILL: return sq.fill;
    case CO_NOFILL: return !sq.fill;
    default: return 1;
    }
}

static void trk_off(int t)
{
    if (sq.active[t] >= 0) {
        eng_note(t, sq.active[t], 0);
        midi_note(0, sq.active[t], 0);
        sq.active[t] = -1;
    }
}

static void step_play(int half)          /* the render: a step starts (half 0), or its half (half 1: the late ones) */
{
    int t, sec = song.sec;
    for (t = 0; t < NTRK; t++) {
        const step_t *p = &song.pat[sec][t][sq.step];
        int late = (song.late[sec][t] >> sq.step) & 1u, slide = p->note && (p->flags & SF_SLIDE) && sq.active[t] >= 0;
        if (half != late)
            continue;
        if (!sq.tie[t] && !slide)
            trk_off(t);
        sq.ratch[t] = 0;
        sq.tie[t] = 0;
        if (!p->note || eng_snd[t].mute || !cond_ok(SF_COND(p->flags)))
            continue;
        if (p->chance < 100 && (int)(rnd_next() % 100u) >= p->chance)
            continue;
        {
            int vel = p->vel + (p->flags & SF_ACCENT ? 30 : 0), old = sq.active[t];
            if (vel > 127)
                vel = 127;
            eng_note(t, p->note, vel);
            midi_note(1, p->note, vel);
            if (slide && old >= 0 && old != p->note) {
                eng_note(t, old, 0);
                midi_note(0, old, 0);
            } else if (old >= 0 && old != p->note && sq.tie[t]) {
                eng_note(t, old, 0);
            }
            sq.active[t] = (int8_t)p->note;
            sq.ratch[t] = (uint8_t)(late ? 0 : SF_RATCH(p->flags));
            sq.tie[t] = (uint8_t)((p->flags & (SF_TIE | SF_SLIDE)) ? 1 : 0);
        }
    }
    if (!half && song.metro && sq.step % 4u == 0u)
        eng_click(sq.step == 0);
}

static void arp_tick(void)
{
    static const uint8_t RATE[4] = {16, 8, 4, 2};   /* ticks per note: 1/4, 1/8, 1/16, 1/32 */
    int n = sq.arp_n, total, idx, t = sq.trk;
    if (!song.arp_on || !n) {
        if (sq.arp_play >= 0) {
            eng_note(t, sq.arp_play, 0);
            midi_note(0, sq.arp_play, 0);
            sq.arp_play = -1;
        }
        sq.arp_ticks = 0;
        return;
    }
    if (sq.arp_ticks % RATE[song.arp_rate] == (uint32_t)(RATE[song.arp_rate] * song.arp_gate / 100) && sq.arp_play >= 0) {
        eng_note(t, sq.arp_play, 0);
        midi_note(0, sq.arp_play, 0);
        sq.arp_play = -1;
    }
    if (sq.arp_ticks++ % RATE[song.arp_rate])
        return;
    total = n * song.arp_oct;
    switch (song.arp_mode) {
    case 0: idx = sq.arp_i % total; sq.arp_i++; break;                  /* up */
    case 1: idx = total - 1 - sq.arp_i % total; sq.arp_i++; break;      /* down */
    case 2:                                                              /* up and down */
        if (total < 2) {
            idx = 0;
            break;
        }
        idx = sq.arp_i % (2 * total - 2);
        if (idx >= total)
            idx = 2 * total - 2 - idx;
        sq.arp_i++;
        break;
    default: idx = (int)(rnd_next() % (uint32_t)total); break;          /* random */
    }
    {
        int note = sq.arp_notes[idx % n] + 12 * (idx / n);
        if (sq.arp_play >= 0) {
            eng_note(t, sq.arp_play, 0);
            midi_note(0, sq.arp_play, 0);
        }
        eng_note(t, note, 100);
        midi_note(1, note, 100);
        sq.arp_play = (int8_t)note;
    }
}

static void seq_tick(void)               /* the render: every quarter of a step, playing or not (the arpeggiator) */
{
    int t;
    arp_tick();
    if (!sq.playing)
        return;
    if (sq.sub == 0) {
        step_play(0);
        step_flash = 1;
    } else {
        for (t = 0; t < NTRK; t++) {
            int r = sq.ratch[t] + 1;
            if (r > 1 && sq.active[t] >= 0 && (sq.sub * r) % 4 == 0) {   /* x2: at 2; x4: at 1, 2, 3 */
                int n = sq.active[t];
                eng_note(t, n, 0);
                eng_note(t, n, 90);
            } else if (r == 3 && sq.active[t] >= 0 && (sq.sub == 1 || sq.sub == 3)) {
                int n = sq.active[t];
                eng_note(t, n, 0);
                eng_note(t, n, 90);
            }
            if (sq.sub == 2 && !sq.tie[t] && sq.ratch[t] == 0 && !((song.late[song.sec][t] >> sq.step) & 1u))
                trk_off(t);
        }
        if (sq.sub == 2)
            step_play(1);                /* the late ones: they sound to the next step */
    }
    if (++sq.sub >= 4) {
        sq.sub = 0;
        if (++sq.step >= song.len[song.sec]) {
            sq.step = 0;
            sq.cycle++;
            if (song.song_mode && song.arr_len) {   /* the arrangement: the next block when this one has repeated */
                if (++sq.arr_count >= song.rep[sq.arr_pos]) {
                    sq.arr_count = 0;
                    sq.arr_pos = (uint8_t)((sq.arr_pos + 1u) % song.arr_len);
                    song.sec = song.arr[sq.arr_pos];
                }
            }
        }
    }
}

static void seq_start(void)
{
    sq.step = 0;
    sq.sub = 0;
    sq.cycle = 0;
    sq.arr_pos = 0;
    sq.arr_count = 0;
    if (song.song_mode && song.arr_len)
        song.sec = song.arr[0];
    sq.left = 0;
    sq.playing = 1;
}
static void seq_stop(void)
{
    int t;
    sq.playing = 0;
    for (t = 0; t < NTRK; t++) {
        sq.tie[t] = 0;
        trk_off(t);
    }
}

static float master_now;
static uint32_t tick_len_now;            /* the frames of the 64th now playing (the recorder's position) */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float L[APP_BLOCK], R[APP_BLOCK];
    uint32_t i, pos = 0;
    float gain = (float)master_q12 / 4096.0f * 8300000.0f, g, step;
    if (n > APP_BLOCK)
        n = APP_BLOCK;
    for (i = 0; i < n; i++)
        L[i] = R[i] = 0.0f;
    while (pos < n) {
        uint32_t m = n - pos;
        if (sq.left == 0) {
            seq_tick();
            sq.left = tick_len_now = tick_frames();
        }
        if (m > sq.left)
            m = sq.left;
        eng_render(L + pos, R + pos, (int)m);
        pos += m;
        sq.left -= m;
    }
    g = master_now;
    step = (gain - g) / (float)n;
    for (i = 0; i < n; i++) {
        g += step;
        lr[2 * i] = (int32_t)(L[i] * g);
        lr[2 * i + 1] = (int32_t)(R[i] * g);
    }
    master_now = gain;
}

void app_panic(void)
{
    sq.playing = 0;
    eng_all_off();
}

/* ============================================================== the drawing === */
/* The screen is drawn in bands (the canvas is at most 240 x 144): every drawing call takes screen coordinates and
 * keeps to the band being drawn. */
#define GREY(v) RGB(v, v, v)
#define C_INK C_BLACK
static int32_t band_y0, band_y1, canvas_top;

static void band_begin(int32_t top, int32_t h)
{
    cv_begin(240, (uint32_t)h, C_BLACK);
    cv_oy = -top;
    cv_y0 = 0;
    cv_y1 = h;
    band_y0 = canvas_top = top;
    band_y1 = top + h;
}

/* ---- the simulator only: "svg FILE" writes the screen as vector shapes and text (for Figma) ---- */
#ifdef PLAT_HOST
static FILE *svg_f;
static int svg_mute;                    /* > 0: what is drawing now is already written (a letter's accent) */
static char *svg_seen[4096];            /* each band draws the screen again: every element once */
static int svg_nseen;
static void svg_put(const char *el)
{
    int i;
    if (!svg_f || svg_mute)
        return;
    for (i = 0; i < svg_nseen; i++)
        if (!strcmp(svg_seen[i], el))
            return;
    if (svg_nseen < 4096)
        svg_seen[svg_nseen++] = strdup(el);
    fprintf(svg_f, "  %s\n", el);
}
static const char *svg_col(uint16_t c)
{
    static char b[4][8];
    static int k;
    unsigned r = (c >> 11) & 31u, g = (c >> 5) & 63u, bl = c & 31u;
    k = (k + 1) & 3;
    snprintf(b[k], 8, "#%02X%02X%02X", (r * 255u + 15u) / 31u, (g * 255u + 31u) / 63u, (bl * 255u + 15u) / 31u);
    return b[k];
}
static void svg_rrect(float x, float y, float w, float h, float r, uint16_t c, float t)
{
    char el[256];
    if (!svg_f || svg_mute)
        return;
    if (r > w * 0.5f) r = w * 0.5f;
    if (r > h * 0.5f) r = h * 0.5f;
    if (t > 0.0f)
        snprintf(el, sizeof el, "<rect x=\"%.2f\" y=\"%.2f\" width=\"%.2f\" height=\"%.2f\" rx=\"%.2f\" fill=\"none\" "
                 "stroke=\"%s\" stroke-width=\"%.2f\"/>", x + t * 0.5f, y + t * 0.5f, w - t, h - t,
                 r > t * 0.5f ? r - t * 0.5f : 0.0f, svg_col(c), t);
    else if (fm_fabsf(w - h) < 0.01f && r >= w * 0.5f - 0.01f)
        snprintf(el, sizeof el, "<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"%s\"/>", x + w * 0.5f, y + h * 0.5f,
                 w * 0.5f, svg_col(c));
    else
        snprintf(el, sizeof el, "<rect x=\"%.2f\" y=\"%.2f\" width=\"%.2f\" height=\"%.2f\" rx=\"%.2f\" fill=\"%s\"/>",
                 x, y, w, h, r, svg_col(c));
    svg_put(el);
}
static void svg_line(float ax, float ay, float bx, float by, float t, uint16_t c)
{
    char el[256];
    if (!svg_f || svg_mute)
        return;
    snprintf(el, sizeof el, "<line x1=\"%.2f\" y1=\"%.2f\" x2=\"%.2f\" y2=\"%.2f\" stroke=\"%s\" stroke-width=\"%.2f\" "
             "stroke-linecap=\"round\"/>", ax, ay, bx, by, svg_col(c), t);
    svg_put(el);
}
static void g_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    if (svg_f && !svg_mute && w > 0 && h > 0) {
        char el[160];
        snprintf(el, sizeof el, "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" fill=\"%s\"/>", (int)x, (int)y,
                 (int)w, (int)h, svg_col(c));
        svg_put(el);
    }
    cv_rect(x, y, w, h, c);
}
#else
#define svg_rrect(x, y, w, h, r, c, t) ((void)0)
#define svg_line(ax, ay, bx, by, t, c) ((void)0)
#define g_rect cv_rect
#endif

static inline uint16_t mix565(uint16_t a, uint16_t b, int t)   /* t 0..256: a → b */
{
    int r = ((a >> 11) * (256 - t) + (b >> 11) * t) >> 8, g = (((a >> 5) & 63) * (256 - t) + ((b >> 5) & 63) * t) >> 8;
    int bl = ((a & 31) * (256 - t) + (b & 31) * t) >> 8;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
static inline void px_blend(int32_t x, int32_t y, uint16_t c, int a)   /* a 0..256 */
{
    uint16_t *p;
    if (a <= 0 || (uint32_t)x >= 240u || y < band_y0 || y >= band_y1)
        return;
    p = &cv_px[(uint32_t)(y - canvas_top) * 240u + (uint32_t)x];
    *p = a >= 256 ? swap16(c) : swap16(mix565(swap16(*p), c, a));
}

/* a rounded rectangle, filled (t = 0) or outlined t pixels wide; anti-aliased by its signed distance */
static void g_rrect(float x, float y, float w, float h, float r, uint16_t c, float t)
{
    int32_t y0 = (int32_t)y, y1 = (int32_t)(y + h + 1.0f), x0 = (int32_t)x, x1 = (int32_t)(x + w + 1.0f), i, j;
    float cx = x + w * 0.5f, cy = y + h * 0.5f, hw = w * 0.5f - r, hh = h * 0.5f - r;
    svg_rrect(x, y, w, h, r, c, t);
    if (y0 < band_y0)
        y0 = band_y0;
    if (y1 > band_y1)
        y1 = band_y1;
    for (j = y0; j < y1; j++) {
        float qy = fm_fabsf((float)j + 0.5f - cy) - hh;
        for (i = x0; i < x1; i++) {
            float qx = fm_fabsf((float)i + 0.5f - cx) - hw, d, a;
            if (qx <= -1.0f && qy <= -1.0f && t == 0.0f) {   /* inside, away from the edge */
                px_blend(i, j, c, 256);
                continue;
            }
            if (qx > 0.0f && qy > 0.0f)
                d = fm_sqrtf(qx * qx + qy * qy) - r;
            else
                d = (qx > qy ? qx : qy) - r;
            a = fm_clampf(0.5f - d, 0.0f, 1.0f);
            if (t > 0.0f)
                a -= fm_clampf(0.5f - (d + t), 0.0f, 1.0f);
            if (a > 0.0f)
                px_blend(i, j, c, (int)(a * 256.0f));
        }
    }
}
static void g_disc(float cx, float cy, float r, uint16_t c) { g_rrect(cx - r, cy - r, 2 * r, 2 * r, r, c, 0.0f); }
static void g_ring(float cx, float cy, float r, uint16_t c, float t) { g_rrect(cx - r, cy - r, 2 * r, 2 * r, r, c, t); }

/* a line t pixels wide, with round ends */
static void g_line(float ax, float ay, float bx, float by, float t, uint16_t c)
{
    int32_t x0 = (int32_t)fm_minf(ax, bx) - (int32_t)t - 1, x1 = (int32_t)fm_maxf(ax, bx) + (int32_t)t + 2;
    int32_t y0 = (int32_t)fm_minf(ay, by) - (int32_t)t - 1, y1 = (int32_t)fm_maxf(ay, by) + (int32_t)t + 2, i, j;
    float dx = bx - ax, dy = by - ay, ll = dx * dx + dy * dy, hr = t * 0.5f;
    svg_line(ax, ay, bx, by, t, c);
    if (y0 < band_y0)
        y0 = band_y0;
    if (y1 > band_y1)
        y1 = band_y1;
    for (j = y0; j < y1; j++)
        for (i = x0; i < x1; i++) {
            float px = (float)i + 0.5f - ax, py = (float)j + 0.5f - ay, h = ll > 0.0f ? fm_clampf((px * dx + py * dy) / ll, 0.0f, 1.0f) : 0.0f;
            float ex = px - dx * h, ey = py - dy * h, d = fm_sqrtf(ex * ex + ey * ey) - hr;
            float a = fm_clampf(0.5f - d, 0.0f, 1.0f);
            if (a > 0.0f)
                px_blend(i, j, c, (int)(a * 256.0f));
        }
}

/* ---- text, with the accents and signs the fonts lack drawn on top (UTF-8 in, ASCII glyphs out) ---- */
typedef struct { uint8_t cap, x; } fmet_t;   /* rows from the cell's top to a capital's and an x's top */
static fmet_t met[6];
static const felucca_font_t *const FONTS[6] = {&FONT_T, &FONT_XS, &FONT_S, &FONT_B, &FONT_M, &FONT_L};
static int font_i(const felucca_font_t *f)
{
    int i;
    for (i = 0; i < 6; i++)
        if (FONTS[i] == f)
            return i;
    return 1;
}
static uint8_t glyph_top(const felucca_font_t *f, char ch)
{
    uint32_t gi, w, bpr, y, x;
    const uint8_t *gd;
    if ((uint8_t)ch < f->first || (uint8_t)ch > f->last)
        return (uint8_t)(f->h / 3);
    gi = (uint8_t)ch - f->first;
    w = f->bw[gi];
    bpr = (w + 1u) / 2u;
    gd = f->data + f->off[gi];
#ifdef FONT_TRIM
    (void)bpr;
    (void)x;
    (void)y;
    return gd[1];
#else
    for (y = 0; y < f->h; y++)
        for (x = 0; x < bpr; x++)
            if (gd[y * bpr + x])
                return (uint8_t)y;
    return (uint8_t)(f->h / 3);
#endif
}
static void fonts_measure(void)
{
    int i;
    for (i = 0; i < 6; i++) {
        met[i].cap = glyph_top(FONTS[i], 'H');
        met[i].x = (uint8_t)(FONTS[i]->last >= 'x' ? glyph_top(FONTS[i], 'x') : met[i].cap);
    }
}
static int adv(const felucca_font_t *f, char ch)
{
    if ((uint8_t)ch < f->first || (uint8_t)ch > f->last)
        ch = ' ';
    return f->adv[(uint8_t)ch - f->first];
}
/* the next character of s: its ASCII stand-in, and its mark (0 none, 1 acute, 2 tilde, 3 dot, 4 times, 5 arrow,
 * 6 play, 7 rec dot, 8 diaeresis) */
static const char *uchar(const char *s, char *base, int *mark)
{
    uint8_t c = (uint8_t)s[0];
    *mark = 0;
    if (c < 0x80u) {
        *base = (char)c;
        return s + 1;
    }
    if (c == 0xC3u) {
        uint8_t d = (uint8_t)s[1];
        static const char A[] = "AAAAAAACEEEEIIII", B[] = "aaaaaaaceeeeiiii";
        if (d >= 0x80u && d <= 0x8Fu) { *base = A[d - 0x80u]; *mark = d == 0x81u || d == 0x89u || d == 0x8Du ? 1 : 0; }
        else if (d >= 0xA0u && d <= 0xAFu) { *base = B[d - 0xA0u]; *mark = d == 0xA1u || d == 0xA9u || d == 0xADu ? 1 : 0; }
        else if (d == 0x91u) { *base = 'N'; *mark = 2; }
        else if (d == 0xB1u) { *base = 'n'; *mark = 2; }
        else if (d == 0x93u) { *base = 'O'; *mark = 1; }
        else if (d == 0xB3u) { *base = 'o'; *mark = 1; }
        else if (d == 0x9Au) { *base = 'U'; *mark = 1; }
        else if (d == 0xBAu) { *base = 'u'; *mark = 1; }
        else if (d == 0xBCu) { *base = 'u'; *mark = 8; }
        else if (d == 0x97u) { *base = ' '; *mark = 4; }
        else *base = '?';
        return s + 2;
    }
    if (c == 0xC2u) {
        *base = ' ';
        *mark = s[1] == '\xB7' ? 3 : 0;
        if (s[1] == '\xAA')
            *base = 'a';
        return s + 2;
    }
    if (c == 0xE2u) {                        /* → ▶ ● */
        if ((uint8_t)s[1] == 0x86u && (uint8_t)s[2] == 0x92u) *mark = 5;
        else if ((uint8_t)s[1] == 0x96u && (uint8_t)s[2] == 0xB6u) *mark = 6;
        else if ((uint8_t)s[1] == 0x97u && (uint8_t)s[2] == 0x8Fu) *mark = 7;
        *base = ' ';
        return s + 3;
    }
    *base = '?';
    while ((uint8_t)*++s >= 0x80u && (uint8_t)*s < 0xC0u)
        ;
    return s;
}
static int mark_w(const felucca_font_t *f, int mark, char base)
{
    int h = f->h;
    if (mark == 5 || mark == 6 || mark == 7)
        return h * 2 / 3 + 1;
    if (mark == 3 || mark == 4)
        return adv(f, 'x');
    return adv(f, base);
}
static int32_t tw(const felucca_font_t *f, const char *s)
{
    int32_t w = 0;
    while (*s) {
        char b;
        int m;
        s = uchar(s, &b, &m);
        w += mark_w(f, m, b);
    }
    return w;
}
#ifdef PLAT_HOST
/* the text as SVG text in Barlow Semi Condensed (the faces and sizes the firmware's fonts come from); the arrow,
 * play and rec signs, which Barlow lacks, as shapes */
static void svg_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    static const uint8_t BASE[6] = {10, 12, 13, 13, 19, 25}, PX[6] = {10, 12, 15, 15, 23, 31};
    static const short WGHT[6] = {600, 600, 500, 700, 600, 700};
    int fi = font_i(f);
    char run[512], el[1024];
    int n = 0;
    int32_t rx = x;
    if (!svg_f || svg_mute)
        return;
    for (;;) {
        const char *p = s;
        char b;
        int m, w;
        if (*s)
            s = uchar(s, &b, &m);
        if (!*p || (m >= 5 && m <= 7)) {     /* the end of a run */
            int k = 0;
            while (k < n && run[k] == ' ')
                k++;
            if (k < n) {
                int32_t lead = 0, i;
                char esc[700], *e = esc;
                for (i = 0; i < k; i++)
                    lead += adv(f, ' ');
                for (i = k; i < n && e < esc + sizeof esc - 8; i++) {
                    if (run[i] == '&') { memcpy(e, "&amp;", 5); e += 5; }
                    else if (run[i] == '<') { memcpy(e, "&lt;", 4); e += 4; }
                    else if (run[i] == '>') { memcpy(e, "&gt;", 4); e += 4; }
                    else *e++ = run[i];
                }
                *e = 0;
                snprintf(el, sizeof el, "<text x=\"%d\" y=\"%d\" font-family=\"Barlow Semi Condensed\" font-weight=\"%d\" "
                         "font-size=\"%d\" fill=\"%s\" xml:space=\"preserve\">%s</text>", (int)(rx + lead),
                         (int)(y + BASE[fi]), WGHT[fi], PX[fi], svg_col(c), esc);
                svg_put(el);
            }
            n = 0;
            if (!*p)
                return;
        }
        w = mark_w(f, m, b);
        if (m >= 5 && m <= 7) {
            float cx = (float)x + (float)w * 0.5f, cy = (float)y + ((float)met[fi].cap + (float)f->h * 0.72f) * 0.5f;
            float r = (float)f->h * 0.24f;
            if (m == 6) {
                snprintf(el, sizeof el, "<path d=\"M%.2f %.2fL%.2f %.2fL%.2f %.2fZ\" fill=\"%s\"/>", cx - r * 0.55f,
                         cy - r, cx + r * 1.2f, cy, cx - r * 0.55f, cy + r, svg_col(c));
                svg_put(el);
            } else if (m == 7)
                svg_rrect(cx - r * 0.85f, cy - r * 0.85f, r * 1.7f, r * 1.7f, r * 0.85f, c, 0.0f);
            else {
                float t = fm_maxf(1.2f, (float)f->h / 15.0f);
                svg_line(cx - r, cy, cx + r, cy, t, c);
                svg_line(cx + r * 0.2f, cy - r * 0.7f, cx + r, cy, t, c);
                svg_line(cx + r * 0.2f, cy + r * 0.7f, cx + r, cy, t, c);
            }
            x += w;
            rx = x;
            continue;
        }
        if (n == 0)
            rx = x;
        if (n < (int)sizeof run - 4) {         /* the letter as it was written (UTF-8) */
            int len = (int)(s - p);
            memcpy(run + n, p, (size_t)len);
            n += len;
        }
        x += w;
    }
}
#endif
static int32_t tx(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    int fi = font_i(f);
    float sc = (float)f->h / 15.0f;
#ifdef PLAT_HOST
    int32_t end;
    if (svg_f && !svg_mute) {
        svg_text(x, y, f, s, c);
        svg_mute++;
        end = tx(x, y, f, s, c);
        svg_mute--;
        return end;
    }
#endif
    if (y + (int32_t)f->h <= band_y0 || y >= band_y1)
        return x + tw(f, s);
    while (*s) {
        char b, one[2] = {0, 0};
        int m, w;
        s = uchar(s, &b, &m);
        w = mark_w(f, m, b);
        if (m >= 3 && m <= 7) {
            float cx = (float)x + (float)w * 0.5f, cy = (float)y + ((float)met[fi].cap + (float)f->h * 0.72f) * 0.5f;
            float r = (float)f->h * 0.24f;
            if (m == 3)
                g_disc(cx, cy, fm_maxf(1.0f, sc), c);
            else if (m == 4) {
                g_line(cx - r * 0.6f, cy - r * 0.6f, cx + r * 0.6f, cy + r * 0.6f, fm_maxf(1.2f, sc), c);
                g_line(cx - r * 0.6f, cy + r * 0.6f, cx + r * 0.6f, cy - r * 0.6f, fm_maxf(1.2f, sc), c);
            } else if (m == 5) {
                g_line(cx - r, cy, cx + r, cy, fm_maxf(1.2f, sc), c);
                g_line(cx + r * 0.2f, cy - r * 0.7f, cx + r, cy, fm_maxf(1.2f, sc), c);
                g_line(cx + r * 0.2f, cy + r * 0.7f, cx + r, cy, fm_maxf(1.2f, sc), c);
            } else if (m == 6) {
                int32_t j;
                for (j = (int32_t)(cy - r); j <= (int32_t)(cy + r); j++) {
                    float half = (r - fm_fabsf((float)j + 0.5f - cy)) * 1.1f;
                    if (half > 0.0f)
                        g_rect((int32_t)(cx - r * 0.55f), j, (int32_t)(half * 1.6f) + 1, 1, c);
                }
            } else
                g_disc(cx, cy, r * 0.85f, c);
        } else {
            one[0] = b;
            cv_text(x, y, f, one, c);
            if (m == 1 || m == 2 || m == 8) {
                int up = b >= 'A' && b <= 'Z';
                float top = (float)y + (up ? met[fi].cap : met[fi].x), cx = (float)x + (float)w * 0.5f - 0.5f;
                float lw = fm_maxf(1.1f, sc * 1.1f);
                if (m == 1)
                    g_line(cx - 0.5f * sc, top - 1.5f * sc, cx + 1.6f * sc, top - 3.6f * sc - (up ? 0.0f : 0.5f), lw, c);
                else if (m == 2) {
                    g_line(cx - 2.2f * sc, top - 1.8f * sc, cx - 0.6f * sc, top - 3.0f * sc, lw, c);
                    g_line(cx - 0.6f * sc, top - 3.0f * sc, cx + 0.8f * sc, top - 1.8f * sc, lw, c);
                    g_line(cx + 0.8f * sc, top - 1.8f * sc, cx + 2.3f * sc, top - 3.0f * sc, lw, c);
                } else {
                    g_disc(cx - 1.6f * sc, top - 2.2f * sc, 0.9f * sc, c);
                    g_disc(cx + 1.6f * sc, top - 2.2f * sc, 0.9f * sc, c);
                }
            }
        }
        x += w;
    }
    return x;
}
static int32_t txr(int32_t xr, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { return tx(xr - tw(f, s), y, f, s, c); }
static int32_t txc(int32_t xc, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { return tx(xc - tw(f, s) / 2, y, f, s, c); }

static void stxt(char *d, const char *s, int max)   /* copy */
{
    int i = 0;
    while (s && s[i] && i < max - 1) {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}
static void scat(char *d, const char *s, int max)
{
    int i = 0;
    while (d[i])
        i++;
    stxt(d + i, s, max - i);
}
static void itos(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}
static void note_text(int note, char *b)
{
    char o[8];
    stxt(b, NOTE_NAME[note % 12], 4);
    itos(note / 12 - 1, o);
    scat(b, o, 8);
}

/* ---- the pieces of a screen ---- */
#define CARD_X 6
#define CARD_Y 24
#define CARD_W 228
#define CARD_H 210
#define PAD 12
/* The grid every screen keeps to: rows on 4 px, the content between x 18 and 222 (204 px), four columns of 51.
 *   status 0..24 · card 24..234 · header row 36 (22 high) · body 66..170 · knobs 178..218
 *   dark screens: head card 24..80 (rows 32 and 58) · list 88..218 (five rows of 26) · hints 224 */
#define GX0 18
#define GX1 222
#define GW 204
#define GCOL 51
#define ROW_HEAD 36
#define ROW_BODY 66
#define ROW_KNOBS 178
#define ROW_LIST 88
#define ROW_HINTS 224

/* s cut to fit w pixels in f: whole characters, a dot where it was cut */
static void fit(const felucca_font_t *f, const char *s, int32_t w, char *out, int max)
{
    int n;
    stxt(out, s, max);
    if (tw(f, out) <= w)
        return;
    n = 0;
    while (out[n])
        n++;
    while (n > 0) {
        do
            n--;
        while (n > 0 && ((uint8_t)out[n] & 0xC0u) == 0x80u);   /* (a whole UTF-8 character) */
        out[n] = '.';
        out[n + 1] = 0;
        if (tw(f, out) <= w)
            return;
    }
}
static int32_t txf(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, int32_t w)
{
    char b[48];
    fit(f, s, w, b, 48);
    return tx(x, y, f, b, c);
}
static int32_t txrf(int32_t xr, int32_t y, const felucca_font_t *f, const char *s, uint16_t c, int32_t w)
{
    char b[48];
    fit(f, s, w, b, 48);
    return txr(xr, y, f, b, c);
}

static void g_pill(int32_t x, int32_t y, const char *s, uint16_t ink, uint16_t fill, const felucca_font_t *f)
{
    int32_t w = tw(f, s) + 20, h = (int32_t)f->h + 7;
    if (fill != 0x0001u)
        g_rrect((float)x, (float)y, (float)w, (float)h, (float)h * 0.5f, fill, 0.0f);
    else
        g_rrect((float)x, (float)y, (float)w, (float)h, (float)h * 0.5f, ink, 1.5f);
    tx(x + 10, y + 4, f, s, fill != 0x0001u ? (fill == ink ? C_WHITE : ink) : ink);
}
#define NOFILL 0x0001u
static int32_t g_pill_w(const char *s, const felucca_font_t *f) { return tw(f, s) + 20; }

/* a row of segments, the current one filled; right-aligned at xr, at most maxw wide (a smaller face if need be) */
static int32_t toggle_w(const felucca_font_t *f, const char *const *items, int n)
{
    int32_t w = 8;
    int i;
    for (i = 0; i < n; i++)
        w += tw(f, items[i]) + 14;
    return w;
}
static void g_toggle(int32_t xr, int32_t y, const char *const *items, int n, int cur, uint16_t ink, uint16_t bg, int32_t maxw)
{
    const felucca_font_t *f = toggle_w(&FONT_XS, items, n) <= maxw ? &FONT_XS : &FONT_T;
    int32_t w = toggle_w(f, items, n), i, x, h = 22, ty = f == &FONT_XS ? 5 : 6;
    x = xr - w;
    g_rrect((float)x, (float)y, (float)w, (float)h, 11.0f, ink, 1.5f);
    x += 4;
    for (i = 0; i < n; i++) {
        int32_t iw = tw(f, items[i]) + 14;
        if (i == cur)
            g_rrect((float)x, (float)y + 3.0f, (float)iw, (float)h - 6.0f, 8.0f, ink, 0.0f);
        txc(x + iw / 2, y + ty, f, items[i], i == cur ? bg : ink);
        x += iw;
    }
}
/* segments of equal width across w (Instrumento's three lists) */
static void g_segments(int32_t x, int32_t y, int32_t w, const char *const *items, int n, int cur, uint16_t ink, uint16_t bg)
{
    int32_t i, h = 22, iw = (w - 8) / n;
    g_rrect((float)x, (float)y, (float)w, (float)h, 11.0f, ink, 1.5f);
    for (i = 0; i < n; i++) {
        int32_t sx = x + 4 + i * iw;
        const felucca_font_t *f = tw(&FONT_XS, items[i]) <= iw - 8 ? &FONT_XS : &FONT_T;
        if (i == cur)
            g_rrect((float)sx, (float)y + 3.0f, (float)iw, (float)h - 6.0f, 8.0f, ink, 0.0f);
        txc(sx + iw / 2, y + (f == &FONT_XS ? 5 : 6), f, items[i], i == cur ? bg : ink);
    }
}

/* four knob columns: label, value, a thin bar */
typedef struct { const char *lab; char val[12]; int frac; uint8_t lit; } kcol_t;
static void knobs_draw(int32_t y, const kcol_t *k, uint16_t ink, uint16_t dim)
{
    int i;
    for (i = 0; i < 4; i++) {
        int32_t x = GX0 + i * GCOL, w = GCOL - 5;
        if (!k[i].lab)
            continue;
        txf(x, y, &FONT_T, k[i].lab, k[i].lit ? ink : mix565(ink, dim, 110), w);
        if (tw(&FONT_M, k[i].val) <= w)
            tx(x, y + 11, &FONT_M, k[i].val, ink);
        else if (tw(&FONT_B, k[i].val) <= w)
            tx(x, y + 16, &FONT_B, k[i].val, ink);
        else
            txf(x, y + 17, &FONT_XS, k[i].val, ink, w);
        g_rect(x, y + 38, w - 2, 2, dim);
        g_rect(x, y + 38, (w - 2) * k[i].frac / 127, 2, ink);
    }
}

/* ---- the selector (variant B): the list slides under a fixed window, the chosen row bright ---- */
#define LIST_ROWS 5
#define LIST_PITCH 26
typedef struct { int n, sel; float shown; uint32_t t0; float from; int rows; float mark, mark_from; } list_t;
#define LROWS(l) ((l)->rows ? (l)->rows : LIST_ROWS)
static void list_set(list_t *l, int sel)
{
    int ws_old, ws;
    if (sel < 0)
        sel = 0;
    if (sel > l->n - 1)
        sel = l->n - 1;
    ws_old = clamp(l->sel - LROWS(l) / 2, 0, l->n > LROWS(l) ? l->n - LROWS(l) : 0);
    ws = clamp(sel - LROWS(l) / 2, 0, l->n > LROWS(l) ? l->n - LROWS(l) : 0);
    (void)ws_old;
    l->from = l->shown;
    l->mark_from = l->mark;
    l->t0 = plat_ms();
    l->sel = sel;
    (void)ws;
}
/* the window's top and the marker's row, both easing out over 180 ms. Variant B: the chosen row in the middle,
 * the window held at the ends (no empty rows); the marker slides to the chosen row either way */
#define LIST_MS 180u
static float list_top(const list_t *l)
{
    return (float)clamp(l->sel - LROWS(l) / 2, 0, l->n > LROWS(l) ? l->n - LROWS(l) : 0);
}
static float list_pos(list_t *l, int *moving)
{
    float target = list_top(l), t;
    uint32_t dt = plat_ms() - l->t0;
    if (dt >= LIST_MS || (l->from == target && l->mark_from == (float)l->sel)) {
        l->shown = target;
        l->mark = (float)l->sel;
        *moving = 0;
        return target;
    }
    t = (float)dt / (float)LIST_MS;
    t = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
    l->shown = l->from + (target - l->from) * t;
    l->mark = l->mark_from + ((float)l->sel - l->mark_from) * t;
    *moving = 1;
    return l->shown;
}
typedef void (*item_fn)(int i, char *lab, char *val);
static const uint8_t DIST_GREY[5] = {255, 166, 122, 86, 60};
static int list_draw(list_t *l, int32_t y0, item_fn item, uint16_t valc)
{
    int moving, i;
    float top = list_pos(l, &moving);
    int32_t clip0 = y0, clip1 = y0 + LROWS(l) * LIST_PITCH;
    int32_t sb0 = band_y0, sb1 = band_y1;
    if (band_y0 < clip0)                 /* the rows keep inside the window */
        band_y0 = clip0;
    if (band_y1 > clip1)
        band_y1 = clip1;
    if (band_y0 < band_y1) {
        int32_t oy = cv_oy;
        int32_t cy0 = cv_y0, cy1 = cv_y1;
        cv_y0 = band_y0 - canvas_top;
        cv_y1 = band_y1 - canvas_top;
        for (i = (int)fm_floorf(top) - 1; i <= (int)fm_floorf(top) + LROWS(l) + 1; i++) {
            char lab[40], val[24];
            int d;
            int32_t y;
            uint16_t c;
            if (i < 0 || i >= l->n)
                continue;
            y = y0 + (int32_t)(((float)i - top) * LIST_PITCH);
            d = i - l->sel;
            if (d < 0)
                d = -d;
            c = GREY(DIST_GREY[d > 4 ? 4 : d]);
            lab[0] = val[0] = 0;
            item(i, lab, val);
#ifdef PLAT_HOST
            if (y + LIST_PITCH <= clip0 || y >= clip1)   /* (the SVG: the rows the window hides are left out) */
                svg_mute++;
#endif
            {
                const felucca_font_t *vf = i == l->sel ? &FONT_B : &FONT_S;
                int32_t vw = val[0] ? tw(vf, val) : 0;
                if (vw > 96)
                    vw = 96;
                txf(GX0, y + 1, &FONT_M, lab, c, GW - vw - (vw ? 10 : 0));
                if (val[0])
                    txrf(GX1, y + 7, vf, val, i == l->sel ? valc : c, 96);
            }
#ifdef PLAT_HOST
            if (y + LIST_PITCH <= clip0 || y >= clip1)
                svg_mute--;
#endif
        }
        {
            float my = (float)y0 + (l->mark - top) * LIST_PITCH + 4.0f;
            g_rrect((float)GX0 - 10.0f, my, 4.0f, 18.0f, 2.0f, valc, 0.0f);
        }
        cv_y0 = cy0;
        cv_y1 = cy1;
        (void)oy;
    }
    band_y0 = sb0;
    band_y1 = sb1;
    return moving;
}

/* ============================================================== the screens === */
enum { S_TEMA, S_SECCION, S_PASO, S_ARREGLO, S_ESCALA, S_ARP, S_GRABAR, S_CAPAS, S_AUTO, S_INSTR, S_CIRC, S_PEDAL,
       S_FILTRO, S_VOZ, S_ENV, S_LFO, S_MEZCLA, S_EFECTOS, S_PERF, S_ESCEN, S_GUARDAR, S_MIDI, S_AJUSTES, S_SAMPLES,
       S_COLORES, S_ATAJOS, NS };
typedef struct { uint8_t fam, dark; const char *status, *title; uint8_t np; const char *pages[3]; } scr_t;
static const scr_t SCR[NS] = {
    {FAM_TEMA, 0, TR("TEMA", "SONG"), TR("Tema", "Song"), 0, {0}},
    {FAM_SECCION, 0, TR("SECCIÓN", "SECTION"), TR("Sección", "Section"), 0, {0}},
    {FAM_SECCION, 0, TR("PASO", "STEP"), TR("Paso", "Step"), 3, {TR("NOTA", "NOTE"), TR("AZAR", "CHANCE"), "COND"}},
    {FAM_ARREGLO, 1, TR("ARREGLO", "ARRANGEMENT"), TR("Arreglo", "Arrangement"), 0, {0}},
    {FAM_SECCION, 0, TR("ESCALA", "SCALE"), TR("Escala", "Scale"), 0, {0}},
    {FAM_SECCION, 0, TR("ARPEGIO", "ARPEGGIO"), TR("Arpegio", "Arpeggio"), 0, {0}},
    {FAM_GRABAR, 0, TR("GRABAR", "RECORD"), TR("Grabar", "Record"), 0, {0}},
    {FAM_GRABAR, 0, TR("CAPAS", "LAYERS"), TR("Capas", "Layers"), 0, {0}},
    {FAM_GRABAR, 0, TR("AUTOMATIZACIÓN", "AUTOMATION"), TR("Automatización", "Automation"), 0, {0}},
    {FAM_SONIDO, 1, TR("INSTRUMENTO", "INSTRUMENT"), TR("Instrumento", "Instrument"), 3, {TR("CIRCUITOS", "CIRCUITS"), TR("PEDALES", "PEDALS"), "FELUCCA"}},
    {FAM_SONIDO, 0, TR("CIRCUITO", "CIRCUIT"), TR("Circuito", "Circuit"), 2, {"OSC", "TUNE"}},
    {FAM_SONIDO, 1, TR("PEDALES", "PEDALS"), TR("Pedales", "Pedals"), 0, {0}},
    {FAM_SONIDO, 0, TR("FILTRO", "FILTER"), TR("Filtro", "Filter"), 3, {"LP", "HP", "BP"}},
    {FAM_SONIDO, 0, TR("VOZ", "VOICE"), TR("Voz", "Voice"), 0, {0}},
    {FAM_SONIDO, 0, TR("ENVOLVENTES", "ENVELOPES"), TR("Envolventes", "Envelopes"), 2, {"AMP", "ENV 2"}},
    {FAM_SONIDO, 0, "LFO", "LFO", 0, {0}},
    {FAM_MEZCLA, 1, TR("MEZCLA", "MIX"), TR("Mezcla", "Mix"), 0, {0}},
    {FAM_MEZCLA, 0, TR("EFECTOS", "EFFECTS"), TR("Efectos", "Effects"), 2, {"DELAY", "REVERB"}},
    {FAM_MEZCLA, 1, "PERFORMANCE", "Performance", 0, {0}},
    {FAM_MEZCLA, 1, TR("ESCENARIO", "STAGE"), TR("Escenario", "Stage"), 0, {0}},
    {FAM_GUARDAR, 0, TR("GUARDAR", "SAVE"), TR("Guardar", "Save"), 0, {0}},
    {FAM_SISTEMA, 1, "MIDI", "MIDI", 0, {0}},
    {FAM_SISTEMA, 1, TR("AJUSTES", "SETTINGS"), TR("Ajustes", "Settings"), 0, {0}},
    {FAM_SISTEMA, 0, "SAMPLES", "Samples", 0, {0}},
    {FAM_SISTEMA, 1, TR("COLORES", "COLOURS"), TR("Colores", "Colours"), 0, {0}},
    {FAM_TEMA, 1, TR("ATAJOS", "SHORTCUTS"), TR("Atajos", "Shortcuts"), 0, {0}},
};

static struct {
    uint8_t scr, prev, page[NS];
    uint8_t last_k;                      /* the knob touched last (the big readout) */
    uint32_t keys, btn;
    uint32_t home_t;                     /* HOME went down (0: up) */
    uint8_t home_used, atajos;
    int8_t oct;
    uint8_t cur;                         /* the step under the cursor (Sección, Paso, Grabar) */
    char msg[2][28];
    uint32_t msg_until;
    int32_t dirty0, dirty1;              /* the rows to draw again */
    uint32_t drawn_at;
    int8_t held[NKEYS];                  /* the note each key plays, -1 none */
    uint8_t save_state, confirm_reset, seq_next;
    int8_t last_note[NTRK];
    uint8_t vel[NKEYS];
} ui;
static list_t lists[NS];

static void ui_dirty(int32_t y0, int32_t y1)
{
    if (ui.dirty0 >= ui.dirty1) {
        ui.dirty0 = y0;
        ui.dirty1 = y1;
    } else {
        if (y0 < ui.dirty0)
            ui.dirty0 = y0;
        if (y1 > ui.dirty1)
            ui.dirty1 = y1;
    }
}
static void ui_dirty_all(void) { ui_dirty(0, 240); }

void app_say(const char *a, const char *b)
{
    stxt(ui.msg[0], a, 28);
    stxt(ui.msg[1], b, 28);
    ui.msg_until = plat_ms() + 1300u;
    ui_dirty(0, 24);
    if (ann_on()) {
        char t[60];
        stxt(t, a, 60);
        scat(t, " ", 60);
        scat(t, b, 60);
        ann_say(t, 0, ANN_NOW);
    }
}

/* ---- knobs ---- */
enum { FV_PCT, FV_TIME, FV_HZ, FV_BIP, FV_LIST, FV_OCT, FV_RAW, FV_PAN, FV_NOTE, FV_ONOFF, FV_BPM, FV_RATIO, FV_FINE,
       FV_PCT100, FV_FE, FV_STEP };
typedef struct { const char *lab; uint8_t *p; uint8_t lo, hi, fmt; const char *const *names; int8_t aux; } knob_t;
static const char *const ONOFF[2] = {"OFF", "ON"};
static const char *const LSHAPE[4] = {"Sine", "Tri", "Square", "Random"};
static const char *const LDEST[4] = {"Pitch", "Cutoff", "Amp", "Pan"};
static const char *const VMODE[2] = {"Poly", "Mono"};
static const char *const ARPMODE[4] = {"Up", "Down", "Up/Dn", "Random"};
static const char *const ARPRATE[4] = {"1/4", "1/8", "1/16", "1/32"};
static const char *const DLTIME[8] = {"1/32", "1/16", "3/32", "1/8", "3/16", "1/4", "3/8", "1/2"};
static const char *const CONDN[NCOND] = {TR("Siempre", "Always"), "1:2", "2:2", "1:3", "1:4", "3:4", "FILL", "!FILL"};
static const char *const RATCHN[4] = {"x1", "x2", "x3", "x4"};
static const char *const VELMODE[4] = {TR("Fija", "Fixed"), TR("Suave", "Soft"), TR("Media", "Medium"), TR("Fuerte", "Hard")};

static const uint8_t GRID_64[4] = {16, 8, 4, 2};  /* a grid's unit, in 64ths */
static const char *const GRID_NAME[4] = {"1/4", "1/8", "1/16", "1/32"};
static void fmt_val(const knob_t *k, char *b)
{
    int v = *k->p;
    b[0] = 0;
    switch (k->fmt) {
    case FV_PCT: itos(v * 100 / 127, b); break;
    case FV_PCT100: itos(v, b); scat(b, "%", 12); break;
    case FV_RAW: itos(v, b); break;
    case FV_STEP: itos(v + 1, b); break;
    case FV_BPM: itos(v, b); break;
    case FV_BIP: itos((v - 64) * 100 / 64, b); if (v > 64) { char t[12] = "+"; scat(t, b, 12); stxt(b, t, 12); } break;
    case FV_OCT: itos(v - 2, b); if (v > 2) { char t[12] = "+"; scat(t, b, 12); stxt(b, t, 12); } break;
    case FV_FINE: itos((v - 64) * 50 / 64, b); break;
    case FV_PAN: if (v == 64) stxt(b, "C", 12); else { stxt(b, v < 64 ? "L" : "R", 12); { char t[8]; itos((v < 64 ? 64 - v : v - 64) * 50 / 64, t); scat(b, t, 12); } } break;
    case FV_NOTE: if (v) note_text(v, b); else stxt(b, "--", 12); break;
    case FV_ONOFF: stxt(b, ONOFF[v & 1], 12); break;
    case FV_LIST: stxt(b, k->names[v], 12); break;
    case FV_FE: {                        /* a Felucca value: its name, or the number in the engine's range */
        int e = eng_snd[sq.trk].circ - CI_FE, x = fe_min(e, k->aux) + v;
        const char *nm = fe_value_name(e, k->aux, x);
        if (nm)
            stxt(b, nm, 12);
        else
            itos(x, b);
    } break;
    case FV_RATIO: { static const char *const R[10] = {"0.5", "1", "1.5", "2", "3", "4", "5", "6", "7", "8"}; stxt(b, R[v * 9 / 127], 12); } break;
    case FV_TIME: {
        float s = 0.001f * fm_exp2f((float)v / 127.0f * 13.0f);
        if (s < 1.0f) { itos((int32_t)(s * 1000.0f), b); scat(b, "ms", 12); }
        else { itos((int32_t)s, b); scat(b, ".", 12); { char t[4]; itos((int32_t)(s * 10.0f) % 10, t); scat(b, t, 12); } scat(b, "s", 12); }
    } break;
    case FV_HZ: {
        float hz = 20.0f * fm_exp2f((float)v / 127.0f * 9.5f);
        if (hz < 1000.0f) itos((int32_t)hz, b);
        else { itos((int32_t)(hz / 1000.0f), b); scat(b, "k", 12); { char t[4]; itos((int32_t)(hz / 100.0f) % 10, t); if (hz < 10000.0f) { scat(b, t, 12); } } }
    } break;
    default: itos(v, b); break;
    }
}

static step_t *step_at(int i) { return &song.pat[song.sec][sq.trk][i % NSTEP]; }
static uint8_t paso_ratch, paso_cond, paso_acc, paso_slide, paso_tie, paso_late;   /* Paso's flags as knob values */

static int screen_knobs(knob_t *k)
{
    sound_t *s = &eng_snd[sq.trk];
    int pg = ui.page[ui.scr];
    for (int i = 0; i < 4; i++)
        k[i] = (knob_t){0, 0, 0, 0, 0, 0};
    switch (ui.scr) {
    case S_TEMA:
        k[0] = (knob_t){"BPM", &song.bpm, 40, 240, FV_BPM, 0};
        k[1] = (knob_t){"SWING", &song.swing, 0, 100, FV_PCT100, 0};
        k[2] = (knob_t){TR("METRÓN.", "CLICK"), &song.metro, 0, 1, FV_ONOFF, 0};
        k[3] = (knob_t){TR("LARGO", "LENGTH"), &song.len[song.sec], 1, 16, FV_RAW, 0};
        return 4;
    case S_SECCION: {
        step_t *p = step_at(ui.cur);
        k[0] = (knob_t){TR("PASO", "STEP"), &ui.cur, 0, 15, FV_STEP, 0};
        k[1] = (knob_t){"NOTE", &p->note, 0, 127, FV_NOTE, 0};
        k[2] = (knob_t){"VELOCITY", &p->vel, 1, 127, FV_RAW, 0};
        k[3] = (knob_t){TR("LARGO", "LENGTH"), &song.len[song.sec], 1, 16, FV_RAW, 0};
        return 4;
    }
    case S_PASO: {
        step_t *p = step_at(ui.cur);
        if (pg == 0) {
            k[0] = (knob_t){"NOTE", &p->note, 0, 127, FV_NOTE, 0};
            k[1] = (knob_t){"VELOCITY", &p->vel, 1, 127, FV_RAW, 0};
            k[2] = (knob_t){"RATCH", &paso_ratch, 0, 3, FV_LIST, RATCHN};
            k[3] = (knob_t){"TIE", &paso_tie, 0, 1, FV_ONOFF, 0};
        } else if (pg == 1) {
            k[0] = (knob_t){"CHANCE", &p->chance, 0, 100, FV_PCT100, 0};
            k[1] = (knob_t){"ACCENT", &paso_acc, 0, 1, FV_ONOFF, 0};
            k[2] = (knob_t){"SLIDE", &paso_slide, 0, 1, FV_ONOFF, 0};
            k[3] = (knob_t){"+1/32", &paso_late, 0, 1, FV_ONOFF, 0};
        } else {
            k[0] = (knob_t){"COND", &paso_cond, 0, NCOND - 1, FV_LIST, CONDN};
        }
        return 4;
    }
    case S_ESCALA:
        k[0] = (knob_t){TR("TÓNICA", "ROOT"), &song.root, 0, 11, FV_LIST, NOTE_NAME};
        k[1] = (knob_t){TR("ESCALA", "SCALE"), &song.scale, 0, NSCALE - 1, FV_RAW, 0};
        k[2] = (knob_t){TR("FIJAR", "LOCK"), &song.lock, 0, 1, FV_ONOFF, 0};
        return 3;
    case S_ARP:
        k[0] = (knob_t){"MODE", &song.arp_mode, 0, 3, FV_LIST, ARPMODE};
        k[1] = (knob_t){"RATE", &song.arp_rate, 0, 3, FV_LIST, ARPRATE};
        k[2] = (knob_t){"OCT", &song.arp_oct, 1, 3, FV_RAW, 0};
        k[3] = (knob_t){"GATE", &song.arp_gate, 10, 100, FV_PCT100, 0};
        return 4;
    case S_GRABAR:
        k[0] = (knob_t){TR("METRÓN.", "CLICK"), &song.metro, 0, 1, FV_ONOFF, 0};
        k[1] = (knob_t){"BPM", &song.bpm, 40, 240, FV_BPM, 0};
        k[2] = (knob_t){TR("PASO", "STEP"), &ui.cur, 0, 15, FV_STEP, 0};
        k[3] = (knob_t){"GRID", &song.qgrid, 0, 3, FV_LIST, GRID_NAME};
        return 4;
    case S_CIRC:
        if (s->circ >= CI_FE && pg < 2) {
            int e = s->circ - CI_FE;
            for (int i = 0; i < 4; i++) {
                int kk = pg * 4 + i;
                k[i] = (knob_t){fe_label(e, kk), &s->fep[kk], 0, (uint8_t)(fe_max(e, kk) - fe_min(e, kk)), FV_FE, 0, (int8_t)kk};
            }
        } else if (pg == 0) {
            for (int i = 0; i < 4; i++)
                k[i] = (knob_t){CIRC_KNOB[s->circ][i], &s->cp[i], 0, 127, s->circ == CI_FM && i == 0 ? FV_RATIO : FV_PCT, 0};
        } else {
            k[0] = (knob_t){"OCT", &s->oct, 0, 4, FV_OCT, 0};
            k[1] = (knob_t){"FINE", &s->fine, 0, 127, FV_FINE, 0};
            k[2] = (knob_t){"LEVEL", &s->level, 0, 127, FV_PCT, 0};
            k[3] = (knob_t){"PAN", &s->pan, 0, 127, FV_PAN, 0};
        }
        return 4;
    case S_PEDAL:
        if (song.pedal[sq.trk] && ui.page[S_PEDAL]) {
            const pedal_t *P = &PEDALS[song.pedal[sq.trk] - 1];
            for (int i = 0; i < 4; i++)
                k[i] = (knob_t){P->mlab[i], &song.macro[sq.trk][i], 0, 127, FV_PCT, 0};
            return 4;
        }
        return 0;
    case S_FILTRO:
        k[0] = (knob_t){"CUTOFF", &s->cutoff, 0, 127, FV_HZ, 0};
        k[1] = (knob_t){"RES", &s->res, 0, 127, FV_PCT, 0};
        k[2] = (knob_t){"DRIVE", &s->drive, 0, 127, FV_PCT, 0};
        k[3] = (knob_t){"ENV", &s->fenv, 0, 127, FV_BIP, 0};
        return 4;
    case S_VOZ:
        k[0] = (knob_t){"MODE", &s->mono, 0, 1, FV_LIST, VMODE};
        k[1] = (knob_t){"GLIDE", &s->glide, 0, 127, FV_PCT, 0};
        k[2] = (knob_t){"SPREAD", &s->spread, 0, 127, FV_PCT, 0};
        k[3] = (knob_t){"VELOCITY", &s->velsens, 0, 127, FV_PCT, 0};
        return 4;
    case S_ENV:
        if (pg == 0) {
            k[0] = (knob_t){"ATTACK", &s->a, 0, 127, FV_TIME, 0};
            k[1] = (knob_t){"DECAY", &s->d, 0, 127, FV_TIME, 0};
            k[2] = (knob_t){"SUSTAIN", &s->s, 0, 127, FV_PCT, 0};
            k[3] = (knob_t){"RELEASE", &s->r, 0, 127, FV_TIME, 0};
        } else {
            k[0] = (knob_t){"ATTACK", &s->a2, 0, 127, FV_TIME, 0};
            k[1] = (knob_t){"DECAY", &s->d2, 0, 127, FV_TIME, 0};
            k[2] = (knob_t){"SUSTAIN", &s->s2, 0, 127, FV_PCT, 0};
            k[3] = (knob_t){"RELEASE", &s->r2, 0, 127, FV_TIME, 0};
        }
        return 4;
    case S_LFO:
        k[0] = (knob_t){"RATE", &s->lrate, 0, 127, FV_PCT, 0};
        k[1] = (knob_t){"DEPTH", &s->ldepth, 0, 127, FV_PCT, 0};
        k[2] = (knob_t){"SHAPE", &s->lshape, 0, 3, FV_LIST, LSHAPE};
        k[3] = (knob_t){"DEST", &s->ldest, 0, 3, FV_LIST, LDEST};
        return 4;
    case S_MEZCLA:
        k[0] = (knob_t){"LEVEL", &s->level, 0, 127, FV_PCT, 0};
        k[1] = (knob_t){"PAN", &s->pan, 0, 127, FV_PAN, 0};
        k[2] = (knob_t){"DELAY", &s->sdly, 0, 127, FV_PCT, 0};
        k[3] = (knob_t){"REVERB", &s->srev, 0, 127, FV_PCT, 0};
        return 4;
    case S_EFECTOS:
        if (pg == 0) {
            k[0] = (knob_t){"TIME", &eng_fx.time, 0, 127, FV_PCT, 0};
            k[1] = (knob_t){"FDBK", &eng_fx.fdbk, 0, 127, FV_PCT, 0};
            k[2] = (knob_t){"TONE", &eng_fx.tone, 0, 127, FV_PCT, 0};
            k[3] = (knob_t){"MIX", &eng_fx.mix, 0, 127, FV_PCT, 0};
        } else {
            k[0] = (knob_t){"SIZE", &eng_fx.size, 0, 127, FV_PCT, 0};
            k[1] = (knob_t){"DECAY", &eng_fx.decay, 0, 127, FV_PCT, 0};
            k[2] = (knob_t){"TONE", &eng_fx.rtone, 0, 127, FV_PCT, 0};
            k[3] = (knob_t){"MIX", &eng_fx.rmix, 0, 127, FV_PCT, 0};
        }
        return 4;
    default:
        return 0;
    }
}

static void kcols(knob_t *k, int n, kcol_t *c)
{
    int i;
    for (i = 0; i < 4; i++) {
        c[i].lab = i < n ? k[i].lab : 0;
        c[i].val[0] = 0;
        c[i].frac = 0;
        c[i].lit = (uint8_t)(i == ui.last_k);
        if (c[i].lab && k[i].p) {
            fmt_val(&k[i], c[i].val);
            c[i].frac = k[i].hi > k[i].lo ? (int)(*k[i].p - k[i].lo) * 127 / (k[i].hi - k[i].lo) : 0;
        }
    }
    if (ui.scr == S_FILTRO)              /* the delay's TIME reads as a note length */
        (void)0;
    if (ui.scr == S_EFECTOS && ui.page[S_EFECTOS] == 0)
        stxt(c[0].val, DLTIME[eng_fx.time / 16u], 12);
    if (ui.scr == S_ESCALA)
        stxt(c[1].val, song.scale < 3 ? SCALE_NAME[song.scale] : song.scale == 3 ? "Pent" : song.scale == 4 ? "Pent m" : song.scale == 5 ? "Blues" : "Crom", 12);
}

/* ---- the frame of every screen ---- */
static void status_draw(void)
{
    char t[24];
    int32_t x;
    uint32_t now = plat_ms();
    if (band_y0 >= 24)
        return;
    if (now < ui.msg_until) {            /* a message for a moment */
        x = tx(PAD, 5, &FONT_XS, ui.msg[0], C_WHITE);
        tx(x + 8, 5, &FONT_XS, ui.msg[1], famc(SCR[ui.scr].fam));
        return;
    }
    tx(PAD, 5, &FONT_XS, SCR[ui.scr].status, GREY(150));
    x = 240 - PAD;
    if (sq.playing) {
        itos(song.bpm, t);
        x = txr(x, 5, &FONT_XS, t, C_WHITE) - tw(&FONT_XS, t) - 4;
        x = txr(x, 5, &FONT_XS, "\xE2\x96\xB6", sq.rec ? famc(FAM_GRABAR) : C_WHITE) - tw(&FONT_XS, "\xE2\x96\xB6");
    } else if (sq.rec) {
        x = txr(x, 5, &FONT_XS, "REC", famc(FAM_GRABAR)) - tw(&FONT_XS, "REC");
    }
    t[0] = 'P';
    t[1] = (char)('1' + sq.trk);
    t[2] = 0;
    {
        int32_t w = tw(&FONT_XS, t) + 12;
        x -= w + 8;
        g_rrect((float)x, 3.0f, (float)w, 17.0f, 8.5f, GREY(90), 1.2f);
        tx(x + 6, 5, &FONT_XS, t, C_WHITE);
    }
    if (song.arp_on)
        txr(x - 6, 5, &FONT_XS, "ARP", famc(FAM_SECCION));
}

static void card_begin(uint16_t *bg)
{
    *bg = famc(SCR[ui.scr].fam);
    g_rrect(CARD_X, CARD_Y, CARD_W, CARD_H, 14.0f, *bg, 0.0f);
}
/* a screen's pages: Circuito has Felucca's own two (and TUNE) on a Felucca circuit */
static int scr_pages(int s, const char **pg)
{
    int i;
    if (s == S_CIRC && eng_snd[sq.trk].circ >= CI_FE) {
        int e = eng_snd[sq.trk].circ - CI_FE;
        pg[0] = fe_page_title(e, 0);
        pg[1] = fe_page_title(e, 1);
        pg[2] = "TUNE";
        return 3;
    }
    for (i = 0; i < SCR[s].np; i++)
        pg[i] = SCR[s].pages[i];
    return SCR[s].np;
}
static void card_head(const char *title, uint16_t bg)
{
    const char *pg[3];
    int np = scr_pages(ui.scr, pg);
    g_pill(GX0, ROW_HEAD, title, C_INK, NOFILL, &FONT_S);
    if (np)
        g_toggle(GX1, ROW_HEAD, pg, np, ui.page[ui.scr] < np ? ui.page[ui.scr] : 0, C_INK, bg, GW - g_pill_w(title, &FONT_S) - 8);
}
static void card_knobs(uint16_t bg)
{
    knob_t k[4];
    kcol_t c[4];
    int n = screen_knobs(k);
    kcols(k, n, c);
    knobs_draw(ROW_KNOBS, c, C_INK, mix565(bg, C_INK, 70));
}
/* the big readout: the knob touched last */
static void g_hero(int32_t y, uint16_t ink)
{
    knob_t k[4];
    char v[16];
    int n = screen_knobs(k), i = ui.last_k < n ? ui.last_k : 0;
    if (!n || !k[i].p)
        return;
    fmt_val(&k[i], v);
    if (ui.scr == S_EFECTOS && ui.page[S_EFECTOS] == 0 && i == 0)
        stxt(v, DLTIME[eng_fx.time / 16u], 16);
    txf(GX0, y, &FONT_S, k[i].lab, ink, GW);
    txf(GX0, y + 20, &FONT_L, v, ink, GW);
}

/* the dark screens: a short colour card on top, then the list */
static void head_card(const char *l1, const char *r1, const char *l2, const char *r2)
{
    uint16_t bg = famc(SCR[ui.scr].fam);
    int32_t pw = g_pill_w(l1, &FONT_S), lw = 0;
    g_rrect(CARD_X, CARD_Y, CARD_W, 56, 14.0f, bg, 0.0f);
    g_pill(GX0, 32, l1, C_INK, NOFILL, &FONT_S);
    if (r1 && *r1)
        txrf(GX1, 37, &FONT_XS, r1, C_INK, GW - pw - 8);
    if (l2 && *l2)
        lw = tw(&FONT_S, l2);
    if (r2 && *r2)
        txrf(GX1, 60, &FONT_XS, r2, C_INK, GW - (lw < GW / 2 ? lw : GW / 2) - 8);
    if (l2 && *l2)
        txf(GX0 + 2, 58, &FONT_S, l2, C_INK, r2 && *r2 ? GW / 2 : GW);
}
static void g_hints(const char *a, const char *b)
{
    int32_t bw = b && *b ? tw(&FONT_T, b) : 0;
    txf(GX0, ROW_HINTS, &FONT_T, a, GREY(110), GW - bw - 8);
    if (bw)
        txr(GX1, ROW_HINTS, &FONT_T, b, GREY(110));
}

/* ---- the screens' insides ---- */
static void draw_tema(void)
{
    uint16_t bg;
    static const char *const SEC[4] = {"A", "B", "C", "D"};
    int t;
    char b[24];
    card_begin(&bg);
    g_pill(GX0, ROW_HEAD, TR("Tema", "Song"), C_INK, NOFILL, &FONT_S);
    g_toggle(GX1, ROW_HEAD, SEC, 4, song.sec, C_INK, bg, GW - g_pill_w(TR("Tema", "Song"), &FONT_S) - 8);
    itos(song.bpm, b);
    {
        int32_t x = tx(GX0, ROW_BODY - 2, &FONT_L, b, C_INK);
        tx(x + 6, ROW_BODY + 12, &FONT_XS, "BPM", C_INK);
        txr(GX1, ROW_BODY + 12, &FONT_XS, song.song_mode && song.arr_len ? TR("CANCIÓN", "SONG") : "LOOP", C_INK);
    }
    for (t = 0; t < NTRK; t++) {         /* the tracks: what each plays, and where the step is */
        int32_t y = ROW_BODY + 36 + t * 14, i;
        const char *nm = snd_name(t);
        b[0] = 'P';
        b[1] = (char)('1' + t);
        b[2] = 0;
        tx(GX0, y, &FONT_XS, b, t == sq.trk ? C_INK : mix565(bg, C_INK, 150));
        txf(GX0 + 20, y, &FONT_XS, nm, eng_snd[t].mute ? mix565(bg, C_INK, 90) : C_INK, 64);
        for (i = 0; i < 16; i++) {
            const step_t *p = &song.pat[song.sec][t][i];
            float cx = (float)(GX0 + 90 + i * 7.8f), cy = (float)y + 6.0f;
            if (i >= song.len[song.sec])
                break;
            if (p->note)
                g_disc(cx, cy, 2.6f, C_INK);
            else
                g_disc(cx, cy, 1.0f, mix565(bg, C_INK, 110));
            if (sq.playing && i == sq.step && t == 0)
                (void)0;
        }
    }
    if (sq.playing) {
        float x = (float)(GX0 + 90) + (float)sq.step * 7.8f;
        g_rrect(x - 3.5f, ROW_BODY + 34, 7, 71, 3.5f, C_INK, 1.2f);
    }
    card_knobs(bg);
}

static void draw_seccion(void)
{
    uint16_t bg;
    static const char *const SEC[4] = {"A", "B", "C", "D"};
    char t[24];
    int i;
    card_begin(&bg);
    g_pill(CARD_X + PAD, CARD_Y + PAD, TR("Sección", "Section"), C_INK, NOFILL, &FONT_S);
    g_toggle(GX1, ROW_HEAD, SEC, 4, song.sec, C_INK, bg, GW - g_pill_w(TR("Sección", "Section"), &FONT_S) - 8);
    for (i = 0; i < NSTEP; i++) {         /* the sixteen steps of the track: big, two rows of eight */
        const step_t *p = step_at(i);
        float cx = (float)(CARD_X + PAD + 12 + (i % 8) * 26), cy = (float)(CARD_Y + 60 + (i / 8) * 40);
        int on = p->note != 0, here = sq.playing && i == sq.step, out = i >= song.len[song.sec];
        uint16_t c = out ? mix565(bg, C_INK, 60) : C_INK;
        if (on)
            g_disc(cx, cy, 9.0f, c);
        else
            g_ring(cx, cy, 9.0f, mix565(bg, C_INK, out ? 50 : 120), 1.5f);
        if (i == ui.cur)
            g_ring(cx, cy, 12.5f, C_INK, 1.5f);
        if (here)
            g_disc(cx, cy, 3.5f, on ? bg : C_INK);
        if (p->flags & SF_ACCENT && on)
            g_disc(cx + 8.0f, cy - 8.0f, 2.5f, C_INK);
        if (on && ((song.late[song.sec][sq.trk] >> i) & 1u))   /* half a step late (1/32) */
            g_disc(cx + 8.0f, cy + 8.0f, 2.5f, C_INK);
    }
    {
        const step_t *p = step_at(ui.cur);
        char n[12];
        stxt(t, TR("PASO ", "STEP "), 24);
        itos(ui.cur + 1, n);
        scat(t, n, 24);
        tx(CARD_X + PAD, CARD_Y + 128, &FONT_XS, t, C_INK);
        if (p->note) {
            note_text(p->note, n);
            txr(CARD_X + CARD_W - PAD, CARD_Y + 128, &FONT_XS, n, C_INK);
        }
    }
    card_knobs(bg);
}

static void draw_paso(void)
{
    uint16_t bg;
    char t[24], n[12];
    const step_t *p = step_at(ui.cur);
    int i;
    card_begin(&bg);
    stxt(t, TR("Paso ", "Step "), 24);
    itos(ui.cur + 1, n);
    scat(t, n, 24);
    g_pill(CARD_X + PAD, CARD_Y + PAD, t, C_INK, NOFILL, &FONT_S);
    g_toggle(GX1, ROW_HEAD, SCR[S_PASO].pages, 3, ui.page[S_PASO], C_INK, bg, GW - g_pill_w(t, &FONT_S) - 8);
    for (i = 0; i < NSTEP; i++) {
        const step_t *q = step_at(i);
        float cx = (float)(CARD_X + PAD + 6 + i * 13), cy = (float)(CARD_Y + 48);
        if (i == ui.cur)
            g_ring(cx, cy, 5.5f, C_INK, 1.6f);
        else if (q->note)
            g_disc(cx, cy, 3.5f, C_INK);
        else
            g_ring(cx, cy, 3.5f, mix565(bg, C_INK, 110), 1.0f);
    }
    if (p->note)
        note_text(p->note, n);
    else
        stxt(n, "--", 12);
    tx(CARD_X + PAD, CARD_Y + 66, &FONT_L, n, C_INK);
    {
        int32_t y = CARD_Y + 102;
        tx(CARD_X + PAD, y, &FONT_XS, CONDN[SF_COND(p->flags)], C_INK);
        if (p->chance < 100) {
            char c[12];
            itos(p->chance, c);
            scat(c, "%", 12);
            tx(CARD_X + PAD + 70, y, &FONT_XS, c, C_INK);
        }
        if (SF_RATCH(p->flags))
            tx(CARD_X + PAD + 110, y, &FONT_XS, RATCHN[SF_RATCH(p->flags)], C_INK);
    }
    {                                    /* the flags as pills: filled when on (the one fill) */
        int32_t y = CARD_Y + 64, x = CARD_X + CARD_W - PAD;
        static const char *const F[3] = {"ACCENT", "SLIDE", "TIE"};
        static const uint8_t B[3] = {SF_ACCENT, SF_SLIDE, SF_TIE};
        for (i = 0; i < 3; i++) {
            int32_t w = g_pill_w(F[i], &FONT_XS);
            g_pill(x - w, y + i * 22, F[i], C_INK, (p->flags & B[i]) ? C_INK : NOFILL, &FONT_XS);
        }
    }
    card_knobs(bg);
}

static void draw_placeholder(const char *what)
{
    uint16_t bg;
    card_begin(&bg);
    card_head(SCR[ui.scr].title, bg);
    tx(CARD_X + PAD, CARD_Y + 70, &FONT_M, TR("En construcción", "Coming soon"), C_INK);
    tx(CARD_X + PAD, CARD_Y + 102, &FONT_S, what, C_INK);
    tx(CARD_X + PAD, CARD_Y + CARD_H - 30, &FONT_XS, TR("HOME VUELVE A TEMA", "HOME GOES BACK"), C_INK);
}

static void draw_escala(void)
{
    uint16_t bg;
    static const uint8_t WHITE[7] = {0, 2, 4, 5, 7, 9, 11}, BLACK[5] = {1, 3, 6, 8, 10}, BX[5] = {0, 1, 3, 4, 5};
    int i;
    char t[32];
    card_begin(&bg);
    card_head(TR("Escala", "Scale"), bg);
    stxt(t, NOTE_NAME[song.root], 32);
    scat(t, " ", 32);
    scat(t, SCALE_NAME[song.scale], 32);
    tx(CARD_X + PAD, CARD_Y + 42, &FONT_M, t, C_INK);
    for (i = 0; i < 7; i++) {            /* an octave: the scale's notes filled, the root ringed */
        int pc = WHITE[i], in = (SCALE_MASK[song.scale] >> ((pc - song.root + 12) % 12)) & 1;
        float x = (float)(CARD_X + PAD + i * 29);
        g_rrect(x, CARD_Y + 76, 26, 62, 6.0f, in ? C_INK : mix565(bg, C_INK, 60), in ? 0.0f : 1.5f);
        if (pc == song.root)
            g_disc(x + 13.0f, CARD_Y + 126, 4.0f, bg);
    }
    for (i = 0; i < 5; i++) {
        int pc = BLACK[i], in = (SCALE_MASK[song.scale] >> ((pc - song.root + 12) % 12)) & 1;
        float x = (float)(CARD_X + PAD + BX[i] * 29 + 18);
        g_rrect(x, CARD_Y + 76, 18, 36, 5.0f, bg, 0.0f);
        g_rrect(x + 1, CARD_Y + 76, 16, 34, 5.0f, in ? C_INK : mix565(bg, C_INK, 60), in ? 0.0f : 1.5f);
        if (pc == song.root)
            g_disc(x + 9.0f, CARD_Y + 102, 3.0f, bg);
    }
    card_knobs(bg);
}

static void draw_arp(void)
{
    uint16_t bg;
    int i;
    card_begin(&bg);
    card_head(TR("Arpegio", "Arpeggio"), bg);
    txr(CARD_X + CARD_W - PAD, CARD_Y + PAD + 4, &FONT_B, song.arp_on ? "ON" : "OFF", C_INK);
    tx(CARD_X + PAD, CARD_Y + 44, &FONT_L, ARPMODE[song.arp_mode], C_INK);
    for (i = 0; i < 8; i++) {            /* the pattern's shape */
        static const int8_t UP[8] = {0, 1, 2, 3, 0, 1, 2, 3}, DN[8] = {3, 2, 1, 0, 3, 2, 1, 0}, UD[8] = {0, 1, 2, 3, 2, 1, 0, 1}, RN[8] = {2, 0, 3, 1, 1, 3, 0, 2};
        const int8_t *P = song.arp_mode == 0 ? UP : song.arp_mode == 1 ? DN : song.arp_mode == 2 ? UD : RN;
        float x = (float)(CARD_X + PAD + 6 + i * 26), y = (float)(CARD_Y + 134 - P[i] * 13);
        g_rrect(x - 8, y - 4, 18.0f * (float)song.arp_gate / 100.0f + 2.0f, 8, 4.0f, C_INK, 0.0f);
    }
    card_knobs(bg);
}

static void draw_grabar(void)
{
    uint16_t bg, faint, mid;
    int i, lo = 127, hi = 0, len = song.len[song.sec];
    const char *recs = TR("\xE2\x97\x8F GRABANDO", "\xE2\x97\x8F REC");
    uint16_t late = song.late[song.sec][sq.trk];
    card_begin(&bg);
    faint = mix565(bg, C_INK, 40);
    mid = mix565(bg, C_INK, 110);
    g_pill(GX0, ROW_HEAD, TR("Grabar", "Record"), C_INK, NOFILL, &FONT_S);
    if (sq.rec)
        g_pill(GX1 - g_pill_w(recs, &FONT_XS), ROW_HEAD + 2, recs, C_INK, C_INK, &FONT_XS);
    else
        txr(GX1, ROW_HEAD + 5, &FONT_XS, TR("REC GRABA", "REC RECORDS"), C_INK);
    for (i = 0; i < NSTEP; i++) {        /* the piano roll: the track's notes over its range */
        const step_t *p = step_at(i);
        if (p->note) {
            if (p->note < lo)
                lo = p->note;
            if (p->note > hi)
                hi = p->note;
        }
    }
    if (lo > hi) {
        lo = 48;
        hi = 60;
    }
    if (hi - lo < 12) {
        lo -= (12 - (hi - lo)) / 2;
        hi = lo + 12;
    }
    {
        /* the grid: a line at every unit of the recording grid, the beats darker, the bar's start darkest */
        int32_t gx = GX0, gy = ROW_BODY - 2, gw = GW, gh = 100, u64 = GRID_64[song.qgrid & 3u], p64;
        float sw = (float)gw / (float)NSTEP;
        for (i = 0; i <= 4; i++)
            g_rect(gx, gy + i * gh / 4, gw, 1, faint);
        for (p64 = 0; p64 < NSTEP * 4; p64 += u64) {
            int32_t x = gx + (int32_t)((float)p64 * sw / 4.0f);
            g_rect(x, gy, 1, gh, p64 == 0 ? C_INK : p64 % 16 == 0 ? mid : faint);
        }
        g_rect(gx + gw - 1, gy, 1, gh, faint);
        if (len < NSTEP)                 /* past the section's length: shaded */
            g_rrect((float)gx + (float)len * sw, (float)gy, (float)(NSTEP - len) * sw, (float)gh, 0.0f, faint, 0.0f);
        for (i = 0; i < NSTEP; i++) {
            const step_t *p = step_at(i);
            int lt = (late >> i) & 1u;
            if (p->note) {
                float y = (float)gy + (float)gh - (float)(p->note - lo + 1) * (float)gh / (float)(hi - lo + 2) - 3.0f;
                float x = (float)gx + ((float)i + (lt ? 0.5f : 0.0f)) * sw + 1.0f;
                float w = (p->flags & SF_TIE) ? sw - 1.0f : (lt ? sw * 0.45f : sw * 0.8f);
                g_rrect(x, y, w, 6, 3.0f, C_INK, 0.0f);
            }
        }
        if (sq.playing) {
            int32_t x = gx + (int32_t)(((float)sq.step + (float)sq.sub / 4.0f) * sw);
            g_rect(x, gy - 4, 2, gh + 8, C_INK);
        } else {
            g_rrect((float)gx + (float)ui.cur * sw, (float)gy - 4, sw, (float)gh + 8, 3.0f, C_INK, 1.2f);
        }
    }
    card_knobs(bg);
}

static void plot_frame(int32_t *x, int32_t *y, int32_t *w, int32_t *h)
{
    *x = CARD_X + PAD;
    *y = CARD_Y + 46;
    *w = CARD_W - 2 * PAD;
    *h = 96;
}
static void draw_env(void)
{
    uint16_t bg;
    const sound_t *s = &eng_snd[sq.trk];
    int pg = ui.page[S_ENV];
    float a = (float)(pg ? s->a2 : s->a), d = (float)(pg ? s->d2 : s->d), su = (float)(pg ? s->s2 : s->s), r = (float)(pg ? s->r2 : s->r);
    int32_t x, y, w, h;
    float ax, dx, sx, rx, top, sy, bot;
    card_begin(&bg);
    card_head(TR("Envolventes", "Envelopes"), bg);
    plot_frame(&x, &y, &w, &h);
    top = (float)y + 6.0f;
    bot = (float)(y + h) - 4.0f;
    sy = bot - (bot - top) * su / 127.0f;
    ax = (float)x + 4.0f + a / 127.0f * (float)w * 0.25f;
    dx = ax + d / 127.0f * (float)w * 0.25f;
    sx = (float)(x + w) - 4.0f - (float)w * 0.25f;
    rx = sx + r / 127.0f * (float)w * 0.24f;
    g_rect(x, (int32_t)bot, w, 1, mix565(bg, C_INK, 60));
    g_line((float)x + 4.0f, bot, ax, top, 2.2f, C_INK);
    g_line(ax, top, dx, sy, 2.2f, C_INK);
    g_line(dx, sy, sx, sy, 2.2f, C_INK);
    g_line(sx, sy, rx, bot, 2.2f, C_INK);
    g_disc(ax, top, 3.5f, C_INK);
    g_disc(sx, sy, 3.5f, C_INK);
    card_knobs(bg);
}
static void draw_filtro(void)
{
    uint16_t bg;
    const sound_t *s = &eng_snd[sq.trk];
    int32_t x, y, w, h, i;
    float px = 0, py = 0;
    card_begin(&bg);
    ui.page[S_FILTRO] = s->ftype;
    card_head(TR("Filtro", "Filter"), bg);
    plot_frame(&x, &y, &w, &h);
    g_rect(x, y + h - 4, w, 1, mix565(bg, C_INK, 60));
    for (i = 0; i <= 48; i++) {          /* the response, roughly: a corner at the cutoff and a peak for RES */
        float f = (float)i / 48.0f, c = (float)s->cutoff / 127.0f, q = (float)s->res / 127.0f, dist = (f - c) * 8.0f, mag;
        if (s->ftype == 0)
            mag = dist < 0.0f ? 0.8f : 0.8f - dist * 0.35f;
        else if (s->ftype == 1)
            mag = dist > 0.0f ? 0.8f : 0.8f + dist * 0.35f;
        else
            mag = 0.8f - fm_fabsf(dist) * 0.3f;
        mag += q * 0.5f / (1.0f + dist * dist * 6.0f);
        mag = fm_clampf(mag, 0.0f, 1.25f);
        {
            float xx = (float)x + f * (float)w, yy = (float)(y + h - 4) - mag * (float)(h - 12) * 0.75f;
            if (i)
                g_line(px, py, xx, yy, 2.2f, C_INK);
            px = xx;
            py = yy;
        }
    }
    card_knobs(bg);
}
static void draw_lfo(void)
{
    uint16_t bg;
    const sound_t *s = &eng_snd[sq.trk];
    int32_t x, y, w, h, i;
    float px = 0, py = 0, amp = 0.15f + 0.85f * (float)s->ldepth / 127.0f, cyc = 1.0f + (float)s->lrate / 127.0f * 4.0f;
    uint32_t seed = 7;
    card_begin(&bg);
    card_head("LFO", bg);
    plot_frame(&x, &y, &w, &h);
    g_rect(x, y + h / 2, w, 1, mix565(bg, C_INK, 60));
    for (i = 0; i <= 64; i++) {
        float ph = (float)i / 64.0f * cyc, f = ph - fm_floorf(ph), v;
        switch (s->lshape) {
        case 0: v = fm_sin_turns(f); break;
        case 1: v = 4.0f * fm_fabsf(f - 0.5f) - 1.0f; break;
        case 2: v = f < 0.5f ? 1.0f : -1.0f; break;
        default: seed = (uint32_t)(ph) * 2654435761u; v = (float)((seed >> 8) & 255u) / 128.0f - 1.0f; break;
        }
        {
            float xx = (float)x + (float)i / 64.0f * (float)w, yy = (float)(y + h / 2) - v * amp * (float)h * 0.42f;
            if (i)
                g_line(px, py, xx, yy, 2.2f, C_INK);
            px = xx;
            py = yy;
        }
    }
    card_knobs(bg);
}
static void draw_knobpage(const char *big, const char *sub)
{
    uint16_t bg;
    card_begin(&bg);
    card_head(SCR[ui.scr].title, bg);
    if (big) {
        txf(GX0, ROW_BODY, &FONT_L, big, C_INK, GW);
        if (sub)
            txf(GX0 + 2, ROW_BODY + 38, &FONT_S, sub, C_INK, GW);
    } else {
        g_hero(ROW_BODY + 4, C_INK);
    }
    card_knobs(bg);
}
static void draw_circ(void)
{
    const sound_t *s = &eng_snd[sq.trk];
    char sub[40];
    if (s->circ >= CI_FE) {
        if (ui.page[S_CIRC] > 2)
            ui.page[S_CIRC] = 0;
        stxt(sub, fe_preset_name(s->circ - CI_FE, s->fpre), 40);
        scat(sub, " \xC2\xB7 Felucca", 40);
        draw_knobpage(fe_eng_name(s->circ - CI_FE), sub);
        return;
    }
    if (ui.page[S_CIRC] > 1)
        ui.page[S_CIRC] = 0;
    stxt(sub, CIRC_DESC[s->circ], 40);
    if (song.pedal[sq.trk]) {
        scat(sub, TR(" · en ", " · in "), 40);
        scat(sub, PEDALS[song.pedal[sq.trk] - 1].name, 40);
    }
    draw_knobpage(CIRC_NAME[s->circ], sub);
}
static void draw_guardar(void)
{
    uint16_t bg;
    char t[32], n[12];
    int s, tr, i, notes = 0;
    card_begin(&bg);
    card_head(TR("Guardar", "Save"), bg);
    for (s = 0; s < NSEC; s++)
        for (tr = 0; tr < NTRK; tr++)
            for (i = 0; i < NSTEP; i++)
                notes += song.pat[s][tr][i].note != 0;
    tx(CARD_X + PAD, CARD_Y + 48, &FONT_L, TR("Tema", "Song"), C_INK);
    itos(notes, n);
    stxt(t, n, 32);
    scat(t, TR(" notas · ", " notes · "), 32);
    itos(song.bpm, n);
    scat(t, n, 32);
    scat(t, " BPM", 32);
    tx(CARD_X + PAD + 2, CARD_Y + 86, &FONT_S, t, C_INK);
    if (ui.save_state == 1)
        g_pill(CARD_X + PAD, CARD_Y + 120, TR("VERIFICADO", "VERIFIED"), C_INK, C_INK, &FONT_S);
    else if (ui.save_state == 2)
        g_pill(CARD_X + PAD, CARD_Y + 120, TR("NO SE GUARDÓ", "NOT SAVED"), C_INK, NOFILL, &FONT_S);
    else
        tx(CARD_X + PAD + 2, CARD_Y + 124, &FONT_S, song_dirty ? TR("Hay cambios sin guardar", "Unsaved changes") : TR("Sin cambios", "No changes"), C_INK);
    tx(CARD_X + PAD, CARD_Y + CARD_H - 30, &FONT_XS, TR("OCT+ GUARDA  ·  OCT- VUELVE", "OCT+ SAVES  ·  OCT- BACK"), C_INK);
}

/* ---- the dark screens ---- */
static void it_circ(int i, char *l, char *v) { stxt(l, CIRC_DESC[i], 40); stxt(v, CIRC_NAME[i], 24); }
static void it_pedal(int i, char *l, char *v) { stxt(l, PEDALS[i].name, 40); stxt(v, PEDALS[i].what, 24); }
static void it_fe(int i, char *l, char *v) { stxt(l, fe_preset_name(fe_list_e[i], fe_list_p[i]), 40); stxt(v, fe_eng_name(fe_list_e[i]), 24); }
static void draw_instr(void)
{
    char b[24];
    int ped = ui.page[S_INSTR];
    const char *const *pg = SCR[S_INSTR].pages;
    uint16_t bg = famc(FAM_SONIDO);
    g_rrect(CARD_X, CARD_Y, CARD_W, 60, 14.0f, bg, 0.0f);
    g_pill(GX0, 30, TR("Instrumento", "Instrument"), C_INK, NOFILL, &FONT_S);
    stxt(b, TR("PISTA ", "TRACK "), 24);
    {
        char n[3] = {(char)('1' + sq.trk), 0, 0};
        scat(b, n, 24);
    }
    txr(GX1, 35, &FONT_XS, b, C_INK);
    g_segments(GX0, 56, GW, pg, 3, ped, C_INK, bg);
    lists[S_INSTR].n = ped == 2 ? fe_list_n : ped ? NPEDAL : NCIRC_OWN;
    list_draw(&lists[S_INSTR], ROW_LIST + 4, ped == 2 ? it_fe : ped ? it_pedal : it_circ, bg);
    g_hints(TR("SELECT · K1 ELIGEN", "SELECT · K1 PICK"), TR("OCT -/+ LISTA", "OCT -/+ LIST"));
}
static void draw_pedal(void)
{
    knob_t k[4];
    kcol_t c[4];
    char r2[24], n[4];
    int t = sq.trk, n_k;
    uint16_t bg = famc(FAM_SONIDO);
    stxt(r2, TR("VARIANTE ", "VARIANT "), 24);
    itos(song.variant[t] + 1, n);
    scat(r2, n, 24);
    {
        static const char *const PG[2] = {TR("LISTA", "LIST"), TR("PERILLAS", "KNOBS")};
        char tr[12] = "P";
        char p[2] = {(char)('1' + t), 0};
        scat(tr, p, 12);
        g_rrect(CARD_X, CARD_Y, CARD_W, 56, 14.0f, bg, 0.0f);
        g_pill(GX0, 32, TR("Pedales", "Pedals"), C_INK, NOFILL, &FONT_S);
        g_toggle(GX1, 32, PG, 2, ui.page[S_PEDAL], C_INK, bg, GW - g_pill_w(TR("Pedales", "Pedals"), &FONT_S) - 8);
        tx(GX0 + 2, 60, &FONT_XS, tr, C_INK);
        txr(GX1, 60, &FONT_XS, song.pedal[t] ? r2 : TR("ELEGÍ UN PEDAL", "PICK A PEDAL"), C_INK);
    }
    if (ui.page[S_PEDAL] == 0 || !song.pedal[t]) {
        list_t *l = &lists[S_PEDAL];
        l->n = NPEDAL;
        l->rows = 0;
        list_draw(l, ROW_LIST, it_pedal, bg);
        g_hints(TR("SELECT · K1 ELIGEN  K2 VARIANTE", "SELECT · K1 PICK  K2 VARIANT"), TR("OCT+ PERILLAS", "OCT+ KNOBS"));
        return;
    }
    {
        const pedal_t *P = &PEDALS[song.pedal[t] - 1];
        txf(GX0, ROW_LIST + 4, &FONT_L, P->name, C_WHITE, GW);
        txf(GX0 + 2, ROW_LIST + 42, &FONT_S, P->what, bg, GW);
    }
    n_k = screen_knobs(k);
    kcols(k, n_k, c);
    knobs_draw(ROW_KNOBS, c, C_WHITE, GREY(70));
}
static void it_track(int i, char *l, char *v)
{
    char n[3] = {'P', (char)('1' + i), 0};
    stxt(l, n, 40);
    scat(l, "  ", 40);
    scat(l, snd_name(i), 40);
    stxt(v, eng_snd[i].mute ? "MUTE" : "", 24);
}
static void draw_mezcla(void)
{
    knob_t k[4];
    kcol_t c[4];
    int i, n;
    uint16_t bg = famc(FAM_MEZCLA);
    head_card(TR("Mezcla", "Mix"), TR("NEGRAS: MUTE", "BLACK KEYS: MUTE"), "", "");
    for (i = 0; i < NTRK; i++) {         /* five strips: level, and the meter */
        float x = (float)(CARD_X + PAD + 6 + i * 44), base = 164.0f, hh = 60.0f;
        float lv = (float)eng_snd[i].level / 127.0f, m = fm_minf(1.0f, eng_peak[i] * 3.0f);
        char p[3] = {'P', (char)('1' + i), 0};
        uint16_t col = i == sq.trk ? bg : GREY(eng_snd[i].mute ? 60 : 130);
        g_rrect(x, base - hh, 10, hh, 5.0f, GREY(40), 0.0f);
        if (m > 0.02f)
            g_rrect(x, base - hh * m, 10, hh * m, 5.0f, col, 0.0f);
        g_line(x + 18.0f, base, x + 18.0f, base - hh, 1.0f, GREY(60));
        g_disc(x + 18.0f, base - hh * lv, 4.5f, col);
        txc((int32_t)x + 10, 172, &FONT_XS, p, i == sq.trk ? C_WHITE : GREY(130));
        if (eng_snd[i].mute)
            txc((int32_t)x + 10, 92, &FONT_T, "MUTE", GREY(130));
    }
    n = screen_knobs(k);
    kcols(k, n, c);
    knobs_draw(190, c, C_WHITE, GREY(70));
}
static const uint8_t PERF_MAP[16] = {PF_REP8, PF_REP16, PF_REP32, PF_REVERSE, PF_SWEEP, PF_TAPESTOP, PF_FREEZE,
                                     PF_OCTUP, PF_OCTDN, PF_FLANGER, PF_PHASER, PF_NONE, PF_REVTHROW, PF_ECHOTHROW,
                                     PF_NONE, PF_FILL};
static const char *const PERF_KEY[16] = {"F3", "G3", "A3", "B3", "C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5", "D5", "E5", "F5", "G5"};
static const char *const PERF_NAME[NPF] = {"", "Repeat 1/8", "Repeat 1/16", "Repeat 1/32", "Reverse", "LPF sweep",
                                           "Tape stop", "Freeze", "Oct up", "Oct down", "Flanger", "Phaser",
                                           "Rev throw", "Echo throw", "Fill"};
static int perf_row_key[16], perf_rows;
static void it_perf(int i, char *l, char *v)
{
    int k = perf_row_key[i];
    stxt(l, PERF_NAME[PERF_MAP[k]], 40);
    stxt(v, PERF_KEY[k], 24);
}
static void draw_perf(void)
{
    int k;
    uint16_t bg = famc(FAM_MEZCLA);
    perf_rows = 0;
    for (k = 0; k < 16; k++)
        if (PERF_MAP[k] != PF_NONE)
            perf_row_key[perf_rows++] = k;
    head_card("Performance", TR("MANTENÉ = ACTIVO", "HOLD = ON"), eng_perf ? PERF_NAME[eng_perf] : TR("Teclas blancas", "White keys"), "");
    lists[S_PERF].n = perf_rows;
    list_draw(&lists[S_PERF], 88, it_perf, bg);
    g_hints(TR("NEGRAS: MUTE P1-P5", "BLACK: MUTE P1-P5"), TR("FILL EN G5", "FILL ON G5"));
}
static void it_escen(int i, char *l, char *v)
{
    char n[8];
    switch (i) {
    case 0: stxt(l, TR("Volumen máx", "Max volume"), 40); itos(song.maxvol * 100 / 127, v); break;
    case 1: stxt(l, "Velocity", 40); stxt(v, VELMODE[song.velmode], 24); break;
    case 2: stxt(l, TR("Transponer", "Transpose"), 40); itos(song.transp, n); if (song.transp > 0) { stxt(v, "+", 24); scat(v, n, 24); } else stxt(v, n, 24); break;
    case 3: stxt(l, TR("Metrónomo", "Click"), 40); stxt(v, song.metro ? "ON" : "OFF", 24); break;
    default: stxt(l, TR("Pánico", "Panic"), 40); stxt(v, TR("HOME + última", "HOME + last"), 24); break;
    }
}
static void draw_escen(void)
{
    head_card(TR("Escenario", "Stage"), TR("EN VIVO", "LIVE"), "", "");
    lists[S_ESCEN].n = 5;
    list_draw(&lists[S_ESCEN], 88, it_escen, famc(FAM_MEZCLA));
    g_hints(TR("SELECT · K1 ELIGEN", "SELECT · K1 PICK"), TR("K2 CAMBIA", "K2 CHANGES"));
}
static void it_arr(int i, char *l, char *v)
{
    char n[8];
    if (i >= song.arr_len) {
        stxt(l, TR("+ agregar", "+ add"), 40);
        return;
    }
    itos(i + 1, n);
    stxt(l, n, 40);
    scat(l, TR("   Sección ", "   Section "), 40);
    n[0] = (char)('A' + song.arr[i]);
    n[1] = 0;
    scat(l, n, 40);
    stxt(v, "\xC3\x97", 24);
    itos(song.rep[i], n);
    scat(v, n, 24);
}
static void draw_arreglo(void)
{
    char b[24], n[8];
    itos(song.arr_len, n);
    stxt(b, n, 24);
    scat(b, TR(" BLOQUES", " BLOCKS"), 24);
    head_card(TR("Arreglo", "Arrangement"), b, song.song_mode ? TR("Modo canción", "Song mode") : TR("Modo loop", "Loop mode"), "");
    lists[S_ARREGLO].n = song.arr_len < 16 ? song.arr_len + 1 : 16;
    list_draw(&lists[S_ARREGLO], 88, it_arr, famc(FAM_ARREGLO));
    g_hints(TR("K2 SECCIÓN  K3 VECES  K4 MODO", "K2 SECTION  K3 TIMES  K4 MODE"), TR("OCT- BORRA", "OCT- DELETES"));
}
static void it_midi(int i, char *l, char *v)
{
    char n[8];
    if (i == 0) { stxt(l, TR("Notas por USB", "Notes over USB"), 40); stxt(v, song.midi_out ? TR("Sí", "Yes") : "No", 24); }
    else { stxt(l, TR("Canal", "Channel"), 40); itos(song.midi_ch + 1, n); stxt(v, n, 24); }
}
static void draw_midi(void)
{
    head_card("MIDI", "GLBL 2 / 4", "", "");
    lists[S_MIDI].n = 2;
    list_draw(&lists[S_MIDI], 88, it_midi, famc(FAM_SISTEMA));
    g_hints(TR("SELECT · K1 ELIGEN", "SELECT · K1 PICK"), TR("K2 CAMBIA", "K2 CHANGES"));
}
static void it_ajustes(int i, char *l, char *v)
{
    switch (i) {
    case 0: stxt(l, TR("Metrónomo", "Click"), 40); stxt(v, song.metro ? "ON" : "OFF", 24); break;
    case 1: stxt(l, "Velocity", 40); stxt(v, VELMODE[song.velmode], 24); break;
    case 2: stxt(l, TR("Colores", "Colours"), 40); stxt(v, "HOME + POLY", 24); break;
    default: stxt(l, TR("Borrar tema", "Clear song"), 40); stxt(v, ui.confirm_reset ? TR("OCT+ OTRA VEZ", "OCT+ AGAIN") : "OCT+", 24); break;
    }
}
static void draw_ajustes(void)
{
    head_card(TR("Ajustes", "Settings"), "GLBL 3 / 4", "", "");
    lists[S_AJUSTES].n = 4;
    list_draw(&lists[S_AJUSTES], 88, it_ajustes, famc(FAM_SISTEMA));
    g_hints(TR("SELECT · K1 ELIGEN", "SELECT · K1 PICK"), TR("K2 CAMBIA", "K2 CHANGES"));
}
static void it_color(int i, char *l, char *v) { stxt(l, FAM_NAME[i], 40); stxt(v, PALETTE_NAME[song.color[i] % NPAL], 24); }
static void draw_colores(void)
{
    int i, moving;
    list_t *l = &lists[S_COLORES];
    float top;
    head_card(TR("Colores", "Colours"), "HOME + POLY", "", "");
    l->n = NFAM;
    list_draw(l, 88, it_color, famc(l->sel));
    top = list_pos(l, &moving);
    for (i = 0; i < NFAM; i++) {         /* a swatch beside each family */
        float y = 88.0f + ((float)i - top) * LIST_PITCH + 12.0f;
        if (y < 92.0f || y > 88.0f + LIST_ROWS * LIST_PITCH - 6.0f)
            continue;
        g_disc(240 - PAD - 4 - (float)tw(i == l->sel ? &FONT_B : &FONT_S, PALETTE_NAME[song.color[i] % NPAL]) - 12, y, 5.0f, PALETTE[song.color[i] % NPAL]);
    }
    g_hints(TR("SELECT · K1 ELIGEN", "SELECT · K1 PICK"), TR("K2 CAMBIA COLOR", "K2 CHANGES COLOUR"));
}
/* the shortcuts, while HOME is held: the black keys in their groups, one family each */
static const uint8_t SHORT_SCR[11] = {S_ARREGLO, S_CAPAS, S_AUTO, S_INSTR, S_PEDAL, S_PERF, S_ESCEN, S_MEZCLA, S_AJUSTES, S_COLORES, 255};
static const char *const SHORT_KEY[11] = {"OP1", "OP2", "OP3", "OP4", "OP5", "OP6", "7", "8", "MONO", "POLY", TR("ÚLTIMA", "LAST")};
static void draw_atajos(void)
{
    static const uint8_t GROUP[11] = {0, 0, 0, 1, 1, 2, 2, 2, 3, 3, 4};
    int i;
    float x = 15.0f;
    for (i = 0; i < 11; i++) {           /* the keys, grouped 3 · 2 · 3 · 2 · 1 */
        uint16_t c = SHORT_SCR[i] == 255 ? C_WHITE : famc(SCR[SHORT_SCR[i]].fam);
        if (i && GROUP[i] != GROUP[i - 1])
            x += 9.0f;
        if (SHORT_SCR[i] == 255)
            g_rrect(x, 30, 13, 15, 4.0f, c, 1.5f);
        else
            g_rrect(x, 30, 13, 15, 4.0f, c, 0.0f);
        x += 16.0f;
    }
    for (i = 0; i < 11; i++) {
        int32_t y = 54 + i * 15 + GROUP[i] * 3;
        uint16_t c = SHORT_SCR[i] == 255 ? C_WHITE : famc(SCR[SHORT_SCR[i]].fam);
        if (SHORT_SCR[i] == 255)
            g_ring(PAD + 8, (float)y + 6.0f, 4.0f, c, 1.2f);
        else
            g_disc(PAD + 8, (float)y + 6.0f, 4.0f, c);
        tx(PAD + 20, y, &FONT_XS, SHORT_KEY[i], GREY(140));
        tx(PAD + 66, y - 1, &FONT_S, SHORT_SCR[i] == 255 ? TR("Pánico", "Panic") : SCR[SHORT_SCR[i]].title, C_WHITE);
    }
}

static void screen_draw(void)
{
    status_draw();
    switch (ui.scr) {
    case S_TEMA: draw_tema(); break;
    case S_SECCION: draw_seccion(); break;
    case S_PASO: draw_paso(); break;
    case S_ARREGLO: draw_arreglo(); break;
    case S_ESCALA: draw_escala(); break;
    case S_ARP: draw_arp(); break;
    case S_GRABAR: draw_grabar(); break;
    case S_CAPAS: draw_placeholder(TR("Capas sobre el loop", "Layers over the loop")); break;
    case S_AUTO: draw_placeholder(TR("Grabar perillas", "Recording knobs")); break;
    case S_INSTR: draw_instr(); break;
    case S_CIRC: draw_circ(); break;
    case S_PEDAL: draw_pedal(); break;
    case S_FILTRO: draw_filtro(); break;
    case S_VOZ: draw_knobpage(0, 0); break;
    case S_ENV: draw_env(); break;
    case S_LFO: draw_lfo(); break;
    case S_MEZCLA: draw_mezcla(); break;
    case S_EFECTOS: draw_knobpage(0, 0); break;
    case S_PERF: draw_perf(); break;
    case S_ESCEN: draw_escen(); break;
    case S_GUARDAR: draw_guardar(); break;
    case S_MIDI: draw_midi(); break;
    case S_AJUSTES: draw_ajustes(); break;
    case S_SAMPLES: draw_placeholder(TR("Samples por USB", "Samples over USB")); break;
    case S_COLORES: draw_colores(); break;
    case S_ATAJOS: draw_atajos(); break;
    default: break;
    }
}

/* draw rows y0..y1 again, in bands of at most 120 rows */
static uint32_t px_drawn;               /* pixels sent to the screen (the tests: 2 bytes each at 12 MHz on the FM-1) */
static void ui_redraw(int32_t y0, int32_t y1)
{
    int32_t y;
    if (y0 < 0)
        y0 = 0;
    if (y1 > 240)
        y1 = 240;
    for (y = y0; y < y1; y += 120) {
        int32_t h = y1 - y < 120 ? y1 - y : 120;
        band_begin(y, h);
        screen_draw();
        cv_blit(0, (uint32_t)y);
        px_drawn += 240u * (uint32_t)h;
    }
}

/* =============================================================== the input === */
static void paso_load(void)
{
    const step_t *p = step_at(ui.cur);
    paso_ratch = (uint8_t)SF_RATCH(p->flags);
    paso_cond = (uint8_t)SF_COND(p->flags);
    paso_acc = (uint8_t)(p->flags & SF_ACCENT ? 1 : 0);
    paso_slide = (uint8_t)(p->flags & SF_SLIDE ? 1 : 0);
    paso_tie = (uint8_t)(p->flags & SF_TIE ? 1 : 0);
    paso_late = (uint8_t)((song.late[song.sec][sq.trk] >> ui.cur) & 1u);
}
static void paso_store(void)
{
    step_t *p = step_at(ui.cur);
    p->flags = (uint8_t)((paso_acc ? SF_ACCENT : 0) | (paso_slide ? SF_SLIDE : 0) | (paso_tie ? SF_TIE : 0) |
                         (paso_ratch & 3u) << 3 | (paso_cond & 7u) << 5);
    if (paso_late)
        song.late[song.sec][sq.trk] |= (uint16_t)(1u << ui.cur);
    else
        song.late[song.sec][sq.trk] &= (uint16_t)~(1u << ui.cur);
}

static void list_sync(int s)             /* a list opens on what the track has */
{
    list_t *l = &lists[s];
    int t = sq.trk;
    switch (s) {
    case S_INSTR:
        if (eng_snd[t].circ >= CI_FE) {
            ui.page[S_INSTR] = 2;
            l->n = fe_list_n;
            l->sel = fe_list_index(eng_snd[t].circ - CI_FE, eng_snd[t].fpre);
            break;
        }
        ui.page[S_INSTR] = song.pedal[t] ? 1 : 0;
        l->n = song.pedal[t] ? NPEDAL : NCIRC_OWN;
        l->sel = song.pedal[t] ? song.pedal[t] - 1 : eng_snd[t].circ;
        break;
    case S_PEDAL:
        l->n = NPEDAL;
        l->rows = 0;
        l->sel = song.pedal[t] ? song.pedal[t] - 1 : 0;
        break;
    default:
        break;
    }
    l->shown = l->from = list_top(l);
    l->mark = l->mark_from = (float)l->sel;
}

static void ui_go(int s)
{
    if (s == ui.scr)
        return;
    if (ui.scr != S_ATAJOS)
        ui.prev = ui.scr;
    ui.scr = (uint8_t)s;
    ui.last_k = 0;
    ui.save_state = 0;
    ui.confirm_reset = 0;
    if (eng_perf) {
        eng_perf = PF_NONE;
        sq.fill = 0;
    }
    list_sync(s);
    if (s == S_PASO)
        paso_load();
    ui_dirty_all();
}

static void track_say(void)
{
    char t[24] = "P";
    char n[2] = {(char)('1' + sq.trk), 0};
    scat(t, n, 24);
    app_say(t, snd_name(sq.trk));
}

static void knob_turn(int i, int d)
{
    knob_t k[4];
    int n = screen_knobs(k), v, span;
    if (i >= n || !k[i].p)
        return;
    span = k[i].hi - k[i].lo;
    if (span > 40 && (d > 1 || d < -1))  /* a fast turn goes further */
        d *= 3;
    v = *k[i].p;
    if (k[i].fmt == FV_NOTE && v == 0 && d > 0) {   /* an empty step gets the track's last note first */
        step_t *p = step_at(ui.cur);
        v = ui.last_note[sq.trk] > 0 ? ui.last_note[sq.trk] : 60;
        p->vel = 100;
        p->chance = 100;
        d = 0;
    }
    v = clamp(v + d, k[i].lo, k[i].hi);
    *k[i].p = (uint8_t)v;
    ui.last_k = (uint8_t)i;
    song_dirty = 1;
    if (ui.scr == S_PASO)
        paso_store();
    if (ui.scr == S_PEDAL)
        pedal_macro(sq.trk, i);
    if (ui.scr == S_CIRC && ui.page[S_CIRC] == 0 && song.pedal[sq.trk] == 0)
        (void)0;
    if (ui.scr == S_SECCION && i == 1 && v) {   /* hear the note set */
        eng_note(sq.trk, v, 100);
        eng_note(sq.trk, v, 0);
    }
    if (ui.scr == S_PASO || ui.scr == S_SECCION || ui.scr == S_GRABAR || ui.scr == S_TEMA || ui.scr == S_FILTRO || ui.scr == S_ENV ||
        ui.scr == S_LFO || ui.scr == S_ESCALA || ui.scr == S_ARP || ui.scr == S_VOZ || ui.scr == S_EFECTOS)
        ui_dirty(ROW_BODY - 6, 222);     /* the body shows the values too */
    else
        ui_dirty(ROW_KNOBS, 222);        /* only the knob row */
}

static void list_turn(int d)
{
    list_t *l = &lists[ui.scr];
    int t = sq.trk;
    if (!l->n)
        return;
    list_set(l, l->sel + d);
    if (ui.scr == S_INSTR) {             /* the choice sounds at once */
        if (ui.page[S_INSTR] == 2) {
            fe_apply(t, fe_list_e[l->sel], fe_list_p[l->sel]);
        } else if (ui.page[S_INSTR]) {
            song.variant[t] = 0;
            pedal_apply(t, l->sel, 0);
        } else {
            song.pedal[t] = 0;
            sound_defaults(&eng_snd[t], l->sel);
        }
        song_dirty = 1;
    } else if (ui.scr == S_PEDAL) {
        song.variant[t] = 0;
        pedal_apply(t, l->sel, 0);
        song_dirty = 1;
    }
    ui_dirty(ui.scr == S_PEDAL ? 24 : ROW_LIST - 4, 224);   /* the list (Pedales: its variant up top too) */
}

static void list_value(int d)            /* K1 on the settings lists */
{
    int r = lists[ui.scr].sel;
    switch (ui.scr) {
    case S_ESCEN:
        if (r == 0) { song.maxvol = (uint8_t)clamp(song.maxvol + d * 4, 0, 127); eng_maxvol = song.maxvol; }
        else if (r == 1) song.velmode = (uint8_t)clamp(song.velmode + d, 0, 3);
        else if (r == 2) song.transp = (int8_t)clamp(song.transp + d, -12, 12);
        else if (r == 3) song.metro = (uint8_t)(d > 0);
        break;
    case S_AJUSTES:
        if (r == 0) song.metro = (uint8_t)(d > 0);
        else if (r == 1) song.velmode = (uint8_t)clamp(song.velmode + d, 0, 3);
        break;
    case S_MIDI:
        if (r == 0) song.midi_out = (uint8_t)(d > 0);
        else song.midi_ch = (uint8_t)clamp(song.midi_ch + d, 0, 15);
        break;
    case S_COLORES:
        song.color[r] = (uint8_t)((song.color[r] + NPAL + (d > 0 ? 1 : -1)) % NPAL);
        break;
    default:
        return;
    }
    song_dirty = 1;
    ui_dirty_all();
}

static void pedal_variant(int d)
{
    int t = sq.trk;
    if (!song.pedal[t])
        return;
    song.variant[t] = (uint8_t)((song.variant[t] + 8 + d) % 8);
    pedal_apply(t, song.pedal[t] - 1, 1);
    song_dirty = 1;
    ui_dirty(24, 240);
}

static void arr_knob(int i, int d)       /* K2 the section, K3 the times, K4 song or loop */
{
    list_t *l = &lists[S_ARREGLO];
    int r = l->sel;
    if (i == 3) {
        song.song_mode = (uint8_t)(d > 0);
    } else if (r >= song.arr_len) {      /* "+ add": a new block */
        if (song.arr_len < 16 && i == 1) {
            song.arr[song.arr_len] = song.arr_len ? song.arr[song.arr_len - 1] : 0;
            song.rep[song.arr_len] = 1;
            song.arr_len++;
        }
    } else if (i == 1) {
        song.arr[r] = (uint8_t)((song.arr[r] + NSEC + (d > 0 ? 1 : -1)) % NSEC);
    } else if (i == 2) {
        song.rep[r] = (uint8_t)clamp(song.rep[r] + d, 1, 8);
    }
    song_dirty = 1;
    ui_dirty(24, 240);
}

static int is_list_screen(int s)
{
    return s == S_INSTR || s == S_PEDAL || s == S_PERF || s == S_ESCEN || s == S_AJUSTES || s == S_MIDI ||
           s == S_COLORES || s == S_ARREGLO;
}

static void enc_input(void)
{
    int e;
    if ((e = plat_enc(EN_ALGO)) != 0) {  /* ALGORITHM: the track */
        sq.trk = (int8_t)clamp(sq.trk + (e > 0 ? 1 : -1), 0, NTRK - 1);
        list_sync(ui.scr);
        if (ui.scr == S_PASO)
            paso_load();
        track_say();
        ui_dirty_all();
    }
    if ((e = plat_enc(EN_PRESET)) != 0 && eng_snd[sq.trk].circ >= CI_FE) {   /* PRESETS: a Felucca circuit's variants */
        int t = sq.trk, fe = eng_snd[t].circ - CI_FE, n = fe_npresets(fe), p = (eng_snd[t].fpre + n + (e > 0 ? 1 : -1)) % n;
        fe_apply(t, fe, p);
        song_dirty = 1;
        list_sync(ui.scr);
        track_say();
        ui_dirty_all();
    } else if (e != 0) {                 /* PRESETS: the track's pedal, in turn */
        int t = sq.trk, p = song.pedal[t] ? song.pedal[t] - 1 : -1;
        p = (p + (e > 0 ? 1 : NPEDAL - 1) + (p < 0 && e < 0 ? 1 : 0)) % NPEDAL;
        song.variant[t] = 0;
        pedal_apply(t, p, 0);
        song_dirty = 1;
        list_sync(ui.scr);
        track_say();
        ui_dirty_all();
    }
    if ((e = plat_enc(EN_SELECT)) != 0) {
        if (is_list_screen(ui.scr))
            list_turn(e > 0 ? 1 : -1);
        else if (ui.scr == S_SECCION || ui.scr == S_PASO || ui.scr == S_GRABAR) {
            ui.cur = (uint8_t)((ui.cur + NSTEP + (e > 0 ? 1 : -1)) % NSTEP);
            if (ui.scr == S_PASO)
                paso_load();
            ui_dirty(24, 240);
        } else if (ui.scr == S_MEZCLA) {
            sq.trk = (int8_t)clamp(sq.trk + (e > 0 ? 1 : -1), 0, NTRK - 1);
            ui_dirty_all();
        }
    }
    for (int i = 0; i < 4; i++) {
        if ((e = plat_enc(EN_K1 + i)) == 0)
            continue;
        if (i == 0 && is_list_screen(ui.scr) && !(ui.scr == S_PEDAL && ui.page[S_PEDAL] && song.pedal[sq.trk]))
            list_turn(e > 0 ? 1 : -1);   /* K1, like SELECT, moves every list */
        else if (ui.scr == S_ARREGLO)
            arr_knob(i, e);
        else if (i == 1 && (ui.scr == S_ESCEN || ui.scr == S_AJUSTES || ui.scr == S_MIDI || ui.scr == S_COLORES))
            list_value(e > 0 ? 1 : -1);
        else if (i == 1 && ui.scr == S_PEDAL && !ui.page[S_PEDAL])
            pedal_variant(e > 0 ? 1 : -1);
        else
            knob_turn(i, e);
        if (ui.scr == S_TEMA || ui.scr == S_GRABAR)
            eng_spb = SR * 60.0f / (float)song.bpm;
    }
}

static void octave_step(int d)
{
    char t[4];
    ui.oct = (int8_t)clamp(ui.oct + d, -2, 2);
    t[0] = ui.oct < 0 ? '-' : '+';
    t[1] = (char)('0' + (ui.oct < 0 ? -ui.oct : ui.oct));
    t[2] = 0;
    app_say(TR("OCTAVA", "OCTAVE"), t);
}

static void oct_button(int d)            /* OCT- / OCT+: pages, lists, confirm; else the octave */
{
    int s = ui.scr;
    if (s == S_GUARDAR) {
        if (d > 0) {
            int r = song_save();
            ui.save_state = r == 0 ? 1 : 2;
            app_say(TR("GUARDAR", "SAVE"), r == 0 ? TR("VERIFICADO", "VERIFIED") : TR("FALLÓ", "FAILED"));
        } else {
            ui_go(ui.prev);
        }
        ui_dirty_all();
        return;
    }
    if (s == S_INSTR) {
        int pg = clamp(ui.page[S_INSTR] + d, 0, 2);
        ui.page[S_INSTR] = (uint8_t)pg;
        lists[S_INSTR].n = pg == 2 ? fe_list_n : pg ? NPEDAL : NCIRC_OWN;
        lists[S_INSTR].sel = 0;
        lists[S_INSTR].shown = lists[S_INSTR].from = 0.0f;
        lists[S_INSTR].mark = lists[S_INSTR].mark_from = 0.0f;
        ui_dirty_all();
        return;
    }
    if (s == S_PEDAL) {
        ui.page[S_PEDAL] = (uint8_t)(d > 0 && song.pedal[sq.trk]);
        ui.last_k = 0;
        ui_dirty_all();
        return;
    }
    if (s == S_ARREGLO && d < 0) {
        int r = lists[S_ARREGLO].sel, i;
        if (r < song.arr_len) {
            for (i = r; i < song.arr_len - 1; i++) {
                song.arr[i] = song.arr[i + 1];
                song.rep[i] = song.rep[i + 1];
            }
            song.arr_len--;
            song_dirty = 1;
            ui_dirty_all();
        }
        return;
    }
    if (s == S_AJUSTES && lists[S_AJUSTES].sel == 3 && d > 0) {
        if (ui.confirm_reset) {
            seq_stop();
            song_defaults();
            song_dirty = 1;
            ui.confirm_reset = 0;
            app_say(TR("TEMA", "SONG"), TR("NUEVO", "NEW"));
        } else {
            ui.confirm_reset = 1;
        }
        ui_dirty_all();
        return;
    }
    if (SCR[s].np) {
        const char *pgs[3];
        int np = scr_pages(s, pgs), pg = clamp(ui.page[s] + d, 0, np - 1);
        ui.page[s] = (uint8_t)pg;
        if (s == S_FILTRO)
            eng_snd[sq.trk].ftype = (uint8_t)pg;
        ui.last_k = 0;
        ui_dirty_all();
        return;
    }
    octave_step(d);
}

static int key_note(uint32_t k)
{
    int n = 53 + (int)k + 12 * ui.oct + song.transp;
    if (eng_snd[sq.trk].circ >= CI_FE && fe_is_drum(eng_snd[sq.trk].circ - CI_FE))   /* a Felucca kit: the GM map */
        return clamp(fe_key_note(eng_snd[sq.trk].circ - CI_FE, (int)k + 12 * ui.oct), 0, 127);
    if (song.lock) {                     /* fixed to the scale: up to the next note in it */
        int i;
        for (i = 0; i < 12; i++) {
            int pc = ((n + i) % 12 - song.root + 24) % 12;
            if ((SCALE_MASK[song.scale] >> pc) & 1) {
                n += i;
                break;
            }
        }
    }
    return clamp(n, 0, 127);
}
static int key_vel(uint32_t k)
{
    int v = (int)touch_vel(k);
    switch (song.velmode) {
    case 0: return 100;
    case 1: return clamp(50 + v * 6 / 10, 1, 127);
    case 3: return clamp(v * 12 / 10, 1, 127);
    default: return clamp(v, 1, 127);
    }
}
static void arp_add(int note)
{
    int n = sq.arp_n, i, j;
    if (n >= 8)
        return;
    for (i = 0; i < n && sq.arp_notes[i] < note; i++)
        ;
    for (j = n; j > i; j--)
        sq.arp_notes[j] = sq.arp_notes[j - 1];
    sq.arp_notes[i] = (uint8_t)note;
    sq.arp_n = (uint8_t)(n + 1);
}
static void arp_remove(int note)
{
    int n = sq.arp_n, i, j;
    for (i = 0; i < n; i++)
        if (sq.arp_notes[i] == note) {
            for (j = i; j < n - 1; j++)
                sq.arp_notes[j] = sq.arp_notes[j + 1];
            sq.arp_n = (uint8_t)(n - 1);
            return;
        }
}

/* where a note played now lands, in 64ths of the section: rounded to the grid (1/4 .. 1/32) */
/* where the sequencer is now, in 64ths of the bar, to the audio frame: the 64th that ticked last and how far into
 * the next (sq.left counts the frames to it) */
static float seq_pos64(void)
{
    int len64 = song.len[song.sec] * 4;
    float frac = tick_len_now ? 1.0f - (float)sq.left / (float)tick_len_now : 0.0f, p;
    p = (float)(sq.step * 4 + sq.sub) - 1.0f + fm_clampf(frac, 0.0f, 1.0f);
    if (p < 0.0f)
        p += (float)len64;
    return p;
}
static float rec_raw;                    /* (the tests: where the last note was played, before the grid) */
static int quantise(float p)
{
    int len64 = song.len[song.sec] * 4, u = GRID_64[song.qgrid & 3u], q = (int)(p / (float)u + 0.5f) * u;
    return len64 ? q % len64 : 0;
}
static uint8_t rec_last_step, rec_last_late;   /* (the tests ask where the last note went) */
static void record_note(int note, int vel)   /* REC armed: into the section, quantised */
{
    int i, late = 0, sec = song.sec, t = sq.trk;
    step_t *p;
    if (sq.playing) {
        float p = seq_pos64();
        int q = quantise(p);
        rec_raw = p;
        i = q / 4;
        late = (q % 4) >= 2;
    } else {                             /* stopped: one step after the other, from the cursor */
        i = ui.cur;
        ui.cur = (uint8_t)((ui.cur + (song.qgrid >= 2 ? 1 : GRID_64[song.qgrid] / 4)) % song.len[sec]);
    }
    p = &song.pat[sec][t][i];
    p->note = (uint8_t)note;
    p->vel = (uint8_t)vel;
    p->chance = 100;
    p->flags = 0;
    if (late)
        song.late[sec][t] |= (uint16_t)(1u << i);
    else
        song.late[sec][t] &= (uint16_t)~(1u << i);
    rec_last_step = (uint8_t)i;
    rec_last_late = (uint8_t)late;
    song_dirty = 1;
    if (!sq.playing)                     /* playing, the next step draws it (in 1/16 or less): the keys come first */
        ui_dirty(ROW_BODY - 6, ROW_BODY + 104);
}

static const uint8_t WK[16] = PLAT_WHITE_KEYS, BKY[11] = PLAT_BLACK_KEYS;
static int white_index(uint32_t k) { for (int i = 0; i < 16; i++) if (WK[i] == k) return i; return -1; }
static int black_index(uint32_t k) { for (int i = 0; i < 11; i++) if (BKY[i] == k) return i; return -1; }
static uint8_t perf_mute;                /* the tracks muted by a black key on Performance */

static void key_down(uint32_t k)
{
    int wi = white_index(k), bi = black_index(k), note, vel;
    uint32_t btn = ui.btn;
    if (btn >> B_HOME & 1u) {            /* HOME + a black key: a shortcut */
        if (bi >= 0) {
            ui.home_used = 1;
            if (SHORT_SCR[bi] == 255) {
                seq_stop();
                eng_all_off();
                app_say(TR("PÁNICO", "PANIC"), TR("SILENCIO", "SILENCE"));
            } else {
                ui.atajos = 0;
                ui_go(SHORT_SCR[bi]);
            }
        }
        return;
    }
    if (btn >> B_SEL & 1u) {             /* SCL + a key: the root */
        song.root = (uint8_t)((53 + k) % 12u);
        song_dirty = 1;
        app_say(TR("TÓNICA", "ROOT"), NOTE_NAME[song.root]);
        ui_dirty_all();
        return;
    }
    if ((btn >> B_SEQ & 1u) && wi >= 0) {   /* SEQ + a white key: that step up close */
        ui.cur = (uint8_t)wi;
        ui.home_used = 1;
        ui_go(S_PASO);
        paso_load();
        ui_dirty_all();
        return;
    }
    if (ui.scr == S_SECCION && wi >= 0) {   /* on the section, the white keys are its steps */
        step_t *p = step_at(wi);
        if (p->note) {
            p->note = 0;
            song.late[song.sec][sq.trk] &= (uint16_t)~(1u << wi);
        } else {
            p->note = (uint8_t)(ui.last_note[sq.trk] > 0 ? ui.last_note[sq.trk] : 60);
            p->vel = 100;
            p->chance = 100;
            p->flags = 0;
        }
        ui.cur = (uint8_t)wi;
        song_dirty = 1;
        ui_dirty(24, 240);
        return;
    }
    if (ui.scr == S_PERF) {
        if (wi >= 0 && PERF_MAP[wi] != PF_NONE) {
            if (PERF_MAP[wi] == PF_FILL)
                sq.fill = 1;
            else
                eng_perf = PERF_MAP[wi];
            ui_dirty(24, 90);
        } else if (bi >= 0 && bi < NTRK) {
            if (!eng_snd[bi].mute) {
                eng_snd[bi].mute = 1;
                perf_mute |= (uint8_t)(1u << bi);
            }
        }
        return;
    }
    if (ui.scr == S_MEZCLA && bi >= 0 && bi < NTRK) {
        eng_snd[bi].mute ^= 1u;
        song_dirty = 1;
        ui_dirty_all();
        return;
    }
    note = key_note(k);
    vel = key_vel(k);
    ui.held[k] = (int8_t)note;
    ui.vel[k] = (uint8_t)vel;
    ui.last_note[sq.trk] = (int8_t)note;
    if (song.arp_on)
        arp_add(note);
    else {
        eng_note(sq.trk, note, vel);
        midi_note(1, note, vel);
    }
    if (sq.rec && !song.arp_on)
        record_note(note, vel);
}

static void key_up(uint32_t k)
{
    int wi = white_index(k), bi = black_index(k);
    if (ui.scr == S_PERF) {
        if (wi >= 0 && PERF_MAP[wi] == PF_FILL)
            sq.fill = 0;
        else if (wi >= 0 && eng_perf == PERF_MAP[wi])
            eng_perf = PF_NONE;
        if (bi >= 0 && bi < NTRK && (perf_mute >> bi & 1u)) {
            eng_snd[bi].mute = 0;
            perf_mute &= (uint8_t)~(1u << bi);
        }
        ui_dirty(24, 90);
    }
    if (ui.held[k] >= 0) {
        int note = ui.held[k];
        if (song.arp_on)
            arp_remove(note);
        else {
            eng_note(sq.trk, note, 0);
            midi_note(0, note, 0);
        }
        ui.held[k] = -1;
    }
}

static void button_down(int b)
{
    switch (b) {
    case B_HOME:
        ui.home_t = plat_ms() | 1u;
        ui.home_used = 0;
        break;
    case B_SEQ:
        ui.seq_next = ui.scr == S_SECCION;
        ui.home_used = 0;
        if (ui.scr != S_SECCION)
            ui_go(S_SECCION);
        break;
    case B_REC:                          /* one press records: to Grabar, armed, playing; again: stop recording */
        if (sq.rec) {
            sq.rec = 0;
        } else {
            sq.rec = 1;
            if (ui.scr != S_GRABAR)
                ui_go(S_GRABAR);
            if (!sq.playing)
                seq_start();
        }
        ui_dirty_all();
        break;
    case B_PLAY:
        if (sq.playing)
            seq_stop();
        else
            seq_start();
        ui_dirty_all();
        break;
    case B_SAVE: ui_go(S_GUARDAR); break;
    case B_EDIT: ui_go(ui.scr == S_CIRC ? S_FILTRO : ui.scr == S_FILTRO ? S_VOZ : S_CIRC); break;
    case B_ENV:
        if (ui.scr == S_ENV) {
            ui.page[S_ENV] ^= 1u;
            ui_dirty_all();
        } else
            ui_go(S_ENV);
        break;
    case B_LFO: ui_go(S_LFO); break;
    case B_SEL: ui_go(S_ESCALA); break;
    case B_ARP:
        song.arp_on ^= 1u;
        if (!song.arp_on)
            sq.arp_n = 0;
        ui_go(S_ARP);
        ui_dirty_all();
        break;
    case B_FX:
        if (ui.scr == S_EFECTOS) {
            ui.page[S_EFECTOS] ^= 1u;
            ui_dirty_all();
        } else
            ui_go(S_EFECTOS);
        break;
    case B_GLO:
        ui_go(ui.scr == S_MEZCLA ? S_MIDI : ui.scr == S_MIDI ? S_AJUSTES : ui.scr == S_AJUSTES ? S_SAMPLES : S_MEZCLA);
        break;
    case B_OCTDN: oct_button(-1); break;
    case B_OCTUP: oct_button(1); break;
    default: break;
    }
}

static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k, now = plat_ms();
    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if ((btn & bit) && !(ui.btn & bit)) {
            ui.btn = btn;                /* (the held set, for the keys this frame) */
            button_down((int)k);
        }
    }
    if (!(btn >> B_HOME & 1u) && ui.home_t) {   /* HOME up: a tap goes to the song; after the map, back */
        if (ui.atajos) {
            ui.atajos = 0;
            if (ui.scr == S_ATAJOS)
                ui_go(ui.prev);
        } else if (!ui.home_used)
            ui_go(S_TEMA);
        ui.home_t = 0;
    } else if (ui.home_t && !ui.atajos && !ui.home_used && now - ui.home_t >= 400u) {
        ui.atajos = 1;
        ui_go(S_ATAJOS);
    }
    if (!(btn >> B_SEQ & 1u) && (ui.btn >> B_SEQ & 1u) && ui.seq_next) {
        ui.seq_next = 0;
        if (!ui.home_used && ui.scr == S_SECCION) {
            song.sec = (uint8_t)((song.sec + 1u) % NSEC);
            ui_dirty_all();
        }
    }
    ui.btn = btn;
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit))
            key_down(k);
        else if (!(keys & bit) && (ui.keys & bit))
            key_up(k);
    }
    ui.keys = keys;
    enc_input();
    {                                    /* the lights: where we are, and what plays */
        static const uint8_t BTN_OF[NS] = {B_HOME, B_SEQ, B_SEQ, B_HOME, B_SEL, B_ARP, B_REC, B_HOME, B_HOME, B_HOME,
                                           B_EDIT, B_HOME, B_EDIT, B_EDIT, B_ENV, B_LFO, B_GLO, B_FX, B_HOME, B_HOME,
                                           B_SAVE, B_GLO, B_GLO, B_GLO, B_HOME, B_HOME};
        uint32_t lb = btn | 1u << BTN_OF[ui.scr], lk = keys;
        int i;
        if (sq.playing)
            lb |= 1u << B_PLAY;
        if (sq.rec)
            lb |= 1u << B_REC;
        if (song.arp_on)
            lb |= 1u << B_ARP;
        if (song_dirty)
            lb |= 1u << B_SAVE;
        if (ui.scr == S_SECCION) {
            for (i = 0; i < 16; i++)
                if (step_at(i)->note || (sq.playing && i == sq.step))
                    lk |= 1u << WK[i];
        } else if (ui.scr == S_ATAJOS) {
            for (i = 0; i < 11; i++)
                lk |= 1u << BKY[i];
        }
        plat_glow(1);
        plat_leds(lb, lk);
    }
}

void app_input_only(void) { input(); }

/* ================================================================ the frame === */
void app_init(void)
{
    int i;
    eng_init();
    fe_list_make();
    song_load();
    eng_maxvol = song.maxvol;
    for (i = 0; i < NTRK; i++)
        sq.active[i] = -1;
    sq.arp_play = -1;
    for (i = 0; i < NKEYS; i++)
        ui.held[i] = -1;
    eng_spb = SR * 60.0f / (float)song.bpm;
}

void app_ui_init(void)
{
    int i;
    touch_on(1);
    fonts_measure();
    for (i = 0; i < NTRK; i++)
        ui.last_note[i] = (int8_t)(eng_snd[i].circ == CI_DRUM ? 60 : 48);
    ui.scr = S_TEMA;
    ui.prev = S_TEMA;
    for (i = 0; i < NS; i++) {
        lists[i].n = 0;
        lists[i].sel = 0;
    }
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui_dirty_all();
}

void app_frame(void)
{
    static uint8_t last_step = 255, last_play, last_rec;
    uint32_t now = plat_ms();
    int i;
    input();
    fe_poll();
    ann_tick(now);
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui_dirty(0, 24);
    }
    if (sq.playing != last_play || sq.rec != last_rec) {
        last_play = sq.playing;
        last_rec = sq.rec;
        ui_dirty(0, 24);
    }
    if (sq.step != last_step) {         /* the playhead (once a step): only the screens that show it */
        step_flash = 0;
        last_step = sq.step;
        if (ui.scr == S_TEMA)
            ui_dirty(ROW_BODY + 32, ROW_BODY + 108);
        else if (ui.scr == S_SECCION)
            ui_dirty(ROW_BODY, ROW_BODY + 72);
        else if (ui.scr == S_GRABAR)
            ui_dirty(ROW_BODY - 6, ROW_BODY + 104);
    }
    {                                    /* the meters, about 15 times a second */
        static uint32_t meters_at;
        if (ui.scr == S_MEZCLA && now - meters_at >= 66u) {
            meters_at = now;
            ui_dirty(96, 170);
        }
    }
    for (i = 0; i < NTRK; i++)
        eng_peak[i] *= 0.8f;
    if (is_list_screen(ui.scr)) {        /* the list sliding */
        list_t *l = &lists[ui.scr];
        int moving;
        list_pos(l, &moving);
        if (moving || plat_ms() - l->t0 < 200u)
            ui_dirty(84, 224);
    }
    if (ui.dirty1 > ui.dirty0 && now - ui.drawn_at >= 30u) {
        int32_t y0 = ui.dirty0, y1 = ui.dirty1;
        ui.dirty0 = ui.dirty1 = 0;
        ui.drawn_at = now;
        ui_redraw(y0, y1);
    }
}

/* ------------------------------------------------------------ backup --- */
/* a backup holds the saved song (what SAVE wrote); the song being edited stays as it is until a restore */
int app_backup_playing(void) { return sq.playing; }
void app_backup_flush(void)              /* stopped, a backup takes the song as it is now: saved first */
{
    if (song_dirty && !sq.playing && !backup_held)
        song_save();
}
void app_backup_hold(int on) { backup_held = (uint8_t)(on != 0); }
void app_backup_restored(void)
{
    seq_stop();
    song_load();
    eng_maxvol = song.maxvol;
    eng_spb = SR * 60.0f / (float)song.bpm;
    song_dirty = 0;
    ui_dirty_all();
}

/* ------------------------------------------------------------ companion --- */
int app_file_busy(void) { return sq.playing; }
void app_file_changed(uint32_t obj)
{
    if (obj != OBJ_SETTINGS)
        return;
    seq_stop();
    song_load();
    song_dirty = 0;
    ui_dirty_all();
}

#ifdef PLAT_HOST
/* svg FILE: the screen as it is now, as an SVG of 240 x 240 (rectangles, circles, lines and text) */
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    char path[512];
    int i;
    (void)b, (void)c, (void)d;
    if (strcmp(cmd, "svg"))
        return 0;
    snprintf(path, sizeof path, "%s/%s", plat_host_dir, a);
    svg_f = fopen(path, "w");
    if (!svg_f)
        return 1;
    fprintf(svg_f, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"240\" height=\"240\" viewBox=\"0 0 240 240\">\n"
            "  <rect x=\"0\" y=\"0\" width=\"240\" height=\"240\" fill=\"#000000\"/>\n");
    ui_redraw(0, 240);
    fprintf(svg_f, "</svg>\n");
    fclose(svg_f);
    svg_f = 0;
    for (i = 0; i < svg_nseen; i++)
        free(svg_seen[i]);
    svg_nseen = 0;
    return 1;
}
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "screen"))
        *got = ui.scr;
    else if (!strcmp(what, "bpm"))
        *got = song.bpm;
    else if (!strcmp(what, "playing"))
        *got = sq.playing;
    else if (!strcmp(what, "track"))
        *got = sq.trk;
    else if (!strcmp(what, "step"))
        *got = sq.step;
    else if (!strcmp(what, "dirty"))
        *got = song_dirty;
    else if (!strcmp(what, "rec"))
        *got = sq.rec;
    else if (!strcmp(what, "sec"))
        *got = song.sec;
    else if (!strcmp(what, "pos64"))      /* where the sequencer is, in 64ths of the bar */
        *got = (int)(seq_pos64() * 100.0f);
    else if (!strcmp(what, "rec_raw"))
        *got = (int)(rec_raw * 100.0f);
    else if (!strcmp(what, "rec_step"))
        *got = rec_last_step;
    else if (!strcmp(what, "rec_late"))
        *got = rec_last_late;
    else if (!strcmp(what, "px")) {      /* pixels drawn since the last ask */
        *got = (int)px_drawn;
        px_drawn = 0;
    } else if (!strncmp(what, "note", 4) && what[4] >= '0') {   /* noteSTII: section S, track T, step II */
        int sc = what[4] - '0', tk = what[5] - '0', st = (what[6] - '0') * 10 + (what[7] - '0');
        *got = song.pat[sc & 3][tk % NTRK][st & 15].note;
    } else if (!strncmp(what, "late", 4) && what[4] >= '0') {   /* lateST: the mask */
        *got = song.late[(what[4] - '0') & 3][(what[5] - '0') % NTRK];
    } else if (!strcmp(what, "count")) {   /* the notes in the whole song */
        int a, b, c, n = 0;
        for (a = 0; a < NSEC; a++)
            for (b = 0; b < NTRK; b++)
                for (c = 0; c < NSTEP; c++)
                    n += song.pat[a][b][c].note != 0;
        *got = n;
    } else
        return 0;
    return 1;
}
#endif
