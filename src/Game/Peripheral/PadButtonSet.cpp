/* The tests of the button sets (file name inferred, see PadButtonSet.h). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Peripheral/PadButtonSet.h"
#include "Game/Peripheral/GamePeripheral.h"

using Sonicteam::System::Peripheral::PadState;

/* The buttons of each ButtonSet (0 for none). */
static unsigned int s_buttonSets[10][3] = {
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
/* The pad that IsButtonSetPressed recorded last for BUTTON_SET_DECIDE. */
static int s_lastDecidePad;
/* The table that the tests read. */
static unsigned int (*s_currentButtonSets)[3];

void InitButtonSets() {
    s_currentButtonSets = s_buttonSets;
}

bool IsButtonSetPressed(ButtonSet set, int pad) {
    for (int i = 0; i < 3; i++) {
        if (s_currentButtonSets[set][i] != 0 &&
            GamePeripheralSingleton::Instance()->IsPressed(pad, s_currentButtonSets[set][i])) {
            if (set == BUTTON_SET_DECIDE) {
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
                /* USA versions: records the last of pads 0 and 1 on which the button went down. */
                for (unsigned int j = 0; j < 2; j++) {
                    if (GamePeripheralSingleton::Instance()->IsPressed(
                            j, s_currentButtonSets[set][i])) {
                        s_lastDecidePad = j;
                    }
                }
#else
                /* The others: pads 4 and 5 are first mapped to the user pads they copy (as
                 * GamePeripheral::IsPressedOrRepeated maps them, but without its range check on
                 * m_userPads[0]). A mapped or plain pad below 3 is recorded directly; otherwise the
                 * first of pads 0 and 1 that is not one of the two mapped pads and on which the
                 * button went down is recorded.
                 *
                 * Matching workaround: the two mapped pads are held in an array, like the member
                 * that they come from. In two variables they get other registers (13 words differ).
                 * Revisit when the original's variables are known. */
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
                                j, s_currentButtonSets[set][i])) {
                            s_lastDecidePad = j;
                            break;
                        }
                    }
                } else {
                    s_lastDecidePad = index;
                }
#endif
            }
            return true;
        }
    }
    return false;
}

bool IsButtonSetRepeated(ButtonSet set, u32 pad) {
    for (int i = 0; i < 3; i++) {
        if (s_currentButtonSets[set][i] != 0 && GamePeripheralSingleton::Instance()->IsRepeated(
                                                    pad, s_currentButtonSets[set][i], 12, 1)) {
            return true;
        }
    }
    return false;
}

bool IsButtonSetHeld(ButtonSet set, u32 pad) {
    for (int i = 0; i < 3; i++) {
        if (s_currentButtonSets[set][i] != 0 &&
            GamePeripheralSingleton::Instance()->IsHeld(pad, s_currentButtonSets[set][i])) {
            return true;
        }
    }
    return false;
}

int GetLastDecideButtonPad() {
    return s_lastDecidePad;
}

bool IsJapaneseButtonLayout() {
    return false;
}
