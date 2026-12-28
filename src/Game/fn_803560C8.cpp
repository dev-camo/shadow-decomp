/* Button-mask tests (placeholder file name; see Game/fn_803560C8.h). Definitions are in reverse
 * address order (the compiler emits functions last-defined first). */
#include "Game/fn_803560C8.h"
#include "Game/GamePeripheral.h"

using Sonicteam::System::Peripheral::PadState;

/* Ten sets of up to three button masks (names inferred; 0 marks an unused slot). */
static unsigned int s_maskSets[10][3] = {
    {PadState::BUTTON_START, 0, 0},
    {PadState::BUTTON_START, PadState::BUTTON_X, PadState::BUTTON_A},
    {PadState::BUTTON_Y, PadState::BUTTON_B, 0},
    {PadState::DIRECTION_UP, 0, 0},
    {PadState::DIRECTION_DOWN, 0, 0},
    {PadState::DIRECTION_LEFT, 0, 0},
    {PadState::DIRECTION_RIGHT, 0, 0},
    {PadState::BUTTON_SELECT, 0, 0},
    {PadState::BUTTON_R, 0, 0},
    {PadState::BUTTON_L, 0, 0},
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
            GamePeripheralSingleton::Instance()->IsPressed(pad, s_currentMaskSets[set][i])) {
            if (set == 1) {
#if defined(VERSION_GUPE8P)
                /* USA: records the last of pads 0 and 1 in which the mask is pressed. */
                for (unsigned int j = 0; j < 2; j++) {
                    if (GamePeripheralSingleton::Instance()->IsPressed(j,
                                                                       s_currentMaskSets[set][i])) {
                        s_lastPad = j;
                    }
                }
#else
                /* Japan and PAL: pads 4 and 5 are first mapped to the user pads they copy (as
                 * GamePeripheral::IsPressedOrRepeated maps them, but without its range check on
                 * m_userPads[0]). A mapped or plain pad below 3 is recorded directly; otherwise
                 * the first of pads 0 and 1 that is not one of the two mapped pads and in which
                 * the mask is pressed is recorded.
                 *
                 * Matching workaround: the two mapped pads are held in an array, like the member
                 * that they come from. In two variables they get other registers (13 words
                 * differ). Revisit when the original's variables are known. */
                unsigned int index = pad;
                unsigned int userPads[2];
                userPads[0] = GamePeripheralSingleton::Instance()->m_userPads[0];
                userPads[1] = GamePeripheralSingleton::Instance()->m_userPads[1];
                if (pad == 4) {
                    index = userPads[0];
                } else if (pad == 5) {
                    index = userPads[1];
                }
                if (index >= 3) {
                    for (unsigned int j = 0; j < 2; j++) {
                        if (j == userPads[0] || j == userPads[1]) {
                            continue;
                        }
                        if (GamePeripheralSingleton::Instance()->IsPressed(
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

extern "C" bool TestPadMaskRepeat(GamePeripheral *object, unsigned int pad, unsigned int mask,
                                  int delay, int interval) {
    return GamePeripheralSingleton::Instance()->IsPressedOrRepeated(pad, mask, delay, interval);
}

extern "C" bool IsButtonSetRepeated(int set, u32 pad) {
    for (int i = 0; i < 3; i++) {
        if (s_currentMaskSets[set][i] != 0 &&
            TestPadMaskRepeat(GamePeripheralSingleton::Instance(), pad, s_currentMaskSets[set][i],
                              12, 1)) {
            return true;
        }
    }
    return false;
}

extern "C" bool IsButtonSetHeld(int set, u32 pad) {
    for (int i = 0; i < 3; i++) {
        if (s_currentMaskSets[set][i] != 0 &&
            GamePeripheralSingleton::Instance()->IsHeld(pad, s_currentMaskSets[set][i])) {
            return true;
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
