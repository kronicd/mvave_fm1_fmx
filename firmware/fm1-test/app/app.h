/* SPDX-License-Identifier: MPL-2.0 */
/* The FMX test firmware: an fm1-base app that runs each of the addon's functions from the FM-1's side, one at a time,
 * and shows what came back. For bring-up of the FMX board in a real FM-1 (app.c says what each test does). */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "fatfs/ff.h"

#define APP_NAME "FMX TEST"
#define APP_SPLASH_RGB RGB(200, 60, 80)
#define APP_BLOCK 256u
#define APP_CANVAS_PX (240u * 48u)       /* a strip at a time */
#define APP_LOOP                         /* app_loop: the lease and the mic, every main-loop pass */

enum { OBJ_PANEL, OBJ_NOBJ };            /* the store: the panel calibration (the platform's) */
#define APP_STORE_MAP {0xDC000u}

/* the contract: the platform calls these */
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
void app_loop(void);

/* the host simulator's checks (host/plat_host.c "expect"): fmx_found (0 on the host: no addon), fmx_ran (tests run) */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
