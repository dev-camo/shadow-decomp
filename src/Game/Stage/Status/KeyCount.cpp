/* The functions of KeyCount (file name from the class; StageStatus.h says why each part has a file
 * of its own). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Stage/Status/KeyCount.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/Common/SecretKey.h"

void KeyCount::Reset() {
    m_changeFrame = g_gameState.clock.stageFrameCount;
    if (g_gameState.currentStage.isBoss) {
        SecretKey::LoadKeys();
    }
}

void KeyCount::MarkChanged() {
    m_changeFrame = g_gameState.clock.stageFrameCount;
}

u32 KeyCount::Get() const {
    if (g_gameState.currentStage.isBoss) {
        return 0;
    }
    return SecretKey::GetKeyCount();
}

u32 KeyCount::GetChangeFrame() const {
    return m_changeFrame;
}
