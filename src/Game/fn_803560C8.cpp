/* Button-mask tests (placeholder file name; see Game/fn_803560C8.h). Definitions are in reverse
 * address order (the compiler emits functions last-defined first). IsButtonSetTriggered tests pad
 * state field_0x8 through UnkObject_80051734::TestPadMask; IsButtonSetHeld writes the same mask
 * check in place against field_0x28[pad].flags. */
#include "Game/fn_803560C8.h"
#include "Game/UnkObject_80051734.h"

/* Ten sets of up to three button masks (names inferred; 0 marks an unused slot). */
static unsigned int s_maskSets[10][3] = {
    {0x400, 0, 0},    {0x400, 0x8, 0x1}, {0x10, 0x2, 0}, {0x40040, 0, 0}, {0x80080, 0, 0},
    {0x100100, 0, 0}, {0x200200, 0, 0},  {0x800, 0, 0},  {0x2000, 0, 0},  {0x1000, 0, 0},
};
/* The index of the last pad in which IsButtonSetTriggered found a mask of set 1 pressed. */
static int s_lastPad;
/* The table that the tests read; InitButtonMaskTable points it at s_maskSets. */
static unsigned int (*s_currentMaskSets)[3];

extern "C" void InitButtonMaskTable(void) {
    s_currentMaskSets = s_maskSets;
}

extern "C" bool IsButtonSetTriggered(int set, int pad) {
    for (int i = 0; i < 3; i++) {
        if (s_currentMaskSets[set][i] != 0 &&
            UnkObjectSingleton_80051734::Instance()->TestPadMask(pad, s_currentMaskSets[set][i])) {
            if (set == 1) {
#if defined(VERSION_GUPE8P)
                /* USA: records the last of pads 0 and 1 in which the mask is pressed. */
                for (unsigned int j = 0; j < 2; j++) {
                    if (UnkObjectSingleton_80051734::Instance()->TestPadMask(
                            j, s_currentMaskSets[set][i])) {
                        s_lastPad = j;
                    }
                }
#else
                /* Japan and PAL: pads 4 and 5 are first mapped to the states they copy (as
                 * UnkObject_80051734::TestPadMaskRepeat maps them, but without its range check on
                 * field_0x11C[0]). A mapped or plain pad below 3 is recorded directly; otherwise
                 * the first of pads 0 and 1 that is not one of the two mapped states and in which
                 * the mask is pressed is recorded.
                 *
                 * Matching workaround: the two mapped states are held in an array, like the
                 * member that they come from. In two variables they get other registers (13
                 * words differ). Revisit when the original's variables are known. */
                u32 index = pad;
                unsigned int copiedStates[2];
                copiedStates[0] = UnkObjectSingleton_80051734::Instance()->field_0x11C[0];
                copiedStates[1] = UnkObjectSingleton_80051734::Instance()->field_0x11C[1];
                if (pad == 4) {
                    index = copiedStates[0];
                } else if (pad == 5) {
                    index = copiedStates[1];
                }
                if (index >= 3) {
                    for (unsigned int j = 0; j < 2; j++) {
                        if (j == copiedStates[0] || j == copiedStates[1]) {
                            continue;
                        }
                        if (UnkObjectSingleton_80051734::Instance()->TestPadMask(
                                j, s_currentMaskSets[set][i])) {
                            s_lastPad = j;
                            break;
                        }
                    }
                } else {
                    s_lastPad = index;
                }
#endif
            }
            return true;
        }
    }
    return false;
}

extern "C" bool TestPadMaskRepeat(UnkObject_80051734 *object, unsigned int pad, unsigned int mask,
                                  int delay, int interval) {
    return UnkObjectSingleton_80051734::Instance()->TestPadMaskRepeat(pad, mask, delay, interval);
}

extern "C" bool IsButtonSetRepeated(int set, u32 pad) {
    for (int i = 0; i < 3; i++) {
        if (s_currentMaskSets[set][i] != 0 &&
            TestPadMaskRepeat(UnkObjectSingleton_80051734::Instance(), pad,
                              s_currentMaskSets[set][i], 12, 1)) {
            return true;
        }
    }
    return false;
}

extern "C" bool IsButtonSetHeld(int set, u32 pad) {
    unsigned int mask;
    for (int i = 0; i < 3; i++) {
        mask = s_currentMaskSets[set][i];
        if (mask != 0) {
            unsigned int buttons = UnkObjectSingleton_80051734::Instance()->field_0x28[pad].flags;
            bool pressed;
            if ((mask & buttons) == mask) {
                pressed = true;
            } else if ((mask & 0x3C0) != 0 && ((mask & 0x3C0) & buttons) == (mask & 0x3C0)) {
                pressed = true;
            } else if ((mask & 0x3C0000) != 0 &&
                       ((mask & 0x3C0000) & buttons) == (mask & 0x3C0000)) {
                pressed = true;
            } else {
                pressed = false;
            }
            if (pressed) {
                return true;
            }
        }
    }
    return false;
}

extern "C" int GetLastButtonSet1Pad(void) {
    return s_lastPad;
}

extern "C" bool IsJapaneseButtonLayout(void) {
    return false;
}
