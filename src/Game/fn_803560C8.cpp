/* Button-mask tests (placeholder file name; see Game/fn_803560C8.h). Definitions are in reverse
 * address order (the compiler emits functions last-defined first). Each mask test is written out
 * in place, as fn_80349800 writes the same test: all bits of the mask set, or its bits in the
 * 0x3C0 or the 0x3C0000 group not zero and all set. fn_803560C8 and fn_80356260 keep the mask in
 * a local; fn_80356190 reads the table entry twice, which gives the original's registers there. */
#include "Game/fn_803560C8.h"
#include "Game/UnkObject_80051734.h"

/* Ten sets of up to three button masks (names inferred; 0 marks an unused slot). */
static unsigned int s_maskSets[10][3] = {
    {0x400, 0, 0},    {0x400, 0x8, 0x1}, {0x10, 0x2, 0}, {0x40040, 0, 0}, {0x80080, 0, 0},
    {0x100100, 0, 0}, {0x200200, 0, 0},  {0x800, 0, 0},  {0x2000, 0, 0},  {0x1000, 0, 0},
};
/* The index of the last pad in which fn_80356260 found a mask of set 1 pressed. */
static int s_lastPad;
/* The table that the tests read; fn_803563C0 points it at s_maskSets. */
static unsigned int (*s_currentMaskSets)[3];

extern "C" void fn_803563C0(void) {
    s_currentMaskSets = s_maskSets;
}

extern "C" bool fn_80356260(int set, int pad) {
    unsigned int mask;
    for (int i = 0; i < 3; i++) {
        mask = s_currentMaskSets[set][i];
        if (mask != 0) {
            unsigned int buttons =
                UnkObjectSingleton_80051734::Instance()->field_0x28[pad].field_0x8;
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
                if (set == 1) {
#if defined(VERSION_GUPE8P)
                    /* USA: records the last of pads 0 and 1 in which the mask is pressed. */
                    for (unsigned int j = 0; j < 2; j++) {
                        mask = s_currentMaskSets[set][i];
                        buttons = UnkObjectSingleton_80051734::Instance()->field_0x28[j].field_0x8;
                        if ((mask & buttons) == mask) {
                            pressed = true;
                        } else if ((mask & 0x3C0) != 0 &&
                                   ((mask & 0x3C0) & buttons) == (mask & 0x3C0)) {
                            pressed = true;
                        } else if ((mask & 0x3C0000) != 0 &&
                                   ((mask & 0x3C0000) & buttons) == (mask & 0x3C0000)) {
                            pressed = true;
                        } else {
                            pressed = false;
                        }
                        if (pressed) {
                            s_lastPad = j;
                        }
                    }
#else
                    /* Japan and PAL: pads 4 and 5 are first mapped to the states they copy (as
                     * fn_80349800 maps them, but without its range check on field_0x11C[0]). A
                     * mapped or plain pad below 3 is recorded directly; otherwise the first of
                     * pads 0 and 1 that is not one of the two mapped states and in which the mask
                     * is pressed is recorded. */
                    unsigned int index = pad;
                    unsigned int first = UnkObjectSingleton_80051734::Instance()->field_0x11C[0];
                    unsigned int second = UnkObjectSingleton_80051734::Instance()->field_0x11C[1];
                    if (pad == 4) {
                        index = first;
                    } else if (pad == 5) {
                        index = second;
                    }
                    if (index >= 3) {
                        for (unsigned int j = 0; j < 2; j++) {
                            if (j == first || j == second) {
                                continue;
                            }
                            mask = s_currentMaskSets[set][i];
                            buttons =
                                UnkObjectSingleton_80051734::Instance()->field_0x28[j].field_0x8;
                            if ((mask & buttons) == mask) {
                                pressed = true;
                            } else if ((mask & 0x3C0) != 0 &&
                                       ((mask & 0x3C0) & buttons) == (mask & 0x3C0)) {
                                pressed = true;
                            } else if ((mask & 0x3C0000) != 0 &&
                                       ((mask & 0x3C0000) & buttons) == (mask & 0x3C0000)) {
                                pressed = true;
                            } else {
                                pressed = false;
                            }
                            if (pressed) {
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
    }
    return false;
}

extern "C" bool fn_80356214(UnkObject_80051734 *object, unsigned int pad, unsigned int mask,
                            int delay, int interval) {
    return fn_80349800(UnkObjectSingleton_80051734::Instance(), pad, mask, delay, interval);
}

extern "C" bool fn_80356190(int set, u32 pad) {
    for (int i = 0; i < 3; i++) {
        if (s_currentMaskSets[set][i] != 0 && fn_80356214(UnkObjectSingleton_80051734::Instance(),
                                                          pad, s_currentMaskSets[set][i], 12, 1)) {
            return true;
        }
    }
    return false;
}

extern "C" bool fn_803560C8(int set, u32 pad) {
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

extern "C" int fn_803560C0(void) {
    return s_lastPad;
}

extern "C" bool fn_803560B8(void) {
    return false;
}
