/* Chat5R: UV-K1 (F4HWN Fusion v7.0.0) platform bindings. The other Chat5R sources are
 * identical in both forks; everything that differs lives here. SPDX-License-Identifier: Apache-2.0 */
#ifndef APP_CHAT5R_PLATFORM_H
#define APP_CHAT5R_PLATFORM_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "py32f0xx.h"
#include "c5r.h"
#include "app/chat5r.h"
#include "app/generic.h"
#include "audio.h"
#include "dcs.h"
#include "driver/bk4819.h"
#include "driver/bk4819-regs.h"
#include "driver/keyboard.h"
#include "driver/st7565.h"
#include "driver/system.h"
#include "driver/vcp.h"
#include "frequencies.h"
#include "functions.h"
#include "misc.h"
#include "radio.h"
#include "scheduler.h"
#include "settings.h"
#include "ui/helper.h"
#include "ui/ui.h"

/* BK4829 FFSK registers. With the BK4819 values (0x3F03 / 0x0008) the BK4829 finds the sync
 * only ~15% of the time. REG_58 bits 7:6 = 01 (undocumented) and the RX REG_59 preamble
 * field (10 bytes, with the 2-byte sync) were found by sweeping on air:
 * spec/phy-measurements.md. */
#define C5R_REG58 0x3F43u
#define C5R_REG59_RX 0x0090u

/* Received audio from REG_6F<6:0>, which on the BK4829 falls with audio level (measured:
 * silent carrier 56-76, tones and voice 8-20, no carrier 16-22 behind a closed squelch). */
#define C5R_AF_ACTIVE(r6f) (((r6f) & 0x7Fu) < 40u)

#define C5R_DCS(i) DCS_GetOption(i)

/* host line protocol goes to the USB-C virtual COM port */
#define C5R_HOST_WRITE(s, n) VCP_Send((const uint8_t *)(s), (n))
#define C5R_BEEP_MSG() AUDIO_PlayBeep(BEEP_880HZ_60MS_TRIPLE_BEEP)
#define C5R_BEEP_ERR() AUDIO_PlayBeep(BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL)

#endif
