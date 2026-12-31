#ifndef GAME_COMMON_CHARACTERTABLE_H
#define GAME_COMMON_CHARACTERTABLE_H

#include "Game/Mission/MissionType.h"
#include "Game/Common/CharacterId.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* What tells the characters apart, 0x2C bytes (struct name inferred): a record of g_characterTable,
 * which CharacterTable.cpp defines (file name inferred). Except for the mission, player and
 * NPC files read it; the names of the members are inferred from them. In the PS2 release
 * (SLUS-21261), the records keep the same 0x2C-byte layout with a 4-byte mission word. */
struct CharacterRecord {
    /* The mission that the character belongs to. */
    /* 0x00 */ Mission::Type::Id mission;
    /* The largest acceleration on the ground is 15000 times this (Player::Behavior::Ground). */
    /* 0x04 */ float accelScale;
    /* 0x08 */ bool hasHomingAttack;
    /* 0x09 */ bool hasJumpDash;
    /* The character goes on attacking while it falls after a jump (Player::Behavior::Fall). */
    /* 0x0A */ bool attacksWhileFalling;
    /* 0x0B */ u8 field_0xB; /* 0 in all twenty records */
    /* How an NPC that flies follows a player (m_radius, m_height and m_sideDistance of NpcFlyType
     * in NpcControlFlyType.cpp). They are 0 for the characters that do not fly. */
    /* 0x0C */ float flyRadius;
    /* 0x10 */ float flyHeight;
    /* 0x14 */ float flySideDistance;
    /* The effect of the spinning ball (Player::Behavior::Jump). */
    /* 0x18 */ s32 jumpEffectId;
    /* The effect of a belt (Player::Effect::StartBelt) and of the attack while falling, and the
     * belt's colour. */
    /* 0x1C */ s32 beltEffectId;
    /* 0x20 */ s32 beltRed;
    /* 0x24 */ s32 beltGreen;
    /* 0x28 */ s32 beltBlue;
};
CHECK_SIZEOF(CharacterRecord, 0x2C);
CHECK_OFFSETOF(CharacterRecord, flyRadius, 0xC);
CHECK_OFFSETOF(CharacterRecord, beltEffectId, 0x1C);

/* The character table, indexed by the character (twenty records, in the order of the names that
 * GetCharacterName returns; variable name inferred). */
extern const CharacterRecord g_characterTable[20];

/* Lookups in the character tables (names inferred; behaviour from their bodies). In the North
 * American Xbox release, both are free cdecl functions (0x91B60 and 0x91B30, where the name lookup
 * tests kind < 20 and passes a message to the retail ret stub at 0xE53B0). The SET_CHARACTOR
 * gadget uses them with its "Characotr" parameter. */

/* Returns the character's mission from the table, except that it returns Mission::Type::Hero for
 * CHARACTER_EGG_MONITOR while g_gameState.currentStage.stageNumber is 402. The gadget looks the
 * mission up with the result (MissionManager::GetMission). */
Mission::Type::Id GetCharacterMission(int character);
/* Returns the name of character kind ("---" for 0, then "Sonic", "Tails", "Knuckles" and so on),
 * without a range check on GameCube: kind must be 0 to 19. */
const char *GetCharacterName(int kind);

#endif
