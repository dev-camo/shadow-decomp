/* Mission::EnemyMission (class name from RTTI): a count mission whose fn_8016AA98 passes the value
 * fn_801A2140 of the Unk801A2AF4 instance returns for the word at 0x58 (the m_current entry it
 * indexes without a range check; valid indexes are 0 through 2) to the virtual fn_8016B220 with 0
 * (in a CountMission, which 0 selects the counter at 0x18; see Mission.h). File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/EnemyMission.h"
#include "Game/Singleton.h"
#include "Game/fn_801A1FA0.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace Mission {

EnemyMission::EnemyMission(int id, int index, int arg2, int arg3, int arg4)
    : Mission(id, index), CountMission(id, index, arg3, 0, arg4, 0), field_0x58(arg2) {}

EnemyMission::~EnemyMission() {}

void EnemyMission::fn_8016AA98() {
    fn_8016B220(
        Singleton<Unk801A2AF4, CreateStatic<Unk801A2AF4> >::Instance()->fn_801A2140(field_0x58), 0);
}

int EnemyMission::fn_8016AF38() {
    return MISSION_KIND_ENEMY;
}

} // namespace Mission
