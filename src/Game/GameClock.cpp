/* The functions of GameClock, which is declared in Game/GameState.h (file name from the class). */
#include "Game/GameState.h"

/* Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

void GameClock::Init() {
    field_0x0 = 0;
    field_0x4 = 0;
    field_0x8 = 0;
    field_0xC = 0.0f;
    field_0x10 = 0.0f;
    field_0x14 = 0.0f;
    field_0x18 = 0.0f;
    field_0x1C = 0.0f;
}

void GameClock::Update(u8 paused) {
    field_0x0++;
    if (!paused) {
        field_0x4++;
        field_0x8++;
    }

    /* The global's frame time; field_0xC holds while play is stopped. */
    if (!g_gameState.field_0xA8.IsStopped()) {
        field_0xC += g_gameState.field_0xC.field_0x14;
    }
    field_0x10 += g_gameState.field_0xC.field_0x14;

    if (field_0x14 > 0.0f) {
        field_0x18 = field_0x14 - field_0xC;
        if (field_0x18 < 0.0f) {
            field_0x18 = 0.0f;
        }
    } else {
        field_0x18 = -1.0f;
    }
}

void GameClock::ResetStageTime() {
    field_0x8 = 0;
    field_0xC = 0.0f;
}

void GameClock::ClearTimeLimit() {
    field_0x14 = 0.0f;
    field_0x18 = 0.0f;
    field_0x1C = 0.0f;
}

void GameClock::SetTimeLimit(float duration) {
    field_0x14 = duration;
    field_0x18 = duration;
    field_0x1C = duration;
}

void GameClock::SaveRemainingTime() {
    field_0x1C = field_0x18;
}

void GameClock::RestoreRemainingTime() {
    field_0x14 = field_0xC + field_0x1C;
    field_0x18 = field_0x1C;
}
