/* Player::Control::Bukuu (class name from RTTI). The file name is inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerControlBukuu.h"
#include "Game/CameraModeUser.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerController.h"
#include "Game/PlayerExecuter.h"
#include "Game/UnkTaskGroup_801D0A78.h"
#include "Game/fn_8040_vector_types.h"

/* The pointer that the task group accessor at 0x800D51EC (USA (GUPE8P), in Game/RainEffect.cpp's
 * range) caches; that accessor is its only reader and writer. The layout places it in this file: it
 * starts the file's .sbss, before the byte that dynamic_pointer_cast copies (0x805EE55C), and the
 * compiler aligns each file's .sbss to 8 bytes, so that byte cannot start it. Game/RainEffect.cpp
 * keeps a unit-local copy of the accessor with its own static (see there). */
UnkTaskGroup_801D0A78 *lbl_805EE558;

namespace Player {
namespace Control {

const char *Bukuu::s_name = "Bukuu";

Bukuu::Bukuu(const boost::shared_ptr<PlayerBase> &player) : ControlBase(player, s_name, 5) {}

Bukuu::~Bukuu() {}

void Bukuu::fn_8009E1A4(int, const InitializeArgs &) {
    m_player->fn_801DC980(new ClrVelocityCommand(2));
    m_player->fn_801DC980(new StartExternalControlCommand(0, 2));
    m_player->fn_801DC980(new SetMotionCommand(0x23, 0.0f, 2));

    boost::shared_ptr<Player> player = boost::dynamic_pointer_cast<Player>(m_player);
    if (player.get() != 0) {
        boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode =
            fn_8026F6A4(3, 0, player->field_0x54);
        m_cameraEntry = fn_8026F464(mode, 0x401, 0, 0, 0);
    }
    fn_8007939C(m_player.get(), true);
    m_flags.Clear();
}

void Bukuu::fn_8009E17C(int) {
    m_player->fn_801DC980(new EndExternalControlCommand(2));

    boost::shared_ptr<Player> player = boost::dynamic_pointer_cast<Player>(m_player);
    if (player.get() != 0) {
        fn_8026F444(m_cameraEntry);
    }
    fn_8007939C(m_player.get(), false);
}

/* Does nothing while bit 0x2A of the player's bit set at 0xA8 is set. Otherwise sets bit 0 of
 * m_flags when the player's executer (at 0x22C) has a current behaviour whose id is 0x20
 * (fn_800A7EEC); when it has not and bit 0 is set, it asks the player's controller for the
 * control with id 0 and carries on. It then builds a movement from the object that fn_8006F8D0
 * returns for the player: 10 times its float at 0x0 as x, 10 times its float at 0x4 as z and, as
 * y, 10 when bit 0x80 of its word at 0x18 is set minus 10 when bit 0x10 is set. It passes that to
 * fn_80093DD0, scales the result by 60 * dt and sends the player a SetPositionCommand with the
 * player's position plus the result (the command is null when its allocation fails). */
void Bukuu::Update(float dt) {
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x2A)) {
        return;
    }

    if (!m_player->field_0x22C->fn_800A7EEC(0x20)) {
        if (m_flags.Test(0)) {
            m_player->field_0x224->fn_8009EBA4(InitializeArgs(0));
        }
    } else {
        m_flags.Set(0);
    }

    UnkObject_80079F8C *object = fn_8006F8D0(m_player.get());
    Fn8040Vector3 move;
    move.x = 10.0f * object->field_0x0.x;
    move.z = 10.0f * object->field_0x0.y;
    move.y = 0.0f;
    /* The products are statements of their own: the original adds and subtracts them with fadds
     * and fsubs, where `move.y += 10.0f * ...` compiles to a fused multiply-add. */
    float up = 10.0f * ((object->field_0x18 & 0x80) ? 1.0f : 0.0f);
    move.y += up;
    float down = 10.0f * ((object->field_0x18 & 0x10) ? 1.0f : 0.0f);
    move.y -= down;
    move = fn_80093DD0(m_player, move);
    fn_8040CE38(&move, 60.0f * dt);
    m_player->fn_801DC980(new SetPositionCommand(m_player->m_position + move, 2));
}

ControlBase *Bukuu::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Bukuu(player);
}

} // namespace Control
} // namespace Player
