/* StageStaffroll (file name inferred from the class name). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/StageManager.h"
#include "Game/Advertise/AdvRealStaffRoll.h"
#include "Game/Common/NowLoading.h"
#include "Game/System/Fade.h"

using SonicteamUSA::System::Fade::FadeManager;

StageStaffroll::StageStaffroll(int arg0, int arg1) : StageBase::Base(StageBase::Kind::Staffroll) {
    NowLoading::Hide();
    FadeIn(TRUE, 0.0f);
    AdvReal::StaffRoll::StaffRollTask::Create(arg0, arg1);
}

StageStaffroll::~StageStaffroll() {}

StageBase::EndMode::Id StageStaffroll::Update() {
    if (AdvReal::StaffRoll::StaffRollTask::IsFinished() != 0) {
        FadeOut(FALSE, TRUE, 1.0f);
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            return StageBase::EndMode::Staffroll;
        }
    }
    return StageBase::EndMode::Running;
}
