/* SPDX-License-Identifier: GPL-3.0-only
 * Bebux, on fm1-base. This header is the app's half of the contract with the platform (device/unity.c,
 * host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"

#define APP_NAME "BEBUX"
#define APP_SPLASH_RGB RGB(214, 226, 204)
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#define APP_TOUCH                        /* velocity and pressure from the keys (lib/touch.h) */
#define APP_BLE_AT_BOOT 0

/* the store: the song, the panel calibration (the platform's) and a spare, and their flash offsets */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u}

/* the song can be kept as a file on a computer (fm1.toml companion = true) */
#define APP_FILE_OBJS {{OBJ_SETTINGS, PLAT_FK_SETTINGS, PLAT_FF_READ | PLAT_FF_WRITE, "song"}}
/* backup and restore over USB (fm1.toml backup = true; the site's Backup page): the saved song */
#define APP_BACKUP_OBJS {OBJ_SETTINGS}
#define APP_BACKUP_MAGIC 0x42584242u     /* "BBXB" */
#define APP_BACKUP_VERSION 1u
#ifdef BEBUX_EN
#define APP_BACKUP_WHAT "replaces the song"
#else
#define APP_BACKUP_WHAT "reemplaza la cancion"
#endif
int app_backup_playing(void);            /* 1: playing, no restore now */
void app_backup_flush(void);
void app_backup_hold(int on);            /* no saving while a backup streams */
void app_backup_restored(void);          /* the song from the flash again */
int app_file_busy(void);                 /* 1: no file written now (playing) */
void app_file_changed(uint32_t obj);     /* the computer wrote obj: load it again */

/* the contract: the platform calls these */
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

#define APP_HOST_EXPECT
#if defined(PLAT_HOST)
#define APP_HOST_CMD
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d);
#endif
int app_expect(const char *what, int *got);
