#ifndef GAME_FN_802285A0_H
#define GAME_FN_802285A0_H

#include "Game/UnkCharacterId.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* What tells the characters apart, 0x2C bytes (placeholder name): a record of the table at
 * 0x804F1834, which Game/fn_802285A0.cpp defines. Except for the mission, only the files of the
 * player's module read it; the names of the members are inferred from them. */
struct UnkCharacterRecord_804F1834 {
    /* The MissionType of the mission that the character belongs to, or -1. */
    /* 0x00 */ s32 mission;
    /* The largest acceleration on the ground is 15000 times this (Player::Behavior::Ground). */
    /* 0x04 */ float accelScale;
    /* 0x08 */ bool hasHomingAttack;
    /* 0x09 */ bool hasJumpDash;
    /* The character goes on attacking while it falls after a jump (Player::Behavior::Fall). */
    /* 0x0A */ bool attacksWhileFalling;
    /* 0x0B */ u8 field_0xB; /* 0 in all twenty records */
    /* How an NPC that flies follows a player (m_radius, m_height and m_sideDistance of NpcFlyType
     * in Game/NpcControlFlyType.cpp). They are 0 for the characters that do not fly. */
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
CHECK_SIZEOF(UnkCharacterRecord_804F1834, 0x2C);
CHECK_OFFSETOF(UnkCharacterRecord_804F1834, flyRadius, 0xC);
CHECK_OFFSETOF(UnkCharacterRecord_804F1834, beltEffectId, 0x1C);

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
