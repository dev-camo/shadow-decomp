/* PlayerJingle.cpp (inferred; the original file name is unknown): starts and ends the player's
 * jingles. It is a file of its own: in the PS2 release (SLUS-21261) the two functions (0x482980 and
 * 0x482A10) stand far from ActStageController's (0x302150 to 0x302520), and StopPlayerJingle calls
 * the small RestartStageBGM, which the compiler would expand within one file. In the North American
 * Xbox release a copy of the constant 0.0001f, which that release repeats for each source file,
 * stands between the names of the jingles and the string "ActStageController" (0x4728A8).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Sound/PlayerJingle.h"
#include "Game/Sound/ActStageController.h"
#include "Game/GameState/GameState.h"
#include "Game/Sound/AudioManager.h"

/* The "_j" and the "_e" file of each PlayerJingle; the last three have one file for both (name
 * inferred). */
static const char *s_jingleFiles[PLAYER_JINGLE_COUNT][2] = {
    {"sng_jin_cblast_j.adx", "sng_jin_cblast_e.adx"},
    {"sng_jin_cctrl_j.adx", "sng_jin_cctrl_e.adx"},
    {"sng_jin_ccslow_j.adx", "sng_jin_ccslow_e.adx"},
    {"sng_jin_awakedark.adx", "sng_jin_awakedark.adx"},
    {"sng_jin_awakehero.adx", "sng_jin_awakehero.adx"},
    {"sng_jin_invincible.adx", "sng_jin_invincible.adx"},
};

void PlayPlayerJingle(PlayerJingle jingle) {
    if (!(0 <= jingle && jingle < PLAYER_JINGLE_COUNT)) {
        return;
    }

    const char *file;
    if (g_gameState.buildSettings.area == AREA_JP) {
        file = s_jingleFiles[jingle][0];
    } else {
        file = s_jingleFiles[jingle][1];
    }
    if (jingle == PLAYER_JINGLE_AWAKE_DARK || jingle == PLAYER_JINGLE_AWAKE_HERO) {
        AudioManager::Instance()->PlayBGM(file);
    } else {
        AudioManager::Instance()->PlayJingle(file);
    }
}

void StopPlayerJingle(PlayerJingle jingle) {
    if (!(0 <= jingle && jingle < PLAYER_JINGLE_COUNT)) {
        return;
    }

    if (jingle == PLAYER_JINGLE_AWAKE_DARK || jingle == PLAYER_JINGLE_AWAKE_HERO) {
        RestartStageBGM();
    } else {
        AudioManager::Instance()->StopJingle();
    }
}
