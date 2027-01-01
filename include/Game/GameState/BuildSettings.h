#ifndef GAME_GAMESTATE_BUILDSETTINGS_H
#define GAME_GAMESTATE_BUILDSETTINGS_H

#include "layout_check.h"

/* The values of the ROM, REGION and AREA keys of the default parameter file, as TGameDefaultParam's
 * handlers set them (enumerator names after the strings that the handlers compare; type names and
 * ROM_UNKNOWN inferred). The original has enums here: the PS2 release (SLUS-21261), whose enums
 * take only as many bytes as their values need, keeps each of the three in a byte (Init is
 * 0x40D920 there), loading RomKind as signed (lb at 0x320154, 0x4FAE50, 0x5FE2AC and 0x5FE31C) and
 * SalesArea as unsigned (lbu at 0x64DC54). */
enum RomKind {
    ROM_UNKNOWN = -1,
    ROM_DEVELOP = 0,
    ROM_TEST,
    ROM_1ST,
    ROM_E3_MEDIA,
    ROM_E3_TITLE,
    ROM_TGS,
    ROM_ALPHA,
    ROM_BETA,
    ROM_FINAL
};

enum VideoRegion { REGION_NTSC, REGION_PAL60, REGION_PAL50 };

enum SalesArea { AREA_JP, AREA_US, AREA_EU };

/* The build settings at 0x38 of g_gameState (name inferred; member names from the keys). */
struct BuildSettings {
    /* Copies the values of the ROM, REGION and AREA keys from TGameDefaultParam (name inferred). */
    void Init();

    /* Advertise creates its AdvReal::AdvFolder task only for ALPHA, BETA and FINAL. */
    /* 0x0 */ RomKind rom;
    /* 0x4 */ VideoRegion region;
    /* JP selects the Japanese voice and jingle files, logos and memory card texts, US and EU the
     * other ones. Only the memory card's game code is different for all three. */
    /* 0x8 */ SalesArea area;
};
CHECK_SIZEOF_GC(BuildSettings, 0xC);

#endif
