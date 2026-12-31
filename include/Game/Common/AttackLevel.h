#ifndef GAME_COMMON_ATTACKLEVEL_H
#define GAME_COMMON_ATTACKLEVEL_H

/* Attack strength and defense use the same scale. A hit requires strength above the other object's
 * defense. Both levels are words on GameCube and bytes in the PS2 release (SLUS-21261, stores at
 * 0x2ED070 and 0x2EACC8, comparisons at 0x370090 and 0x3701D0). The enum and names are inferred.
 * The examples come from the objects that use each level. */
enum AttackLevel {
    ATTACK_LEVEL_0 = 0, /* The player's normal defense. Strength 0 cannot hit. */
    ATTACK_LEVEL_1 = 1, /* Contact damage and the usual enemy defense. */
    ATTACK_LEVEL_2 = 2, /* The player's defense while attacking. */
    ATTACK_LEVEL_3 = 3, /* The player's own attacks and stick, and vehicle collisions. */
    ATTACK_LEVEL_4 = 4, /* Enemy and gadget attacks. Fireballs and meteors use it for defense. */
    ATTACK_LEVEL_5 = 5, /* Bullets and the torch. */
    ATTACK_LEVEL_6 = 6  /* No attack beats this defense. */
};

#endif
