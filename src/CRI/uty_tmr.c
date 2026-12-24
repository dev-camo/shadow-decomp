/* CRI UTY (uty_tmr.c): the timer with which the library measures how long its functions take. On
 * the GameCube it is the processor's time base; the channel is a leftover of the PlayStation 2,
 * which has four timers. With channel -1 there is no timer. */
#include <dolphin/os.h>

#include "CRI/cricfg.h"
#include "CRI/uty.h"

/* numbers of the two halves of the time base */
#define UTYTMR_TBU 269
#define UTYTMR_TBL 268

Sint32 utytmr_ch = 0;

/* number of users
 * volatile: UTY_InitTmr and UTY_FinishTmr load the new count again before they test it, in the
 * PlayStation 2 release (SLUS-21261, 0x1BF690 and 0x1BF7E8) as well. */
volatile Sint32 utytmr_init_cnt = 0;

Sint64 utytmr_unit; /* ticks per second, 1 without a timer */

static void utytmr_SetTmrUnit(Sint64 unit);

/* An entry "TMR_CH" in the configuration (cfg_lib.c) takes the place of ch. */
void UTY_InitTmr(Sint32 ch) {
    Sint32 cfg_ch;

    if (CRICFG_Read("TMR_CH", &cfg_ch) == 0) {
        ch = cfg_ch;
    }
    utytmr_init_cnt++;
    if (utytmr_init_cnt > 1) {
        if (utytmr_ch == ch) {
            return;
        }
    }
    utytmr_ch = ch;
    if (ch == -1) {
        utytmr_SetTmrUnit(1);
        return;
    }
    utytmr_SetTmrUnit(OS_TIMER_CLOCK);
}

void UTY_FinishTmr(void) {
    utytmr_init_cnt--;
    if (utytmr_init_cnt == 0) {
        /* The PlayStation 2 release gives its timer the old mode back here. The time base does not
         * need that. */
    }
    if (utytmr_init_cnt < 0) {
        utytmr_init_cnt = 0;
    }
}

/* The upper half is read once more behind the lower one, until it has not changed in between. */
Sint64 UTY_GetTmr(void) {
    register Uint32 hi;
    register Uint32 lo;
    register Uint32 hi2;

    if (utytmr_init_cnt <= 0 || utytmr_ch == -1) {
        return 0;
    }
    // clang-format off
    asm {
    loop:
        mftb hi, UTYTMR_TBU
        mftb lo, UTYTMR_TBL
        mftb hi2, UTYTMR_TBU
        cmpw hi2, hi
        bne loop
    }
    // clang-format on
    return ((Sint64)hi << 32) | lo;
}

/* Whether there is no timer. */
Bool UTY_IsTmrVoid(void) {
    if (utytmr_unit == 1 || utytmr_unit == 0) {
        return TRUE;
    }
    return FALSE;
}

/* (PS2 0x1BF990) */
void UTY_SetTmrUnit(Sint64 unit) {
    utytmr_SetTmrUnit(unit);
}

Sint64 UTY_GetTmrUnit(void) {
    return utytmr_unit;
}

/* The name is inferred, after UTY_SetTmrUnit. (PS2 0x1BFB08) */
static void utytmr_SetTmrUnit(Sint64 unit) {
    utytmr_unit = unit;
}
