/* The stage's gravity direction: its table of directions, the state object that holds the current
 * index and the function that changes it. The file name is inferred from the namespace of
 * GetVector: the North American Xbox release links most files of this folder in alphabetical order,
 * and this one (0x57F00) stands between GameSystem.cpp and LineTarget.cpp there. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Common/Gravity.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/Npc/NpcManage.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class StageGravityState {
  public:
    StageGravityState() : index(0) {}
    /* Nontrivial destruction is inferred from the native class-delete pattern. */
    ~StageGravityState() {}

    /* 0x00 */ int index;
};
CHECK_SIZEOF(StageGravityState, 0x4);

StageGravityState *g_stageGravityState;

const Vector3 g_defaultGravityDirection(0.0f, 1.0f, 0.0f);

/* The directions that an index selects (name inferred): +y, -y, +x, -x, +z and -z. The first is
 * a copy of g_defaultGravityDirection, as in the original's start-up function (USA (GUPE8P)
 * 0x80293BA4). */
static const Vector3 s_directions[6] = {
    g_defaultGravityDirection,  Vector3(0.0f, -1.0f, 0.0f), Vector3(1.0f, 0.0f, 0.0f),
    Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f),  Vector3(0.0f, 0.0f, -1.0f),
};

namespace Gravity {
namespace Utility {

const Vector3 *GetVector(int direction) {
    return &s_directions[direction];
}

} // namespace Utility
} // namespace Gravity

void CreateStageGravityState() {
    if (!g_stageGravityState) {
        g_stageGravityState = new StageGravityState;
    }
}

void DestroyStageGravityState() {
    if (g_stageGravityState) {
        delete g_stageGravityState;
        g_stageGravityState = 0;
    }
}

int GetStageGravityDirection() {
    if (g_stageGravityState) {
        return g_stageGravityState->index;
    }
    return 0;
}

void SetStageGravityDirection(int index) {
    if (g_stageGravityState) {
        g_stageGravityState->index = index;

        Vector3 direction = *Gravity::Utility::GetVector(g_stageGravityState->index);
        boost::shared_ptr<CharInfo> player =
            PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

        if (player) {
            player->ReceiveCommand(new Player::SetGravityCommand(direction, 4));
        }

        for (int id = 1; id < 14; id++) {
            boost::weak_ptr<CharInfo> partner = NpcManager::Instance()->GetNpc(id);

            if (!partner.expired()) {
                boost::shared_ptr<CharInfo> info = partner.lock();

                info->ReceiveCommand(new Player::SetGravityCommand(direction, 4));
            }
        }
    }
}
