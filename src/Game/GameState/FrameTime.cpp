/* FrameTime's Update (file name from the class). That it has a file of its own is inferred: here it
 * stands behind the functions of CurrentStage, but in the North American Xbox release (0x258340)
 * those of three other classes stand between them. */
#include "Game/GameState/FrameTime.h"

void FrameTime::Update(int count, float time) {
    frameCount = count;
    if (frameCount < 1) {
        frameCount = 1;
    }
    playFrameTime = time * play.scale;
    characterFrameTime = time * character.scale;
    play.time = time * play.scale;
    character.time = time * character.scale;
}
