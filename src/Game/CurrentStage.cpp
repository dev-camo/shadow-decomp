/* The functions of CurrentStage and FrameTime, both declared in Game/GameState.h (file name from
 * the first class). The file spans the code between ResultTask and NpcNameDisplay; that FrameTime's
 * function belongs to it rests only on its address. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/GameState.h"
#include "Game/UnkObject_800B74B4.h"

void FrameTime::Update(int count, float time) {
    field_0x0 = count;
    if (field_0x0 < 1) {
        field_0x0 = 1;
    }
    field_0x1C = time * field_0x10;
    field_0x20 = time * field_0x18;
    field_0xC = time * field_0x10;
    field_0x14 = time * field_0x18;
}

bool CurrentStage::IsTimeSlowed() const {
    return field_0x21 || field_0x23;
}

void CurrentStage::SetChaosControlActive(bool value) {
    field_0x21 = value;
}

bool CurrentStage::IsCameraDemoActive() const {
    return field_0x22;
}

void CurrentStage::SetCameraDemoActive(bool value) {
    field_0x22 = value;
}

bool CurrentStage::IsSlowMotionActive() const {
    return field_0x23;
}

void CurrentStage::SetSlowMotionActive(bool value) {
    field_0x23 = value;
}

bool CurrentStage::SetStopped(bool set) {
    if (set && !field_0x20) {
        field_0x20 = 1;
        return true;
    }
    if (!set && field_0x20) {
        field_0x20 = 0;
        return true;
    }
    return false;
}

bool CurrentStage::SetStage(int number) {
    field_0x0 = number;
    field_0x4 = UnkObject_800B74B4::Instance()->FindIndex(field_0x0);

    const UnkRecord_80176C3C *stage = UnkObject_800B74B4::Instance()->GetRecord(field_0x4);

    if (stage == 0) {
        Reset();
        return false;
    }

    field_0x9 = stage->field_0x8 & 0x1;
    field_0xA = (stage->field_0x8 >> 2) & 0x1;
    field_0xB = (stage->field_0x8 >> 3) & 0x1;
    field_0xC = (stage->field_0x8 >> 5) & 0x1;
    field_0x8 = field_0x9;
    field_0x21 = false;
    field_0x23 = false;
    field_0xD = 0;
    field_0x18 = 0;
    field_0x19 = 0;
    return true;
}

void CurrentStage::Reset() {
    field_0x0 = -1;
    field_0x4 = -1;
    if (field_0x20) {
        field_0x20 = 0;
    }
}
