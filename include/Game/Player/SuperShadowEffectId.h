#ifndef GAME_PLAYER_SUPERSHADOWEFFECTID_H
#define GAME_PLAYER_SUPERSHADOWEFFECTID_H

/* The effects of common/SShadowEffect.one (EFFECT_LAUNCHER_SUPER_SHADOW) that the Chaos Spear, CS
 * in the names, asks for by number. The numbers and names are those of the records in the file's
 * .EFD entry, and the names are formed like those in CommonEffectId.h. That they were an
 * enumeration is inferred. */
enum SuperShadowEffectId {
    SUPER_SHADOW_EFFECT_CSSHOOT = 0x0,
    SUPER_SHADOW_EFFECT_CHAOS_SPEAR = 0x3,
    SUPER_SHADOW_EFFECT_CSCHARGE = 0x9,
    SUPER_SHADOW_EFFECT_CHAOS_SPEAR_MAX = 0xA,
    SUPER_SHADOW_EFFECT_CSSHOOT_MAX = 0xF,
    SUPER_SHADOW_EFFECT_CSHIT_MAX = 0x13,
    SUPER_SHADOW_EFFECT_CSHIT = 0x2AB
};

#endif
