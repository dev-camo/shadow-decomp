/* Game/fn_801D3838.cpp (named after its first function; the original file name is unknown): starts
 * and ends the "sng_jin_" jingles. It is a file of its own: in the PS2 release (SLUS-21261) the two
 * functions (0x482980 and 0x482A10) stand far from ActStageController's (0x302150 to 0x302520), and
 * fn_801D3838 calls the small fn_801D3950, which the compiler would expand within one file. In the
 * North American Xbox release a copy of the constant 0.0001f, which that release repeats for each
 * source file, stands between the names of the jingles and the string "ActStageController"
 * (0x4728A8). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/fn_801D3838.h"
#include "Game/ActStageController.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkSoundManager_80053164.h"

/* The jingles by index, each with a "_j" and an "_e" file name; the last three have one file for
 * both (name inferred). */
static const char *s_jingleFiles[6][2] = {
    {"sng_jin_cblast_j.adx", "sng_jin_cblast_e.adx"},
    {"sng_jin_cctrl_j.adx", "sng_jin_cctrl_e.adx"},
    {"sng_jin_ccslow_j.adx", "sng_jin_ccslow_e.adx"},
    {"sng_jin_awakedark.adx", "sng_jin_awakedark.adx"},
    {"sng_jin_awakehero.adx", "sng_jin_awakehero.adx"},
    {"sng_jin_invincible.adx", "sng_jin_invincible.adx"},
};

extern "C" {

void fn_801D3888(int index) {
    if (index < 0 || index >= 6) {
        return;
    }

    const char *file;
    if (lbl_8057D6A0.field_0x38.area == AREA_JP) {
        file = s_jingleFiles[index][0];
    } else {
        file = s_jingleFiles[index][1];
    }
    if (index == 3 || index == 4) {
        fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(), file);
    } else {
        fn_801D5138(UnkSoundManagerSingleton_80053164::Instance(), file);
    }
}

void fn_801D3838(int index) {
    if (index < 0 || index >= 6) {
        return;
    }

    if (index == 3 || index == 4) {
        fn_801D3950();
    } else {
        fn_801D5118(UnkSoundManagerSingleton_80053164::Instance());
    }
}
}
