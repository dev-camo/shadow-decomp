#ifndef GAME_ADVERTISE_MENUINPUT_H
#define GAME_ADVERTISE_MENUINPUT_H

#include <dolphin/types.h>

/* The buttons of the menus, passed to IsMenuButtonPressed and IsMenuButtonRepeated (names inferred
 * from the callers in the AdvReal phases and from the button sets, PadButtonSet.h).
 * MenuInput.cpp takes the set for each from a table, without a range check. An enumeration in the
 * original too: the PS2 release (SLUS-21261) narrows the word to a byte before it reads the table
 * (0x598E6C), as for its other enumerations. pad must be 0 to 5: 4 and 5 are the pads of the two
 * users (GamePeripheral::m_userPads). */
enum MenuButton {
    MENU_BUTTON_START,
    MENU_BUTTON_DECIDE,
    MENU_BUTTON_CANCEL,
    MENU_BUTTON_UP,
    MENU_BUTTON_DOWN,
    MENU_BUTTON_LEFT,
    MENU_BUTTON_RIGHT,
    MENU_BUTTON_SELECT,
    MENU_BUTTON_R,
    MENU_BUTTON_L
};

/* Whether the menus use the buttons of Japanese games (IsJapaneseButtonLayout, always false in the
 * GameCube releases). The phases of the menu choose their button icons by it. */
bool UsesJapaneseButtons();
/* The pad on which a button of BUTTON_SET_DECIDE was pressed last (GetLastDecideButtonPad). */
int GetLastDecidePad();
/* Whether button is pressed or repeating on pad; returns false while a save message is open
 * (SaveMessageManager::IsHidden is false). */
bool IsMenuButtonRepeated(MenuButton button, u32 pad);
/* Whether button was pressed on pad in this frame; returns false while a save message is open
 * (SaveMessageManager::IsHidden is false). */
bool IsMenuButtonPressed(MenuButton button, u32 pad);

#endif
