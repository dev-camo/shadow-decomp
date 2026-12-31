/* The functions of CurrentStage (file name from the class). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/GameState/CurrentStage.h"
#include "Game/Stage/StageInfoTable.h"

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
    stageNumber = number;
    stage = StageInfoTable::Instance()->FindStage(stageNumber);

    const StageInfo *record = StageInfoTable::Instance()->GetRecord(stage);

    if (!record) {
        Reset();
        return false;
    }

    isBoss = (record->flags & StageInfo::FLAG_BOSS) != 0;
    isTwoPlayer = (record->flags & StageInfo::FLAG_TWO_PLAYER) != 0;
    isLastBoss = (record->flags & StageInfo::FLAG_LAST_BOSS) != 0;
    isEvent = (record->flags & StageInfo::FLAG_EVENT) != 0;
    chaosControlSlowsTime = isBoss;
    isChaosControlActive = false;
    isSlowMotionActive = false;
    isDeathDisabled = false;
    isStartEventPending = false;
    goalTouched = false;
    return true;
}

void CurrentStage::Reset() {
    stageNumber = -1;
    stage = Stage::None;
    SetStopped(false);
}
