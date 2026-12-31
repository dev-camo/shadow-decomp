#ifndef GAME_EFFECT_EFFECTLAUNCHERINDEX_H
#define GAME_EFFECT_EFFECTLAUNCHERINDEX_H

/* The effect launchers of EffectLauncher.h. The names are inferred from the effect file that
 * each launcher loads. In the PS2 release (SLUS-21261) the value takes one byte, as an enumeration
 * does there: the functions mask it (0x3F1D70 is LaunchEffectAtDirection), and the tables that hold
 * it are read by byte (at 0x62FE64 the one in PjsEventActionEffect.cpp). */
enum EffectLauncherIndex {
    EFFECT_LAUNCHER_COMMON,       /* common/CommonEffect.one */
    EFFECT_LAUNCHER_DIABLON,      /* enemy/boss/diabloneffect.one */
    EFFECT_LAUNCHER_SUPER_SHADOW, /* common/SShadowEffect.one */
    EFFECT_LAUNCHER_BOSS,         /* the file of the current boss stage */
    EFFECT_LAUNCHER_COUNT
};

#endif
