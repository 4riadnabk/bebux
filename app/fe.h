/* SPDX-License-Identifier: GPL-3.0-only
 * Bebux: Felucca's engines as Bebux circuits: the six of Felucca-Engines (app/fe, MIT) and FM6, DRUM, PHYS and VOICE
 * of Felucca (app/felucca, GPL-3.0), by Leo Kuroshita, Hügelton Instruments. fe.c hosts them: one part per Bebux track, its voices, an envelope; the engines' presets are the
 * circuits' variants. Nothing here touches the platform. */
#pragma once
#include <stdint.h>

#define FE_NENG 10                       /* ANALOG LOFI TRIO WHEEL NOISE PHASE (MIT), FM6 DRUM PHYS VOICE (GPL) */
#define FE_NPART 5

int fe_npresets(int e);
const char *fe_eng_name(int e);
const char *fe_preset_name(int e, int p);
const char *fe_page_title(int e, int pg);     /* pg 0, 1: the engine's two pages of four */
const char *fe_label(int e, int k);           /* k 0..7 */
int fe_min(int e, int k);
int fe_max(int e, int k);
const char *fe_value_name(int e, int k, int v);   /* an enum's name, or 0 */
/* a preset: its eight values (as stored: value - min), ATK DEC SUS REL, MONO, the DELAY and REVERB sends (0..127) */
void fe_preset(int e, int p, uint8_t *fep, uint8_t *env4, uint8_t *mono, uint8_t *dly, uint8_t *rev);

int fe_is_drum(int e);                   /* hits: the keys play a GM kit */
int fe_key_note(int e, int k);           /* the note key k plays on e (DRUM: the GM map), -1: as usual */
void fe_poll(void);                      /* main loop, each frame: FM6's patches follow their SLOT */

/* the audio interrupt */
void fe_note(int part, int e, const uint8_t *fep, int note, int vel, int mono);   /* vel 0: off */
void fe_kill(int part);
/* add n (<= 32) frames of the part into out; a, d, s, r as Bebux's envelope knobs (0..127); cut: -64..63 to
 * the engine's cutoff; returns 1 while a voice sounds */
int fe_render(int part, int e, const uint8_t *fep, float *out, int n, int a, int d, int s, int r, int cut);
