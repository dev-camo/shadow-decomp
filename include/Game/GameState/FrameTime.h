#ifndef GAME_GAMESTATE_FRAMETIME_H
#define GAME_GAMESTATE_FRAMETIME_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A time and the factor that it was multiplied by. The pair is inferred from the users of
 * CharInfo::m_frameTime, which points at one of the two pairs of FrameTime: they read the time at
 * 0x0 and the scale at 0x4 (names inferred). */
struct ScaledTime {
    /* 0x0 */ float time; /* in seconds, already multiplied by scale */
    /* 0x4 */ float scale;
};
CHECK_SIZEOF(ScaledTime, 0x8);

/* The length of the frames, at 0xC of g_gameState (name inferred): UpdateFrameTime calls Update
 * once a frame. GameState::Init sets it up with Init; maxFrameCount is the last member that Init
 * writes, so the size is 0x2C. */
struct FrameTime {
    /* The names of the three inline members are inferred. GameState::Init calls this Init (USA
     * (GUPE8P) 0x800CBBD0), as GC/2.7 does when a function contains a call that could be expanded
     * as well. The PS2 release (SLUS-21261) has copies of the other two, ResetTimeScales at
     * 0x400490 and SetMaxFrameCount at 0x400480. */

    /* Sets the wait to one frame period with noFrameWait clear, the scales to 1.0f and the limit to
     * 3 frame periods. */
    void Init() {
        frameInterval = 1;
        noFrameWait = false;
        ResetTimeScales();
        SetMaxFrameCount(3);
    }
    void ResetTimeScales() {
        characterTimeScale = 1.0f;
        play.scale = 1.0f;
        character.scale = 1.0f;
    }
    void SetMaxFrameCount(s32 count) {
        maxFrameCount = count;
    }

    /* Stores count, raised to at least 1, in frameCount, and time, multiplied by the two scales, in
     * the lengths of the frame. UpdateFrameTime passes the number of frame periods and the frame
     * time in seconds. */
    void Update(int count, float time);

    /* The names of the members are inferred. */

    /* The number of frame periods that the last frame took, at least 1. Its readers limit it to
     * maxFrameCount. */
    /* 0x00 */ s32 frameCount;
    /* UpdateFrameTime waits until this many frame periods have passed since the previous frame: 1,
     * 2 during an event (TPjsEventActionManager) and 0 before a reset (HandleResetButton). */
    /* 0x04 */ s32 frameInterval;
    /* UpdateFrameTime does not wait. NowLoading and TMovieManager set it. */
    /* 0x08 */ bool noFrameWait;
    /* The length of the frame for the play. The scale is 0 while a stage action such as an event or
     * a restart interrupts the play, otherwise 1. */
    /* 0x0C */ ScaledTime play;
    /* The length of the frame for the characters. The scale is below 1 during the slow motion (the
     * Slow task of Player::Effect), otherwise 1. CharInfo's constructor points every character at
     * this pair, and the bosses, some vehicles and the clock use it too; Shadow, whom the slow
     * motion does not slow down, is pointed at play by PlayerShadow's constructor. */
    /* 0x14 */ ScaledTime character;
    /* The same value as play.time. Coaster, ElecRollHexa, ElecSearchLight and a mode of
     * BlackBull0412 read it; why it is there twice is not known. */
    /* 0x1C */ float playFrameTime;
    /* The same value as character.time. Nothing reads it. */
    /* 0x20 */ float characterFrameTime;
    /* The same value as character.scale. Nothing reads it. */
    /* 0x24 */ float characterTimeScale;
    /* The most frame periods that one frame may count for: 3, and 60 while a
     * TPjsEventActionManager exists. */
    /* 0x28 */ s32 maxFrameCount;
};
CHECK_SIZEOF(FrameTime, 0x2C);

#endif
