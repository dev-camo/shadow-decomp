#ifndef GAME_UNKCHARACTERID_H
#define GAME_UNKCHARACTERID_H

/* The characters, in the order of the names that GetCharacterName returns; the enumerators follow
 * those names (type and enumerator names inferred). The original has an enum here: the functions
 * that index g_characterTable by PlayerObject::GetCharacter load the character before the table's
 * address (Player::Behavior::HomingAttack::CanInitialize, for example), and GC/2.7 does that for an
 * enum index and not for an int. */
enum UnkCharacterId {
    CHARACTER_NONE, /* "---" */
    CHARACTER_SONIC,
    CHARACTER_TAILS,
    CHARACTER_KNUCKLES,
    CHARACTER_AMY,
    CHARACTER_ROUGE,
    CHARACTER_OMEGA,
    CHARACTER_VECTOR,
    CHARACTER_ESPIO,
    CHARACTER_MARIA,
    CHARACTER_CHARMY,
    CHARACTER_EGG_MONITOR,
    CHARACTER_DOOMS_EYE,
    CHARACTER_BOSS_SONIC,
    CHARACTER_SHADOW,
    CHARACTER_2P_YELLOW,
    CHARACTER_2P_GUN_PINK,
    CHARACTER_2P_GUN_BLUE,
    CHARACTER_2P_CANNON_ORANGE,
    CHARACTER_2P_CANNON_GREEN
};

#endif
