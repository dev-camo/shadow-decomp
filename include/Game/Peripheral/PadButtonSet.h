#ifndef GAME_PERIPHERAL_PADBUTTONSET_H
#define GAME_PERIPHERAL_PADBUTTONSET_H

#include <dolphin/types.h>

/* The sets of buttons by which the menus and messages ask for input, and their tests: any button of
 * a set will do. File name inferred: the North American Xbox release links this part of the folder
 * in alphabetical order, and this one (0x2A7D40) stands between GamePeripheralTask.cpp and
 * VibrationManager.cpp there. The other names are inferred, too.
 *
 * ButtonSet is an enumeration in the original too: the table of sets in MenuInput.cpp has a word
 * for each in the GameCube releases (USA (GUPE8P) 0x804FE628) and a single byte in the PS2 release
 * (SLUS-21261, 0x84D488), as the enumerations of the two compilers are. */
enum ButtonSet {
    BUTTON_SET_START,
    BUTTON_SET_DECIDE, /* START, X or A */
    BUTTON_SET_CANCEL, /* Y or B */
    /* The directions of the control pad or of the stick */
    BUTTON_SET_UP,
    BUTTON_SET_DOWN,
    BUTTON_SET_LEFT,
    BUTTON_SET_RIGHT,
    BUTTON_SET_SELECT, /* GameCube: Z */
    BUTTON_SET_R,
    BUTTON_SET_L
};

/* Whether the buttons are those of Japanese games. Always false in the GameCube releases. The PS2
 * release tests a byte (0x9C7DFA) here and in InitButtonSets, which selects one of two tables by
 * it: the Japanese one (0x7D4E00) has B in BUTTON_SET_DECIDE and A in BUTTON_SET_CANCEL, the other
 * one (0x7D4D80) is the same as the table of the GameCube releases. */
bool IsJapaneseButtonLayout();
/* The pad that IsButtonSetPressed recorded last for BUTTON_SET_DECIDE. */
int GetLastDecideButtonPad();
/* Whether a button of set is down on pad (GamePeripheral::IsHeld). For this function and the next
 * two, InitButtonSets must have run and pad must be 0 to 5: 4 and 5 are the pads of the two users
 * (GamePeripheral::m_userPads). */
bool IsButtonSetHeld(ButtonSet set, u32 pad);
/* Whether a button of set went down on pad in this frame, or a direction of set has been held for
 * at least 13 frames (GamePeripheral::IsPressedOrRepeated). */
bool IsButtonSetRepeated(ButtonSet set, u32 pad);
/* Whether a button of set went down on pad in this frame (GamePeripheral::IsPressed). For
 * BUTTON_SET_DECIDE it then records a pad for GetLastDecideButtonPad. In the USA versions (GUPE8P
 * and SLUS-21261) the last of pads 0 and 1 on which the button went down; in the others pad, or for
 * pads 4 and 5 the user's pad that they copy, when that is below 3; otherwise the first of pads 0
 * and 1 that is neither user's and on which the button went down. If there is none, the recorded
 * pad stays. */
bool IsButtonSetPressed(ButtonSet set, int pad);
/* Selects the table of the button sets. GameSystem calls it at start-up, before any test. */
void InitButtonSets();

#endif
