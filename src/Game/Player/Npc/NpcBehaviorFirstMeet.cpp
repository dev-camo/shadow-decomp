/* Player::Behavior::FirstMeet (class name from RTTI): a camera motion shows an NPC when the player
 * meets its character for the first time. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The file name is inferred from the class, with the prefix Npc. Four files of this folder have the
 * prefix in their original names (NpcControlFlyType.cpp and the other three NpcControl files). The
 * North American Xbox release links the files from this one (0xA7C50) to NpcTarget.cpp (0xAF3C0) in
 * an order that is alphabetical only when the FlyType and SonicType files have it, too. This file,
 * NpcBehaviorFly.cpp and NpcBehaviorHide.cpp come first there, so the order does not show how their
 * names begin; they have the prefix by analogy. In the same release, the motion of each character
 * follows the file of the character itself (NpcAmy.cpp at 0xB2F90, NpcAmyMotion.cpp at 0xB36B0). */
#include "Game/Player/Npc/NpcBehaviorFirstMeet.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Common/CharacterFile.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Motion/KeyFrameCamera.h"
#include "Game/Motion/KeyFrameMotion.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/GameInfo/NpcNameDisplay.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Camera/StageCameraSystem.h"
#include "boost/bind.hpp"

using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using SonicteamUSA::System::Camera::CameraRequest;

namespace Player {
namespace Behavior {

namespace {

/* The camera motion of the demo by the NPC's character, a file of the character's archive (name
 * inferred). A negative entry means that the character has none. The five entries of the 2-player
 * mode's characters are left at zero. */
// clang-format off
const int s_firstMeetMotions[20] = {
    -1, /* CHARACTER_NONE */
    SonicFile::CAM_SN_MEET_CAMERA1_SNB,
    TailsFile::CAM_TAILS_MEET_CAMERA1_SNB,
    KnucklesFile::CAM_KNUCKLES_MEET_CAMERA1_SNB,
    AmyFile::CAM_AMY_MEET_CAMERA1_SNB,
    RougeFile::CAM_ROUGE_MEET_CAMERA1_SNB,
    OmegaFile::CAM_OMEGA_MEET_CAMERA1_SNB,
    VectorFile::CAM_VECTOR_MEET_CAMERA1_SNB,
    EspioFile::CAM_ESPIO_MEET_CAMERA1_SNB,
    MariaFile::CAM_MARIA_MEET_CAMERA1_SNB,
    BeeFile::CAM_BEE_MEET_CAMERA1_SNB,
    EggMonitorFile::CAM_EGGMONITOR_MEET_CAMERA1_SNB,
    DoomsEyeFile::CAM_DOOMSEYE_MEET_CAMERA1_SNB,
    -1, /* CHARACTER_BOSS_SONIC */
    -1, /* CHARACTER_SHADOW */
};
// clang-format on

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
        if (!m_motion || AdvanceMotionFrame(m_motion, &m_frame, &m_speed) != 0) {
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
    if (motion >= 0) {
        m_motion = resources->GetCameraMotion(key, motion);
        m_cameraMode = SonicteamUSA::System::Camera::CreateCameraModeUser(0, 0);
        if (m_cameraMode) {
            m_cameraMode->m_switchOnCallback =
                CameraSwitchCallback(boost::bind(&FirstMeet::OnSwitchOn, this, _1));
            m_cameraMode->m_updateCallback =
                CameraUpdateCallback(boost::bind(&FirstMeet::OnUpdate, this, _1));
        }
        if (m_motion) {
            m_frame = m_motion->startFrame;
        }
        m_request = CreateExternalCameraRequest(m_cameraMode, 0, PJSCamera::Adjust::None, 0,
                                                PJSCamera::Adjust::None, 0,
                                                CameraRequest::FLAG_RESET_START);
    }
}

void FirstMeet::OnSwitchOn(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &) {
    UpdateCamera();
}

void FirstMeet::OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &) {
    UpdateCamera();
}

void FirstMeet::UpdateCamera() {
    if (m_motion) {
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
