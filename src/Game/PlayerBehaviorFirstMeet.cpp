/* Player::Behavior::FirstMeet (class name from RTTI): a camera motion shows an NPC when the player
 * meets its character for the first time. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PlayerBehaviorFirstMeet.h"
#include "Game/CameraRequest.h"
#include "Game/PJSCameraIds.h"
#include "Game/KeyFrameCamera.h"
#include "Game/KeyFrameMotion.h"
#include "Game/Npc.h"
#include "Game/NpcNameDisplay.h"
#include "Game/Player.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/StageActionManager.h"
#include "Game/ResourceManager.h"
#include "Game/Geometry.h"
#include "Game/StageCameraSystem.h"
#include "boost/bind.hpp"

using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using SonicteamUSA::System::Camera::CameraRequest;

namespace Player {
namespace Behavior {

namespace {

/* The camera motion of the demo by the NPC's character (name inferred). A negative entry means that
 * the character has none. The characters of the 2-player mode have motion 0. */
const int s_firstMeetMotions[20] = {-1,  0xA, 0xC, 0x8, 0xA, 0x6, 0x6, 0xA,
                                    0xC, 0xA, 0xC, 0xD, 0x6, -1,  -1};

} // namespace

const char *FirstMeet::s_name = "FirstMeet";

FirstMeet::FirstMeet(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::FirstMeet) {
    m_npc = boost::dynamic_pointer_cast<Npc::Npc>(player);
    m_motion = 0;
}

FirstMeet::~FirstMeet() {}

bool FirstMeet::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void FirstMeet::Initialize(Type::Id, const InitializeArgs &) {
    m_demoStarted = false;
}

void FirstMeet::Finalize(Type::Id) {
    EndDemo();
}

void FirstMeet::OnCommand(CharCommand *) {}

void FirstMeet::Update(float dt) {
    if (!m_demoStarted && CanStartDemo()) {
        StartDemo();
    }
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    m_speed = 60.0f * dt;
    if (m_demoStarted) {
        if (m_motion == 0 || AdvanceMotionFrame(m_motion, &m_frame, &m_speed) != 0) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        }
    }
}

bool FirstMeet::CanStartDemo() const {
    StageActionManager *manager = StageActionManager::Instance();
    if (manager->m_actionId == StageAction::Play && manager->m_entry == StageAction::None) {
        return true;
    }
    return false;
}

void FirstMeet::StartDemo() {
    m_demoStarted = true;
    StageActionManager::Instance()->ChangeEntry(StageAction::Event, false);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_FIRST_MEET, 0.0f);
    StartCamera();
    OpenNpcNameDisplay(m_npc->m_character);
}

void FirstMeet::EndDemo() {
    if (m_demoStarted) {
        m_demoStarted = false;
        ReleaseExternalCameraRequest(m_request);
        StageActionManager::Instance()->ChangeEntry(StageAction::Play, false);
        CloseNpcNameDisplay();
    }
}

void FirstMeet::StartCamera() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_npc->GetResourceKey();
    int motion = s_firstMeetMotions[m_npc->GetCharacter()];
    if (motion < 0) {
        return;
    }
    m_motion = resources->GetCameraMotion(key, motion);
    m_cameraMode = SonicteamUSA::System::Camera::CreateCameraModeUser(0, 0);
    if (m_cameraMode.get() != 0) {
        m_cameraMode->m_switchOnCallback =
            CameraSwitchCallback(boost::bind(&FirstMeet::OnSwitchOn, this, _1));
        m_cameraMode->m_updateCallback =
            CameraUpdateCallback(boost::bind(&FirstMeet::OnUpdate, this, _1));
    }
    if (m_motion != 0) {
        m_frame = m_motion->startFrame;
    }
    m_request =
        CreateExternalCameraRequest(m_cameraMode, 0, PJSCamera::Adjust::None, 0,
                                    PJSCamera::Adjust::None, 0, CameraRequest::FLAG_RESET_START);
}

void FirstMeet::OnSwitchOn(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &) {
    UpdateCamera();
}

void FirstMeet::OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &) {
    UpdateCamera();
}

void FirstMeet::UpdateCamera() {
    if (m_motion != 0) {
        Matrix34 matrix = Matrix34::Translation(m_npc->m_position);
        matrix *= m_npc->m_normalMatrix;
        matrix.RotateY(m_npc->m_rotation.y);
        matrix.RotateX(m_npc->m_rotation.x);
        matrix.RotateZ(m_npc->m_rotation.z);
        matrix.Translate(0.0f, -m_npc->GetCenterHeight(), 0.0f);
        ApplyCameraMotionToMode(m_cameraMode, m_motion, m_frame, &matrix);
    }
}

Behavior *FirstMeet::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new FirstMeet(player);
}

void FirstMeet::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_firstMeetBehaviorDesc = {FirstMeet::Create, FirstMeet::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
