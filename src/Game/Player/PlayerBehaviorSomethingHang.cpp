/* Player::Behavior::SomethingHang (class name from RTTI): the player hangs on an object that
 * carries it. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorSomethingHang.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/Player.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Math/Geometry.h"

namespace Player {
namespace Behavior {

static const char *s_name = "SomethingHang";

/* The place of the hands relative to the player, up and forward (names inferred). */
static const float s_hangOffsetY = MetersToUnits(0.6f);
static const float s_hangOffsetZ = MetersToUnits(0.05f);

SomethingHang::SomethingHang(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::SomethingHang) {}

SomethingHang::~SomethingHang() {}

bool SomethingHang::CanInitialize(Type::Id, const InitializeArgs &) {
    if (m_player->m_hangWaitTime > 0.0f) {
        return false;
    }
    return !m_player->m_status.Test(PlayerStatus::HoldObject);
}

void SomethingHang::Initialize(Type::Id, const InitializeArgs &args) {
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
    m_player->m_motion->SetMotion(PlayerMotion::STATE_HANG, 2.0f);
    m_player->m_velocity.Clear();
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> target = m_target.lock();
        target->ReceiveCommand(new RideCommand(m_player, m_player->m_position));
    }
}

void SomethingHang::Finalize(Type::Id nextId) {
    m_player->m_status.Reset(PlayerStatus::NoChaosPower);
    m_player->m_status.Reset(PlayerStatus::Hang);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> target = m_target.lock();
        switch (nextId) {
        case Type::Damage:
        case Type::Dead:
            target->ReceiveCommand(new CancelCommand(m_player->m_self));
            break;
        }
        target->ReceiveCommand(new LeaveCommand(m_player, m_player->m_position));
    }
    m_player->m_hangWaitTime = 0.25f;
}

void SomethingHang::OnCommand(CharCommand *command) {
    if (m_target.expired()) {
        return;
    }
    switch (command->m_type) {
    case CharCommand::TYPE_ACCELERATE_INPUT: {
        boost::shared_ptr<CharInfo> target = m_target.lock();
        if (target) {
            target->ReceiveCommand(new AccelerateInputCommand(
                static_cast<AccelerateInputCommand *>(command)->m_input, 4));
        }
        break;
    }
    case PlayerCommand::TYPE_START_ACTION:
        if ((m_flags & TouchHangCommand::HANG_NO_LET_GO) == 0) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    case PlayerCommand::TYPE_TOUCH_HANG: {
        TouchHangCommand *hangCmd = static_cast<TouchHangCommand *>(command);
        if (m_target.lock() != hangCmd->m_target.lock()) {
            m_target = hangCmd->m_target;
        }
        m_position = hangCmd->m_position;
        m_angles = hangCmd->m_angles;
        m_flags = hangCmd->m_hangFlags;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    }
}

void SomethingHang::Update(float dt) {
    if (m_target.expired()) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    if ((m_flags & TouchHangCommand::HANG_CAN_JUMP) != 0) {
        m_player->m_abilities.Set(PlayerAbility::Jump);
    }
    if ((m_flags & TouchHangCommand::HANG_CAN_USE_WEAPON) != 0) {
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
    MoveToHangPosition(dt);
    if (!IsNearZero(dt)) {
        m_player->m_velocity = (m_player->m_position - m_player->m_previousPosition) * (1.0f / dt);
    }
}

Vector3 SomethingHang::GetHangOffset() const {
    Matrix34 matrix;
    matrix = g_identityMatrix;
    matrix.RotateY(m_angles->y);
    matrix.RotateX(m_angles->x);
    matrix.RotateZ(m_angles->z);
    return matrix * Vector3(0.0f, s_hangOffsetY, -s_hangOffsetZ);
}

void SomethingHang::MoveToHangPosition(float dt) {
    Vector3 targetPos = *m_position - GetHangOffset();
    if (m_blendTimer == 0.0f) {
        m_player->m_position = targetPos;
        m_player->m_rotation = *m_angles;
    } else {
        float ratio = dt / m_blendTimer;
        Angle3 currentRot = m_player->m_rotation;
        float t = ratio < 1.0f ? ratio : 1.0f;
        m_player->m_position += (targetPos - m_player->m_position) * t;
        m_player->m_rotation = SlerpRotation(&currentRot, m_angles, ROTATE_ORDER_ZXY, t);
    }
}

Behavior *SomethingHang::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new SomethingHang(player);
}

void SomethingHang::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_somethingHangBehaviorDesc = {SomethingHang::Create,
                                                  SomethingHang::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
