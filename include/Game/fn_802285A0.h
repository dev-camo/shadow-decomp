#ifndef GAME_FN_802285A0_H
#define GAME_FN_802285A0_H

#include "Game/UnkCharacterId.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* A 0x2C-byte record of the character table at 0x804F1834 (placeholder name), defined in
 * Game/fn_802285A0.cpp. The users read: the mission at 0x0 (fn_802285A0), the byte at 0xA that
 * Player::Behavior::Fall tests, the three floats at 0xC that NpcControlFlyType's constructor
 * copies, and the belt's effect id at 0x1C and the three components of its colour at 0x20
 * (Game/PlayerEffect.cpp). The other fields are typed from the table's values only (meanings
 * unknown). */
struct UnkCharacterRecord_804F1834 {
    /* The MissionType of the mission that the character belongs to, or -1 (name inferred). */
    /* 0x00 */ s32 mission;
    /* 1.0f for ten characters, 0.0f to 0.9f for the other ten. */
    /* 0x04 */ float field_0x4;
    /* The character has the homing attack (Player::Behavior::HomingAttack::CanInitialize). */
    /* 0x08 */ bool field_0x8;
    /* The character can dash in the air (Player::Behavior::JumpDash::CanInitialize). */
    /* 0x09 */ bool field_0x9;
    /* The character goes on attacking while it falls after a jump, with the effect field_0x1C
     * (Player::Behavior::Fall::StartAttack). */
    /* 0x0A */ u8 field_0xA;
    /* Always 0 across all twenty records (together with field_0x8..0xA, four 0/1 bytes). */
    /* 0x0B */ u8 field_0xB;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* Always field_0x1C minus 1. */
    /* 0x18 */ s32 field_0x18;
    /* 0x1C */ s32 field_0x1C;
    /* 0x20 */ s32 field_0x20;
    /* 0x24 */ s32 field_0x24;
    /* 0x28 */ s32 field_0x28;
};
CHECK_SIZEOF(UnkCharacterRecord_804F1834, 0x2C);
CHECK_OFFSETOF(UnkCharacterRecord_804F1834, field_0xC, 0xC);
CHECK_OFFSETOF(UnkCharacterRecord_804F1834, field_0x1C, 0x1C);

/* The character table, indexed by the character (twenty records, in the order of the names that
 * fn_802285D4 returns). */
extern const UnkCharacterRecord_804F1834 lbl_804F1834[20];

/* Lookups in the character tables (original names unknown; behaviour inferred from their bodies).
 * The SET_CHARACTOR gadget uses them with its "Characotr" parameter. */
extern "C" {
/* Returns the character's mission from the table, except that it returns MISSION_HERO for
 * CHARACTER_EGG_MONITOR while g_gameState.currentStage.stageId is 0x192. The gadget looks the
 * mission up with the result (fn_800740E4). */
int fn_802285A0(int character);
/* Returns the name of character index ("---" for 0, then "Sonic", "Tails", "Knuckles" and so on),
 * without a range check: index must be 0 to 19. */
const char *fn_802285D4(int index);
}

#endif
