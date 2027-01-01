#ifndef GAME_COMMON_CHARACTERID_H
#define GAME_COMMON_CHARACTERID_H

/* The characters, in the order of the names that GetCharacterName returns; the enumerators follow
 * those names (file, type and enumerator names inferred). In
 * Player::Behavior::HomingAttack::CanInitialize (USA (GUPE8P) 0x80086510, Japan (GUPJ8P)
 * 0x80086618, PAL (GUPP8P) 0x80086654), indexing g_characterTable by PlayerObject::GetCharacter
 * puts the player pointer in r4 and the table address in r3; GC/2.7 assigns those registers when
 * GetCharacter returns an enum, whereas changing only its return type to int swaps r3 and r4 (the
 * load order is unchanged, and casting from an integer field also matches this lookup). In the PS2
 * release (SLUS-21261) PlayerBase's constructor stores its argument of this type as a word
 * (0x48A488), although enums take one byte there when their values allow it. */
enum CharacterId {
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
    CHARACTER_2P_CANNON_GREEN,

    /* Matching workaround: makes the enumeration a word on the PS2, as in the release (see above).
     * The enumerator is inferred; a pragma would do the same. Revisit if a release shows which. */
    CHARACTER_FORCE_INT = 0x7FFFFFFF
};

#endif
