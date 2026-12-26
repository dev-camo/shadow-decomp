/* Player::Behavior::SomethingHang (class name from RTTI): player hang-on-object behaviour. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorSomethingHang.h"
#include "Game/CharInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "SomethingHang";

/* The hang offsets, upwards and forwards (names inferred). */
static const float s_hangOffsetY = MetersToUnits(0.6f);
static const float s_hangOffsetZ = MetersToUnits(0.05f);

SomethingHang::SomethingHang(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0xF) {}

SomethingHang::~SomethingHang() {}

bool SomethingHang::fn_802EB530(int, const InitializeArgs &) {
    if (m_player->m_hangWaitTime > 0.0f) {
        return false;
    }
    return !m_player->m_status.Test(PlayerStatus::HoldObject);
}

void SomethingHang::Initialize(int, const InitializeArgs &args) {
    const InitializeArgsSomethingHang &hangArgs =
        static_cast<const InitializeArgsSomethingHang &>(args);
    m_target = hangArgs.m_target;
    m_position = hangArgs.m_position;
    m_angles = hangArgs.m_angles;
    m_blendTimer = 0.1f;
    m_flags = hangArgs.m_flags;
    m_player->m_status.Set(PlayerStatus::NoChaosPower);
    m_player->m_status.Set(PlayerStatus::Hang);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_motion->fn_8006CB7C(0xE, 2.0f);
    m_player->field_0x18.Clear();
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> target = m_target.lock();
        target->ReceiveCommand(new RideCommand(m_player, &m_player->m_position));
    }
}

void SomethingHang::fn_802EB454(int nextId) {
    m_player->m_status.Reset(PlayerStatus::NoChaosPower);
    m_player->m_status.Reset(PlayerStatus::Hang);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> target = m_target.lock();
        switch (nextId) {
        case 0x1E:
        case 0x1F:
            target->ReceiveCommand(new CancelCommand(m_player->m_self));
            break;
        }
        target->ReceiveCommand(new LeaveCommand(m_player, m_player->m_position));
    }
    m_player->m_hangWaitTime = 0.25f;
}

void SomethingHang::fn_80072420(CharCommand *command) {
    if (m_target.expired()) {
        return;
    }
    switch (command->m_type) {
    case 1: {
        boost::shared_ptr<CharInfo> target = m_target.lock();
        if (target) {
            target->ReceiveCommand(new AccelerateInputCommand(
                static_cast<AccelerateInputCommand *>(command)->m_vector, 4));
        }
        break;
    }
    case 0x106:
        if ((m_flags & 4) == 0) {
            m_player->m_executer->fn_800A7F14(InitializeArgs(2));
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    case 0x112: {
        TouchHangCommand *hangCmd = static_cast<TouchHangCommand *>(command);
        if (m_target.lock() != hangCmd->m_target.lock()) {
            m_target = hangCmd->m_target;
        }
        m_position = hangCmd->field_0x1C;
        m_angles = hangCmd->field_0x20;
        m_flags = hangCmd->field_0x24;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    }
}

void SomethingHang::Update(float dt) {
    if (m_target.expired()) {
        m_player->m_executer->fn_800A7F14(InitializeArgs(2));
        return;
    }
    if ((m_flags & 1) != 0) {
        m_player->m_abilities.Set(PlayerAbility::Jump);
    }
    if ((m_flags & 2) != 0) {
        m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    }
    if (m_blendTimer > 0.0f) {
        m_blendTimer -= dt;
        if (m_blendTimer <= 0.0f) {
            m_blendTimer = 0.0f;
            boost::shared_ptr<CharInfo> target = m_target.lock();
            target->ReceiveCommand(new UseCommand(m_player->m_self));
        }
    }
    fn_8008E16C(dt);
    if (!fn_8000A950(dt)) {
        m_player->field_0x18 = (m_player->m_position - m_player->m_previousPosition) * (1.0f / dt);
    }
}

Vector3 SomethingHang::fn_8008E2C8() const {
    Matrix34 matrix;
    matrix = lbl_805E0720;
    matrix.RotateY(m_angles->y);
    matrix.RotateX(m_angles->x);
    matrix.RotateZ(m_angles->z);
    return matrix * Vector3(0.0f, s_hangOffsetY, -s_hangOffsetZ);
}

void SomethingHang::fn_8008E16C(float dt) {
    Vector3 targetPos = *m_position - fn_8008E2C8();
    if (m_blendTimer == 0.0f) {
        m_player->m_position = targetPos;
        m_player->m_rotation = *m_angles;
    } else {
        float ratio = dt / m_blendTimer;
        UnkRotation3 currentRot = m_player->m_rotation;
        float t = ratio < 1.0f ? ratio : 1.0f;
        m_player->m_position += (targetPos - m_player->m_position) * t;
        m_player->m_rotation = fn_8040F16C(&currentRot, m_angles, 2, t);
    }
}

Behavior *SomethingHang::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new SomethingHang(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_8008E120(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0D60 = {
    Player::Behavior::SomethingHang::Create, fn_8008E120, 0};
