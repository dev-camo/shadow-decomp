/* Mission::RingMission (class name from RTTI): a mission that counts the rings of player 0. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Mission/RingMission.h"
#include "Game/Stage/Status/StageStatus.h"

namespace Mission {

RingMission::RingMission(int id, Type::Id type, int maxCount, int startCount)
    : Mission(id, type), CountMission(id, type, maxCount, 0, startCount, 0) {}

RingMission::~RingMission() {}

void RingMission::OnUpdate(float dt) {
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(0);
    if (playerStatus) {
        SetCount(playerStatus->m_rings.Get(), Counter::Success);
    }
}

int RingMission::GetKind() {
    return Kind::Ring;
}

} // namespace Mission
