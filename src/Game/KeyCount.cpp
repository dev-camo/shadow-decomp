/* The functions of KeyCount (file name from the class; StageStatus.h says why each part has a file
 * of its own). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/KeyCount.h"
#include "Game/GameState.h"
#include "Game/SecretKey.h"
#include "Game/fn_8011BE9C.h"

void KeyCount::Reset() {
    m_changeFrame = g_gameState.clock.stageFrameCount;
    if (g_gameState.currentStage.isBoss) {
        fn_8011BE14();
    }
}

void KeyCount::MarkChanged() {
    m_changeFrame = g_gameState.clock.stageFrameCount;
}

u32 KeyCount::Get() const {
    if (g_gameState.currentStage.isBoss) {
        return 0;
    }
    return fn_8011BE9C();
}

u32 KeyCount::GetChangeFrame() const {
    return m_changeFrame;
}
