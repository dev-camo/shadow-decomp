/* StageStaffroll (file name inferred from the class name). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/StageManager.h"
#include "Game/AdvRealStaffRoll.h"
#include "Game/NowLoading.h"
#include "Game/UnkManager_80044254.h"

StageStaffroll::StageStaffroll(int arg0, int arg1) : StageBase::Base(StageBase::Kind::Staffroll) {
    NowLoading::Hide();
    fn_80173834(0.0f, 1);
    AdvReal::StaffRoll::StaffRollTask::Create(arg0, arg1);
}

StageStaffroll::~StageStaffroll() {}

StageBase::EndMode::Id StageStaffroll::Update() {
    if (AdvReal::StaffRoll::StaffRollTask::IsFinished() != 0) {
        fn_80173878(1.0f, 0, 1);
        if (fn_80044E10() == UnkManager_80044254::STATE_COVERED) {
            return StageBase::EndMode::Staffroll;
        }
    }
    return StageBase::EndMode::Running;
}
