/* The file name and the task's class name come from the RTTI name
 * @unnamed@PlayerPostManager_cpp@::PostManageTask. CreatePlayerPostManager and UpdateCameraTargets
 * are inferred names. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/PlayerPostManager.h"
#include "Game/Common/CharInfo.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerInput.h"
#include "Game/Vehicle/TVehicleBase.h"
#include "Game/System/Task.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using PJSCamera::PJSCameraTargetInfo;
using Player::PlayerBase;
using SonicteamUSA::System::Camera::CameraManager;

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
 * vehicle the player drives (position and velocity), and passes it to the camera unit with the
 * index in the player's m_userID. The two-component vector at 0x4C comes from the player's input
 * unless play is stopped or the player's PlayerStatus::IgnoreInput is set. Unchecked contract: a
 * live character info is a PlayerBase, and a driven vehicle is live. */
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
                info.m_velocity = player->m_velocity;
            } else {
                boost::shared_ptr<Vehicle::TVehicleBase> vehicle = player->m_vehicle.lock();
                info.m_cameraTargetPos = vehicle->m_position;
                info.m_velocity = vehicle->m_velocity;
            }
            info.m_up = player->GetUp();
            info.m_forward = player->GetForward();
            info.m_worldUp = player->m_worldUp;
            info.m_playerStatus = player->m_status;
            if (!g_gameState.currentStage.IsStopped() &&
                !player->m_status.Test(Player::PlayerStatus::IgnoreInput)) {
                info.m_subStick = player->GetInput()->m_subStick;
            }
            CameraManager *cameras = CameraManager::Instance();
            cameras->SetTargetInfo(player->GetUserID(), info);
        }
    }
}

} // namespace

Task *CreatePlayerPostManager(Task *parent) {
    return new PostManageTask(parent);
}
