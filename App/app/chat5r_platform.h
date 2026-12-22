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

#ifdef ENABLE_C5R_PROBE
/* MCU temperature sensor and VREFINT, raw 12-bit (as App/apps/sysinfo): temperature
 * sample << 16 | vref sample, 0 on timeout. The battery reading converts whatever channel is
 * selected, so the channel, sample time and CR2 are restored. Called every second. */
static inline uint32_t C5R_TEMP_SAMPLE(void)
{
    volatile uint32_t *const adc = (volatile uint32_t *)0x40012400u;
    const uint32_t cr2 = adc[2], smpr2 = adc[4], sqr3 = adc[14];
    uint32_t out = 0, i, ch;
    adc[2] = cr2 | (1u << 23);                          /* TSVREFE */
    adc[4] = (smpr2 & ~(0x3Fu << 18)) | (0x3Fu << 18);  /* channels 16, 17: longest sample */
    for (i = 0; i < 2000u; i++)                         /* sensor start-up, about 100 us */
        __NOP();
    for (ch = 16; ch <= 17; ch++) {
        uint16_t t = 0xFFFFu;
        adc[14] = (sqr3 & ~0x1Fu) | ch;
        adc[0] = ~(1u << 1);
        adc[2] |= (1u << 22) | (1u << 20);              /* SWSTART, EXTTRIG */
        while ((adc[0] & (1u << 1)) == 0u && --t)
            ;
        if (!t) {
            out = 0;
            break;
        }
        out = (out << 16) | (adc[20] & 0x0FFFu);
    }
    adc[14] = sqr3;
    adc[4] = smpr2;
    adc[2] = cr2;
    return out;
}
#define C5R_TEMP_SAMPLE C5R_TEMP_SAMPLE

/* Clock monitor against the USB host (probe builds, USB connected): the 11-bit USB frame
 * number counts host milliseconds. Every 10 s: "!UCK <c5r_port_ms> <host ms> <sum of 10
 * temperature samples> <sum of 10 vref samples>". Called every 10 ms; temp is the latest
 * C5R_TEMP_SAMPLE value, taken once a second. */
uint32_t c5r_port_ms(void);
static inline void C5R_PLATFORM_TICK(uint32_t temp)
{
    static uint32_t host_ms, sum_t, sum_v;
    static uint16_t last_frame, n;
    static uint16_t ticks;
    char line[64] = "!UCK ", *p = line + 5;
    const uint16_t f = (uint16_t)(USBD->FRAME & 0x7FFu);
    const uint32_t ms = c5r_port_ms();
    host_ms += (uint16_t)(f - last_frame) & 0x7FFu;
    last_frame = f;
    if (++ticks % 100u == 0u) {             /* once a second: the latest temperature */
        sum_t += temp >> 16;
        sum_v += temp & 0xFFFFu;
        n++;
    }
    if (ticks < 1000u || n < 10u)
        return;
    ticks = 0;
    {
        const uint32_t v[4] = {ms, host_ms, sum_t, sum_v};
        uint8_t i;
        for (i = 0; i < 4; i++) {
            char d[11];
            uint8_t k = 0;
            uint32_t x = v[i];
            do {
                d[k++] = (char)('0' + x % 10u);
                x /= 10u;
            } while (x);
            while (k)
                *p++ = d[--k];
            *p++ = i < 3 ? ' ' : '\r';
        }
        *p++ = '\n';
    }
    sum_t = sum_v = 0;
    n = 0;
    VCP_Send((const uint8_t *)line, (uint16_t)(p - line));
}
#define C5R_PLATFORM_TICK C5R_PLATFORM_TICK
#endif

/* host line protocol goes to the USB-C virtual COM port */
#define C5R_HOST_WRITE(s, n) VCP_Send((const uint8_t *)(s), (n))
#define C5R_BEEP_MSG() AUDIO_PlayBeep(BEEP_880HZ_60MS_TRIPLE_BEEP)
#define C5R_BEEP_ERR() AUDIO_PlayBeep(BEEP_500HZ_60MS_DOUBLE_BEEP_OPTIONAL)

#endif
