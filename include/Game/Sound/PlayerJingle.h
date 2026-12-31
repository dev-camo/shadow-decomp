#ifndef GAME_SOUND_PLAYERJINGLE_H
#define GAME_SOUND_PLAYERJINGLE_H

/* The player's jingles, named after their "sng_jin_" ADX files. In the PS2 release (SLUS-21261) the
 * functions below and the table of the awakenings (PlayerEffect.cpp) take a jingle as one byte
 * (0x482984, 0x482A14, 0x3A7388), which its compiler does with enumerations. The names of the
 * functions are inferred. */
enum PlayerJingle {
    PLAYER_JINGLE_CHAOS_BLAST,        /* cblast */
    PLAYER_JINGLE_CHAOS_CONTROL,      /* cctrl */
    PLAYER_JINGLE_CHAOS_CONTROL_SLOW, /* ccslow */
    PLAYER_JINGLE_AWAKE_DARK,         /* awakedark */
    PLAYER_JINGLE_AWAKE_HERO,         /* awakehero */
    PLAYER_JINGLE_INVINCIBLE,         /* invincible */
    PLAYER_JINGLE_COUNT
};

/* Plays jingle: its "_j" file in the JP area, otherwise its "_e" one. The two of the awakenings
 * take the place of the stage's song (AudioManager::PlayBGM), the others play in a task of their
 * own while the song is faded out (AudioManager::PlayJingle; see IsndADX). Does nothing for a value
 * that is no jingle. */
void PlayPlayerJingle(PlayerJingle jingle);
/* Ends jingle. For the two of the awakenings it calls RestartStageBGM, so that the stage's song
 * starts again; for the others it calls AudioManager::StopJingle, which does not take the jingle.
 * Does nothing for a value that is no jingle. */
void StopPlayerJingle(PlayerJingle jingle);

#endif
