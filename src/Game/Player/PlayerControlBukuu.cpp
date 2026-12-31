/* Player::Control::Bukuu (class name from RTTI). The file name is inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/PlayerControlBukuu.h"
#include "Game/Camera/CameraMode.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerInput.h"
/* Nothing here uses PJSCameraSystem. The file's .sbss starts with its instance pointer (USA
 * (GUPE8P) 0x805EE558), so the original file includes the class (see Singleton.h). */
#include "Game/Camera/PJSCameraSystem.h"
#include "Game/Math/Geometry.h"

namespace Player {
namespace Control {

const char *Bukuu::s_name = "Bukuu";

Bukuu::Bukuu(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, Type::Bukuu) {}

Bukuu::~Bukuu() {}

void Bukuu::Initialize(Type::Id, const InitializeArgs &) {
    m_player->ReceiveCommand(new ClrVelocityCommand(2));
    m_player->ReceiveCommand(new StartExternalControlCommand(0, 2));
    m_player->ReceiveCommand(new SetMotionCommand(PlayerMotion::STATE_AIR_SHOT, 0.0f, 2));

    boost::shared_ptr<Player> player = boost::dynamic_pointer_cast<Player>(m_player);
    if (player) {
        boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode =
            SonicteamUSA::System::Camera::CreateCameraMode(PJSCamera::Mode::TestPlayerNoRot, 0,
                                                           player->GetUserID());
        m_cameraRequest = SonicteamUSA::System::Camera::CreateCameraRequest(
            mode, 0x401, PJSCamera::Adjust::None, 0, 0);
    }
    m_player->SetInvincible(true);
    m_flags.Clear();
}

void Bukuu::Finalize(Type::Id) {
    m_player->ReceiveCommand(new EndExternalControlCommand(2));

    boost::shared_ptr<Player> player = boost::dynamic_pointer_cast<Player>(m_player);
    if (player) {
        SonicteamUSA::System::Camera::ReleaseCameraRequest(m_cameraRequest);
    }
    m_player->SetInvincible(false);
}

/* Moves the player by the user's input: 10 units a frame at 60 frames a second along the stick,
 * seen from the camera (RotateByCamera), up with Y and down with A. Changes back to the control
 * UserInput when the player leaves the behaviour ExternalControl, which Initialize asks for. Does
 * nothing while the status bit IgnoreInput is set. */
void Bukuu::Update(float dt) {
    if (m_player->m_status.Test(PlayerStatus::IgnoreInput)) {
        return;
    }

    if (!m_player->m_executer->IsBehavior(Behavior::Type::ExternalControl)) {
        if (m_flags.Test(0)) {
            m_player->m_controller->ChangeControl(InitializeArgs(Type::UserInput));
        }
    } else {
        m_flags.Set(0);
    }

    PlayerInput *input = m_player->GetInput();
    Vector3 move;
    move.x = MetersToUnits(input->m_stick.x);
    move.z = MetersToUnits(input->m_stick.y);
    move.y = 0.0f;
    move.y += MetersToUnits((input->m_buttons & PlayerInput::BUTTON_CHAOS_POWER) ? 1.0f : 0.0f);
    move.y -= MetersToUnits((input->m_buttons & PlayerInput::BUTTON_JUMP) ? 1.0f : 0.0f);
    move = RotateByCamera(m_player, move);
    move *= 60.0f * dt;
    m_player->ReceiveCommand(new SetPositionCommand(m_player->m_position + move, 2));
}

ControlBase *Bukuu::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Bukuu(player);
}

} // namespace Control
} // namespace Player
