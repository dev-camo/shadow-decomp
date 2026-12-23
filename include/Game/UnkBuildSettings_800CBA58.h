#ifndef GAME_UNKBUILDSETTINGS_800CBA58_H
#define GAME_UNKBUILDSETTINGS_800CBA58_H

#include "layout_check.h"

/* The values of the ROM, REGION and AREA keys of the default parameter file, as TGameDefaultParam's
 * handlers set them (enumerator names after the strings that the handlers compare; type names
 * inferred). The original has enums here: the PS2 release (SLUS-21261), whose enums take only as
 * many bytes as their values need, keeps each of the three in a byte (fn_800CBA58 is 0x40D920
 * there). */
enum UnkRomKind {
    ROM_DEVELOP,
    ROM_TEST,
    ROM_1ST,
    ROM_E3_MEDIA,
    ROM_E3_TITLE,
    ROM_TGS,
    ROM_ALPHA,
    ROM_BETA,
    ROM_FINAL
};

enum UnkRegion { REGION_NTSC, REGION_PAL60, REGION_PAL50 };

enum UnkArea { AREA_JP, AREA_US, AREA_EU };

/* The build settings at 0x38 of lbl_8057D6A0 (placeholder name): fn_800CBA58 copies the first
 * three words of TGameDefaultParam into them (member names from the keys). */
struct UnkBuildSettings_800CBA58 {
    /* Advertise creates its AdvReal::AdvFolder task only for ALPHA, BETA and FINAL. */
    /* 0x0 */ UnkRomKind rom;
    /* 0x4 */ UnkRegion region;
    /* JP selects the Japanese voice and jingle files, logos and memory card texts, US and EU the
     * other ones. Only the memory card's game code is different for all three. */
    /* 0x8 */ UnkArea area;
};
CHECK_SIZEOF(UnkBuildSettings_800CBA58, 0xC);

#endif
