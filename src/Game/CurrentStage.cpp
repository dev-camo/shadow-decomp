/* The functions of CurrentStage and FrameTime, both declared in Game/GameState.h (file name from
 * the first class). The file spans the code between ResultTask and NpcNameDisplay; that FrameTime's
 * function belongs to it rests only on its address. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/GameState.h"
#include "Game/UnkObject_800B74B4.h"

void FrameTime::Update(int count, float time) {
    frameCount = count;
    if (frameCount < 1) {
        frameCount = 1;
    }
    field_0x1C = time * playTimeScale;
    field_0x20 = time * characterTimeScale;
    playFrameTime = time * playTimeScale;
    characterFrameTime = time * characterTimeScale;
}

bool CurrentStage::IsTimeSlowed() const {
    return isChaosControlActive || isSlowMotionActive;
}

void CurrentStage::SetChaosControlActive(bool value) {
    isChaosControlActive = value;
}

bool CurrentStage::IsCameraDemoActive() const {
    return isCameraDemoActive;
}

void CurrentStage::SetCameraDemoActive(bool value) {
    isCameraDemoActive = value;
}

bool CurrentStage::IsSlowMotionActive() const {
    return isSlowMotionActive;
}

void CurrentStage::SetSlowMotionActive(bool value) {
    isSlowMotionActive = value;
}

bool CurrentStage::SetStopped(bool set) {
    if (set && !isPlayStopped) {
        isPlayStopped = true;
        return true;
    }
    if (!set && isPlayStopped) {
        isPlayStopped = false;
        return true;
    }
    return false;
}

bool CurrentStage::SetStage(int number) {
    stageId = number;
    stageIndex = UnkObject_800B74B4::Instance()->FindIndex(stageId);

    const UnkRecord_80176C3C *stage = UnkObject_800B74B4::Instance()->GetRecord(stageIndex);

    if (stage == 0) {
        Reset();
        return false;
    }

    isBoss = (stage->field_0x8 & 0x1) != 0;
    isTwoPlayer = (stage->field_0x8 & 0x4) != 0;
    isLastBoss = (stage->field_0x8 & 0x8) != 0;
    isEvent = (stage->field_0x8 & 0x20) != 0;
    chaosControlSlowsTime = isBoss;
    isChaosControlActive = false;
    isSlowMotionActive = false;
    isDeathDisabled = false;
    isStartEventPending = false;
    goalTouched = false;
    return true;
}

void CurrentStage::Reset() {
    stageId = -1;
    stageIndex = -1;
    if (isPlayStopped) {
        isPlayStopped = false;
    }
}
