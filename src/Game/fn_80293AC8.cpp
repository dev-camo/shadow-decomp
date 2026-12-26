/* The stage's gravity direction: its table of directions, the state object that holds the current
 * index and the function that changes it (the original file name is unknown). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/UnkGravity_80293928.h"
#include "Game/CharInfo.h"
#include "Game/NpcManage.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class UnkGravityState_805F0340 {
  public:
    UnkGravityState_805F0340() : index(0) {}
    /* Nontrivial destruction is inferred from the native class-delete pattern. */
    ~UnkGravityState_805F0340() {}

    /* 0x00 */ int index;
};
CHECK_SIZEOF(UnkGravityState_805F0340, 0x4);

UnkGravityState_805F0340 *g_stageGravityState;

Vector3 lbl_80584360(0.0f, 1.0f, 0.0f);

/* The directions that an index selects (name inferred): +y, -y, +x, -x, +z and -z. The first is
 * a copy of lbl_80584360, as in the original's start-up function (USA (GUPE8P) 0x80293BA4). */
static Vector3 s_directions[6] = {
    lbl_80584360,
    Vector3(0.0f, -1.0f, 0.0f),
    Vector3(1.0f, 0.0f, 0.0f),
    Vector3(-1.0f, 0.0f, 0.0f),
    Vector3(0.0f, 0.0f, 1.0f),
    Vector3(0.0f, 0.0f, -1.0f),
};

namespace Gravity {
namespace Utility {

const Vector3 *GetVector(int direction) {
    return &s_directions[direction];
}

} // namespace Utility
} // namespace Gravity

void CreateStageGravityState(void) {
    if (g_stageGravityState == 0) {
        g_stageGravityState = new UnkGravityState_805F0340;
    }
}

void DestroyStageGravityState(void) {
    if (g_stageGravityState != 0) {
        delete g_stageGravityState;
        g_stageGravityState = 0;
    }
}

int GetStageGravityDirection(void) {
    if (g_stageGravityState != 0) {
        return g_stageGravityState->index;
    }
    return 0;
}

void SetStageGravityDirection(int index) {
    if (g_stageGravityState != 0) {
        g_stageGravityState->index = index;

        Vector3 direction = s_directions[g_stageGravityState->index];
        boost::shared_ptr<CharInfo> player =
            PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

        if (player.get() != 0) {
            player->ReceiveCommand(new Player::SetGravityCommand(&direction, 4));
        }

        for (int id = 1; id < 14; id++) {
            boost::weak_ptr<CharInfo> partner = NpcManager::Instance()->GetNpc(id);

            if (!partner.expired()) {
                boost::shared_ptr<CharInfo> info = partner.lock();

                info->ReceiveCommand(new Player::SetGravityCommand(&direction, 4));
            }
        }
    }
}
