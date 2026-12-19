/* SPDX-License-Identifier: GPL-3.0-only
 * Bebux: the sound engine (engine.c, compiled at -O2). The UI writes the parameters (bytes, 0..127 unless said);
 * notes reach the audio interrupt through a small queue; eng_render runs in the audio interrupt. */
#pragma once
#include <stdint.h>

#define NTRK 5                           /* tracks P1..P5 */
#define NVOICE 8                         /* voices shared by the tracks */
#define SR 44100.0f

/* the circuits (sound engines) */
enum { CI_ANALOG, CI_FM, CI_DRUM, CI_PHYS, CI_VOICE, CI_LOFI, CI_NOISE, CI_PHASE, NCIRC_OWN };
#define CI_FE NCIRC_OWN                  /* CI_FE + e: Felucca's engine e (fe.h), its presets the variants */
#define NCIRC (CI_FE + 10)               /* (fe.h FE_NENG) */

/* one track's sound: bytes only, so the UI can address it as p[i] and a saved song is checked byte by byte */
typedef struct {
    uint8_t circ;                        /* CI_* */
    uint8_t cp[4];                       /* the circuit's own four knobs */
    uint8_t oct, fine;                   /* octave 0..4 (2 = none), fine 0..127 (64 = none) */
    uint8_t ftype, cutoff, res, drive, fenv;   /* filter: type 0 LP 1 HP 2 BP; fenv 0..127 (64 = none) */
    uint8_t a, d, s, r;                  /* amp envelope */
    uint8_t a2, d2, s2, r2;              /* envelope 2: the filter's */
    uint8_t lrate, ldepth, lshape, ldest;      /* LFO: shape 0..3 sine tri square random; dest 0..3 pitch cutoff amp pan */
    uint8_t mono, glide, spread, velsens;      /* voice */
    uint8_t level, pan, sdly, srev;      /* mix: pan 64 = centre */
    uint8_t mute;
    uint8_t fep[8], fpre;                /* a Felucca circuit's eight values (value - min) and the preset it came from */
} sound_t;
#define SOUND_N ((int)sizeof(sound_t))

typedef struct {
    uint8_t time, fdbk, tone, mix;       /* delay; time 0..127 → 1/32 .. 1/2 note, synced */
    uint8_t size, decay, rtone, rmix;    /* reverb */
} fx_t;

/* performance effects (held keys on the Performance screen) */
enum { PF_NONE, PF_REP8, PF_REP16, PF_REP32, PF_REVERSE, PF_SWEEP, PF_TAPESTOP, PF_FREEZE, PF_OCTUP, PF_OCTDN,
       PF_FLANGER, PF_PHASER, PF_REVTHROW, PF_ECHOTHROW, PF_FILL, NPF };

extern sound_t eng_snd[NTRK];
extern fx_t eng_fx;
extern volatile uint8_t eng_perf;        /* PF_*: the effect held now */
extern volatile float eng_spb;           /* samples per beat (the tempo) */
extern volatile uint8_t eng_maxvol;      /* Escenario: 0..127 */
extern volatile float eng_peak[NTRK];    /* each track's level, for meters (decays in the UI) */

void eng_init(void);
/* main loop or the render: a note for a track (vel 1..127; 0 = off). Queued, taken at the next block */
void eng_note(int trk, int note, int vel);
void eng_click(int accent);              /* the metronome */
void eng_all_off(void);                  /* silence now */
/* the audio interrupt: n frames, added into l and r (cleared by the caller) */
void eng_render(float *l, float *r, int n);
