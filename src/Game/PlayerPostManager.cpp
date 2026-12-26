/* The file name and the task's class name come from the RTTI name
 * @unnamed@PlayerPostManager_cpp@::PostManageTask. CreatePlayerPostManager and UpdateCameraTargets
 * are inferred names. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerPostManager.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerInput.h"
#include "Game/TVehicleBase.h"
#include "Game/Task.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80009548.h"
#include "Game/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using PJSCamera::PJSCameraTargetInfo;
using Player::PlayerBase;

namespace {

/* Runs after the players every frame and hands each player's camera target to the camera
 * manager. */
class PostManageTask : public Task {
  public:
    PostManageTask(Task *parent) : Task(parent) {
        m_name = "PlayerPostManager";
    }
    virtual ~PostManageTask();
    virtual void Update(float dt);
};
CHECK_SIZEOF(PostManageTask, 0x28);

void UpdateCameraTargets();

PostManageTask::~PostManageTask() {}

void PostManageTask::Update(float dt) {
    UpdateCameraTargets();
}

/* For players 0 and 1 that are live, fills a camera target info from the player, or from the
 * vehicle the player drives (position and the vector at 0x18), and passes it to the camera unit
 * with the index in the player's word at 0x54. The two-component vector at 0x4C comes from the
 * player's input unless play is stopped or the player's PlayerStatus::IgnoreInput is set.
 * Unchecked contract: a live character info is a PlayerBase, and a driven vehicle is live. */
void UpdateCameraTargets() {
    PlayerManager *players = PlayerManager::Instance();
    /* The original tests the player index with bne, as for i != 2 (i < 2 gives blt). */
    for (int i = 0; i != 2; i++) {
        boost::weak_ptr<CharInfo> weak = players->GetPlayerByUser(i);
        if (!weak.expired()) {
            boost::shared_ptr<CharInfo> character = weak.lock();
            boost::shared_ptr<PlayerBase> player =
                boost::dynamic_pointer_cast<PlayerBase>(character);

            PJSCameraTargetInfo info;
            if (player->m_vehicle.expired()) {
                info.m_cameraTargetPos = player->m_position;
                info.field_0xC = player->field_0x18;
            } else {
                boost::shared_ptr<Vehicle::TVehicleBase> vehicle = player->m_vehicle.lock();
                info.m_cameraTargetPos = vehicle->m_position;
                info.field_0xC = vehicle->field_0x18;
            }
            info.field_0x18 = player->GetUp();
            info.field_0x24 = player->GetForward();
            info.field_0x30 = player->m_worldUp;
            info.m_playerStatus = player->m_status;
            if (!g_gameState.currentStage.IsStopped() &&
                !player->m_status.Test(Player::PlayerStatus::IgnoreInput)) {
                info.field_0x4C = player->GetInput()->m_subStick;
            }
            /* Matching workaround: the manager is named before the call because the original
             * loads the player's word at 0x54 after Instance returns; with the call written
             * directly on Instance() the player pointer is kept in r23 instead (6 words). The PS2
             * release (SLUS-21261) reads the word through an inline getter (its copy at 0x399A50),
             * but with one the function is four bytes too long here. Revisit if the original form
             * of the call is found. */
            UnkManager_80009548 *cameras = UnkManager_80009548::Instance();
            cameras->SetTargetInfo(player->field_0x54, info);
        }
    }
}

} // namespace

Task *CreatePlayerPostManager(Task *parent) {
    return new PostManageTask(parent);
}
