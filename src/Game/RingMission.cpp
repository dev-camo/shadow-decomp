/* Mission::RingMission (class name from RTTI): a count mission whose fn_8016AA98, when
 * StageStatus::GetPlayer(0) does not return null, passes player 0's rings to the virtual SetCount
 * with 0 (in a CountMission, which 0 selects the counter at 0x18; see Mission.h). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/RingMission.h"
#include "Game/StageStatus.h"

namespace Mission {

RingMission::RingMission(int id, int index, int arg2, int arg3)
    : Mission(id, index), CountMission(id, index, arg2, 0, arg3, 0) {}

RingMission::~RingMission() {}

void RingMission::fn_8016AA98() {
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(0);
    if (playerStatus != 0) {
        SetCount(playerStatus->m_rings.Get(), 0);
    }
}

int RingMission::fn_8016AF38() {
    return MISSION_KIND_RING;
}

} // namespace Mission
