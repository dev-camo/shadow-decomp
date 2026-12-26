/* Player::Behavior::FirstMeet (class name from RTTI): the NPC behaviour that plays a camera motion
 * when the NPC is first met. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/PlayerBehaviorFirstMeet.h"
#include "Game/Npc.h"
#include "Game/NpcNameDisplay.h"
#include "Game/Player.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/UnkManager_80074470.h"
#include "Game/ResourceManager.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

namespace {

/* The camera motion of the demo by the NPC's character; a negative entry has none, and the 2-player
 * characters use motion 0. StartCamera indexes the table without a range check (see the class
 * comment). */
const int s_firstMeetMotions[20] = {-1,  0xA, 0xC, 0x8, 0xA, 0x6, 0x6, 0xA,
                                    0xC, 0xA, 0xC, 0xD, 0x6, -1,  -1};

} // namespace

const char *FirstMeet::s_name = "FirstMeet";

FirstMeet::FirstMeet(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x24) {
    m_npc = boost::dynamic_pointer_cast<Npc::Npc>(player);
    m_motion = 0;
}

FirstMeet::~FirstMeet() {}

bool FirstMeet::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void FirstMeet::Initialize(int, const InitializeArgs &) {
    m_demoStarted = false;
}

void FirstMeet::fn_802EB454(int) {
    EndDemo();
}

void FirstMeet::fn_80072420(CharCommand *) {}

void FirstMeet::Update(float dt) {
    if (!m_demoStarted && CanStartDemo()) {
        StartDemo();
    }
    m_player->UpdatePosition();
    fn_8009728C(m_player, 0);
    m_speed = 60.0f * dt;
    if (m_demoStarted) {
        if (m_motion == 0 || fn_80011B7C(m_motion, &m_time, &m_speed) != 0) {
            m_player->m_executer->fn_800A7F14(InitializeArgs(0));
        }
    }
}

bool FirstMeet::CanStartDemo() const {
    UnkManager_80074470 *manager = UnkManager_80074470::Instance();
    if (manager->field_0x8 == StageAction::Play && manager->m_entry == StageAction::None) {
        return true;
    }
    return false;
}

void FirstMeet::StartDemo() {
    m_demoStarted = true;
    UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Event, false);
    m_player->m_motion->fn_8006CB7C(0x2E, 0.0f);
    StartCamera();
    fn_80204240(m_npc->m_character);
}

void FirstMeet::EndDemo() {
    if (m_demoStarted) {
        m_demoStarted = false;
        fn_801CEAD4(m_request);
        UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Play, false);
        fn_80204214();
    }
}

void FirstMeet::StartCamera() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_npc->GetResourceKey();
    int motion = s_firstMeetMotions[m_npc->GetCharacter()];
    if (motion < 0) {
        return;
    }
    m_motion = static_cast<UnkCameraMotion_80012510 *>(resources->GetCameraMotion(key, motion));
    m_cameraMode = fn_80009704(0, 0);
    if (m_cameraMode.get() != 0) {
        m_cameraMode->field_0xAC =
            CameraSwitchCallback(boost::bind(&FirstMeet::OnSwitch, this, _1));
        m_cameraMode->m_callback =
            CameraUpdateCallback(boost::bind(&FirstMeet::OnUpdate, this, _1));
    }
    if (m_motion != 0) {
        m_time = m_motion->field_0x4;
    }
    m_request = fn_801CED24(m_cameraMode, 0, 0, 0, 0, 0, 1);
}

void FirstMeet::OnSwitch(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &) {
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
        matrix.Translate(0.0f, -m_npc->fn_80073814(), 0.0f);
        fn_8000FBFC(m_cameraMode, m_motion, &matrix, m_time);
    }
}

Behavior *FirstMeet::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new FirstMeet(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_801FBEB4(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804EC024 = {
    Player::Behavior::FirstMeet::Create, fn_801FBEB4, 0};
