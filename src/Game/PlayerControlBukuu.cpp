/* Player::Control::Bukuu (class name from RTTI). The file name is inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerControlBukuu.h"
#include "Game/CameraModeUser.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerController.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerInput.h"
/* Nothing here uses the task group. The file's .sbss starts with its instance pointer (USA (GUPE8P)
 * 0x805EE558), so the original file includes the class (see Game/Singleton.h). */
#include "Game/UnkTaskGroup_801D0A78.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Control {

const char *Bukuu::s_name = "Bukuu";

Bukuu::Bukuu(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, Type::Bukuu) {}

Bukuu::~Bukuu() {}

void Bukuu::Initialize(Type::Id, const InitializeArgs &) {
    m_player->ReceiveCommand(new ClrVelocityCommand(2));
    m_player->ReceiveCommand(new StartExternalControlCommand(0, 2));
    m_player->ReceiveCommand(new SetMotionCommand(0x23, 0.0f, 2));

    boost::shared_ptr<Player> player = boost::dynamic_pointer_cast<Player>(m_player);
    if (player.get() != 0) {
        boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode =
            fn_8026F6A4(3, 0, player->field_0x54);
        m_cameraEntry = fn_8026F464(mode, 0x401, 0, 0, 0);
    }
    m_player->SetInvincible(true);
    m_flags.Clear();
}

void Bukuu::Finalize(Type::Id) {
    m_player->ReceiveCommand(new EndExternalControlCommand(2));

    boost::shared_ptr<Player> player = boost::dynamic_pointer_cast<Player>(m_player);
    if (player.get() != 0) {
        fn_8026F444(m_cameraEntry);
    }
    m_player->SetInvincible(false);
}

/* Does nothing while the player's PlayerStatus::IgnoreInput is set. Otherwise sets bit 0 of m_flags
 * when the player's executer has a current behaviour whose id is 0x20 (Executer::IsBehavior); when
 * it has not and bit 0 is set, it asks the player's controller for the control with id 0 and
 * carries on. It then builds a movement from the player's input: 10 times its float at 0x0 as x, 10
 * times its float at 0x4 as z and, as y, 10 when bit 0x80 of its word at 0x18 is set minus 10 when
 * bit 0x10 is set. It passes that to fn_80093DD0, scales the result by 60 * dt and sends the player
 * a SetPositionCommand with the player's position plus the result (the command is null when its
 * allocation fails). */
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
    move = fn_80093DD0(m_player, move);
    move *= 60.0f * dt;
    m_player->ReceiveCommand(new SetPositionCommand(m_player->m_position + move, 2));
}

ControlBase *Bukuu::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Bukuu(player);
}

} // namespace Control
} // namespace Player
