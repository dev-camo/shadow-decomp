#ifndef GAME_COMMON_ATTACKRESULT_H
#define GAME_COMMON_ATTACKRESULT_H

/* What an object answers to an attack: its damage callback stores the value in
 * AttackCallbackParam::m_result, and the attacker's callback after the hit reads it there. The
 * names are inferred. The original has an enumeration here too: the value is a word in the GameCube
 * releases (USA (GUPE8P) 0x800F382C, CaptureCage::OnDamage) and a single byte in the PS2 release
 * (SLUS-21261, 0x335508), as the enumerations of the two compilers are. */
enum AttackResult {
    /* No damage callback has answered. */
    ATTACK_RESULT_NONE = 0,
    /* The attack hits. That says nothing about the health: enemies give this answer to a deadly hit
     * too, and the player to one without damage. */
    ATTACK_RESULT_DAMAGED = 1,
    /* The attack destroys the object. */
    ATTACK_RESULT_DESTROYED = 3,
    /* The object fends the attack off, mostly without taking damage. */
    ATTACK_RESULT_BLOCKED = 5,
    /* The attack does not concern the object. Bullets fly on, except the laser, which stops at
     * every hit (BulletLaser.cpp). */
    ATTACK_RESULT_IGNORED = 8,

    /* The bit that the three results of a hit have in common. */
    ATTACK_RESULT_FLAG_HIT = 0x1
};

#endif
