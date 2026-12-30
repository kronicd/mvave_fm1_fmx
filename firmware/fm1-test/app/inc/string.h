/* SPDX-License-Identifier: MPL-2.0 */
/* The FM-1's toolchain has no libc headers: what firmware/common/fmx_client.c takes from <string.h>, as felucca-bsp's
 * chip/libc.c defines it (the firmware build only: fm1.toml device_include) */
#pragma once
void *memset(void *d, int c, unsigned n);
void *memcpy(void *d, const void *s, unsigned n);
int memcmp(const void *a, const void *b, unsigned n);
/* strlen: chip/libc.c's str_len (in scope: device/unity.c includes libc.c before the app) */
#define strlen(s) ((__SIZE_TYPE__)str_len(s))
