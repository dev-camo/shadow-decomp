#ifndef GAME_MENUINPUT_H
#define GAME_MENUINPUT_H

#include <dolphin/types.h>

/* Menu button sets passed to IsMenuButtonPressed and IsMenuButtonRepeated (enum and function names
 * inferred from their callers across the AdvReal phases and the mask table in fn_803560C8.cpp).
 * The helpers in MenuInput.cpp map each value to itself without a range check, so callers must
 * pass 0 to 9 and pad 0 to 5. Pads 4 and 5 are the pads that UnkObject_80051734::field_0x11C
 * selects for the first and second players. */
enum MenuButton {
    MENU_BUTTON_START,
    MENU_BUTTON_DECIDE,
    MENU_BUTTON_CANCEL,
    MENU_BUTTON_UP,
    MENU_BUTTON_DOWN,
    MENU_BUTTON_LEFT,
    MENU_BUTTON_RIGHT,
    MENU_BUTTON_Z,
    MENU_BUTTON_R,
    MENU_BUTTON_L
};

/* Whether Japanese button assignments are active (returns IsJapaneseButtonLayout()). In the PS2
 * release (SLUS-21261), IsJapaneseButtonLayout tests a byte (0x9C7DFA) by which
 * InitButtonMaskTable chooses between two mask tables (0x7D4D80 and 0x7D4E00) that swap the decide
 * and cancel masks (0x1 and 0x2); the menu phases also use it to pick the Japanese button icons.
 * Always returns false on the GameCube. */
bool UsesJapaneseButtons();
/* Returns the last pad index recorded by IsButtonSetTriggered for set 1 (GetLastButtonSet1Pad();
 * left unchanged when the set-1 scan finds no eligible pad). */
int GetLastDecidePad();
/* Whether button is pressed or repeating on pad; returns false while a save message is open
 * (SaveMessageManager::IsHidden is false). */
bool IsMenuButtonRepeated(MenuButton button, u32 pad);
/* Whether button was pressed on pad in this frame; returns false while a save message is open
 * (SaveMessageManager::IsHidden is false). */
bool IsMenuButtonPressed(MenuButton button, u32 pad);

#endif
