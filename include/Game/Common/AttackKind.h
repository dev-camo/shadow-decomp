#ifndef GAME_COMMON_ATTACKKIND_H
#define GAME_COMMON_ATTACKKIND_H

/* What an attack is, as bits of CharaColliAttack::m_kindFlags. Damage callbacks test them to tell
 * what can hurt their object. The names are inferred from the attacks that have each bit. */
enum AttackKindFlag {
    /* What hits with its own body: the player's hands, feet and head, enemies, bosses, vehicles,
     * meteors, vines, electric walls. */
    ATTACK_KIND_BODY = 0x1,
    /* The player's attacks (Player::Attack::Kind). Sliding counts as a dash. */
    ATTACK_KIND_JUMP = 0x2,
    ATTACK_KIND_DASH = 0x4,
    ATTACK_KIND_HOMING_ATTACK = 0x8,
    ATTACK_KIND_CHAOS_BLAST = 0x10,
    /* AirSaucer and BirdBase, together with BODY. */
    ATTACK_KIND_VEHICLE = 0x20,
    /* The bullets of all weapons, the security laser, thrown objects and what bosses send out:
     * shots, shock waves, beams and debris. */
    ATTACK_KIND_BULLET = 0x40,
    /* The weapons to strike with (WeaponStickBase). */
    ATTACK_KIND_STICK = 0x80,
    /* ArkLaser and Diablon's beam, but also Diablon's bomb. */
    ATTACK_KIND_LASER = 0x100,
    /* The explosions of bombs and shells, the player's Chaos Control and barrier of heat, and the
     * shock wave of the Egg Mecha's iron ball. */
    ATTACK_KIND_EXPLOSION = 0x200,
    /* The torch, and the giant lantern together with BODY. It lights lanterns and candle sticks. */
    ATTACK_KIND_FIRE = 0x400,
    /* Homing bullets, together with BULLET. */
    ATTACK_KIND_HOMING_BULLET = 0x800
};

#endif
