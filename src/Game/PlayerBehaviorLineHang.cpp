/* Player::Behavior::LineHang (class name from RTTI): LineHang behaviour. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorLineHang.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/Player.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerHistory.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/fn_80169BB0.h"
#include "Game/AudioManager.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_vector_types.h"

using Sonicteam::System::Geometry::Line;

namespace {

/* Hang offsets (names inferred). */
const float s_mode0UpOffset = MetersToUnits(0.6f);
const float s_mode0ForwardOffset = MetersToUnits(0.05f);
const float s_mode1UpOffset = MetersToUnits(0.4f);
const float s_mode1ForwardOffset = MetersToUnits(0.0f);

} // namespace

namespace Player {
namespace Behavior {

static const char *s_name = "LineHang";

LineHang::LineHang(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::LineHang) {}

LineHang::~LineHang() {}

bool LineHang::CanInitialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsLineHang &hangArgs = static_cast<const InitializeArgsLineHang &>(args);
    if (m_player->m_hangWaitTime > 0.0f) {
        return false;
    }
    if (m_player->m_status.Test(PlayerStatus::HoldObject)) {
        return false;
    }
    boost::shared_ptr<Line> seg = hangArgs.m_line.lock();
    if (!fn_8040FB88(seg.get(), &m_player->m_position)) {
        return false;
    }
    int mode = fn_8008ABC8(hangArgs.m_line);
    Vector3 closest(fn_8040FC3C(seg.get(), &m_player->m_position));
    if (mode == 0) {
        if (Dot(closest - m_player->m_position, m_player->m_worldUp) > 0.0f) {
            return true;
        }
    } else {
        if (m_player->m_status.Test(PlayerStatus::OnGround)) {
            return false;
        }
        Vector3 forward(m_player->GetForward());
        if (Dot(closest - (m_player->m_position + forward * -1.0f), forward) < 0.0f) {
            PlayerHistoryRecord *rec = m_player->GetHistoryRecord(1);
            if (Dot(closest - (rec->position + forward * -1.0f), forward) < 0.0f) {
                return false;
            }
        }
        return true;
    }
    return false;
}

void LineHang::Initialize(Type::Id previousId, const InitializeArgs &args) {
    const InitializeArgsLineHang &hangArgs = static_cast<const InitializeArgsLineHang &>(args);
    m_flags.Clear();
    m_charInfo = hangArgs.m_charInfo;
    m_line = hangArgs.m_line;
    boost::shared_ptr<Line> seg = m_line.lock();
    m_player->m_status.Set(PlayerStatus::NoChaosPower);
    m_player->m_status.Set(PlayerStatus::Hang);
    m_player->m_status.Set(PlayerStatus::LineHang);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Reset(PlayerStatus::Stream);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_mode = fn_8008ABC8(m_line);
    if (m_mode == 0) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_HANG, 2.0f);
    } else {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_VERTICAL_HANG, 2.0f);
        m_player->m_status.Set(PlayerStatus::InputWithoutCamera);
    }
    m_player->field_0x18.Clear();
    if (previousId == Type::Stream) {
        fn_8008ACCC();
    }
    m_gravity = m_player->m_up;
    if (!m_charInfo.expired()) {
        boost::shared_ptr<CharInfo> target = m_charInfo.lock();
        target->ReceiveCommand(new RideCommand(m_player, &m_player->m_position));
    }
    m_blendTimer = 0.1f;
    fn_8008A838();
    m_player->m_sound->PlaySound(0x14);
    fn_8034DF48(0xA, m_player->field_0x54);
}

void LineHang::Finalize(Type::Id) {
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_status.Reset(PlayerStatus::NoChaosPower);
    m_player->m_status.Reset(PlayerStatus::Hang);
    m_player->m_status.Reset(PlayerStatus::LineHang);
    m_player->m_status.Reset(PlayerStatus::InputWithoutCamera);
    m_player->m_status.Reset(PlayerStatus::KeepUpVector);
    if (!m_charInfo.expired()) {
        boost::shared_ptr<CharInfo> target = m_charInfo.lock();
        target->ReceiveCommand(new LeaveCommand(m_player, m_player->m_position));
    }
    m_player->m_hangWaitTime = 0.5f;
}

void LineHang::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case 1:
        if (!m_charInfo.expired()) {
            boost::shared_ptr<CharInfo> target = m_charInfo.lock();
            if (target.get() != 0) {
                AccelerateInputCommand *accelCmd = static_cast<AccelerateInputCommand *>(command);
                target->ReceiveCommand(new AccelerateInputCommand(accelCmd->m_vector, 4));
            }
        }
        break;
    case 6: {
        AccelerateCommand *accelCmd = static_cast<AccelerateCommand *>(command);
        if (accelCmd->m_acceleration.x * accelCmd->m_acceleration.x +
                accelCmd->m_acceleration.y * accelCmd->m_acceleration.y +
                accelCmd->m_acceleration.z * accelCmd->m_acceleration.z <
            0.0001f) {
            m_gravity = m_player->m_worldUp;
        } else {
            m_gravity = -accelCmd->m_acceleration.Normalized();
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case 0x104:
        if (m_player->m_status.Test(PlayerStatus::Stream)) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Stream));
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    case 0x106:
        switch (m_mode) {
        case 1:
            m_flags.Set(2);
            break;
        default:
            if (m_player->m_status.Test(PlayerStatus::Stream)) {
                m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Stream));
            } else {
                m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            }
            break;
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x107:
        m_flags.Reset(2);
        break;
    case 0x111: {
        TouchLineCommand *touchCmd = static_cast<TouchLineCommand *>(command);
        if (m_charInfo.lock() == touchCmd->m_charInfo.lock()) {
            m_line = touchCmd->m_line;
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case 0x122: {
        StreamCommand *streamCmd = static_cast<StreamCommand *>(command);
        if (streamCmd->m_arg0 != 0) {
            fn_8008ACCC();
        } else {
            fn_8008AC84();
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    }
}

void LineHang::Update(float dt) {
    fn_8008A838();
    switch (m_mode) {
    case 0:
        fn_8008AF08(dt);
        break;
    case 1:
        fn_8008AD14(dt);
        break;
    }
    if (!fn_8000A950(dt)) {
        m_player->field_0x18 = (m_player->m_position - m_player->m_previousPosition) * (1.0f / dt);
    }
}

void LineHang::fn_8008AF08(float dt) {
    if (m_player->m_status.Test(PlayerStatus::Stream)) {
        m_player->m_up = m_gravity;
        if (m_player->m_motion->GetMotionState() != PlayerMotion::STATE_STREAM_HANG) {
            m_player->m_motion->SetMotion(PlayerMotion::STATE_STREAM_HANG, 10.0f);
        }
    } else {
        if (m_player->m_motion->GetMotionState() != PlayerMotion::STATE_HANG) {
            m_player->m_motion->SetMotion(PlayerMotion::STATE_HANG, 10.0f);
        }
    }
    AlignToNormal(m_player, m_player->m_up);
    fn_8008A65C(dt);
    if (!m_player->m_status.Test(PlayerStatus::Stream) &&
        m_player->m_status.Test(PlayerStatus::HasInput) &&
        m_player->m_inputVector.LengthSquared() > 0.25f) {
        switch (GetRelativeDirection(m_player, m_player->m_inputVector)) {
        case DIRECTION_RIGHT:
            m_player->m_motion->SetMotionParameter(1.0f);
            break;
        case DIRECTION_LEFT:
            m_player->m_motion->SetMotionParameter(-1.0f);
            break;
        }
    }
}

void LineHang::fn_8008AD14(float dt) {
    fn_8008A65C(dt);
    if ((m_player->m_status.Test(PlayerStatus::HasInput) &&
         m_player->m_inputVector.LengthSquared() > 0.25f) ||
        m_flags.Test(2)) {
        Vector3 inputDir(GetCameraForward(m_player));
        /* The original ignores the result of this call (USA (GUPE8P) 0x8008ADA0). */
        m_player->m_inputVector.Dot(inputDir);
        if (m_player->m_inputVector.z < -0.5f) {
            m_player->m_motion->SetMotionParameter(1.0f);
        } else if (m_player->m_inputVector.z > 0.5f || m_flags.Test(2)) {
            if (m_flags.Test(0) && m_flags.Test(1)) {
                m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            } else {
                m_player->m_motion->SetMotionParameter(-1.0f);
                m_flags.Reset(1);
                if (!m_flags.Test(0)) {
                    AudioManager::Instance()->Play(0x3007, 0, this, SE_OPTION_RENEW, 0, 5);
                }
            }
        }
        if (fn_8000A980(m_player->m_inputVector.x) > 0.5f) {
            m_player->m_rotation.y -= 4.5f * dt * m_player->m_inputVector.x;
        }
    } else if (m_flags.Test(0)) {
        m_flags.Set(1);
    }
}

void LineHang::fn_8008ACCC() {
    m_player->m_status.Set(PlayerStatus::KeepUpVector);
    m_player->m_status.Set(PlayerStatus::Stream);
}

void LineHang::fn_8008AC84() {
    m_player->m_status.Reset(PlayerStatus::KeepUpVector);
    m_player->m_status.Reset(PlayerStatus::Stream);
}

int LineHang::fn_8008ABC8(const boost::weak_ptr<Line> &line) {
    boost::shared_ptr<Line> seg = line.lock();
    if (seg.get() != 0) {
        Vector3 dir((seg->start - seg->end).Normalized());
        if (fn_8000A980(Dot(dir, m_player->m_worldUp)) > 0.5f) {
            return 1;
        }
    }
    return 0;
}

void LineHang::fn_8008A838() {
    boost::shared_ptr<Line> seg = m_line.lock();
    if (seg.get() != 0) {
        Vector3 targetPos(m_player->m_position + fn_8008A75C());
        m_anchorPos = fn_8040FC3C(seg.get(), &targetPos);
        Vector3 endPt;
        if (Dot(seg->start - seg->end, m_player->m_normal) >= 0.0f) {
            endPt = seg->end;
        } else {
            endPt = seg->start;
        }
        if (DistanceSquared(m_anchorPos, endPt) < 0.01f) {
            m_flags.Set(0);
        } else {
            m_flags.Reset(0);
        }
        if (m_mode == 0) {
            Vector3 lineDir(seg->end - seg->start);
            Vector3 side(Cross(lineDir, m_player->m_up).Normalized());
            if (Dot(side, m_player->GetForward()) < 0.0f) {
                side = -side;
            }
            m_facing = side;
        } else {
            m_facing = m_player->GetForward();
        }
    }
}

Vector3 LineHang::fn_8008A75C() {
    /* Matching workaround: calls m_player.operator->() instead of m_player.get() because the
     * original calls shared_ptr<PlayerBase>::operator->() (USA (GUPE8P) 0x8008A784, 0x8008A7D8) as
     * a member call on m_player (m_player->GetForward()); m_player.get() emits an extra out-of-line
     * shared_ptr<PlayerBase>::get() copy. Revisit if PlayerBase::GetForward becomes a PlayerBase
     * member. */
    if (m_mode == 0) {
        return m_player->m_smoothNormal * s_mode0UpOffset +
               m_player->GetForward() * s_mode0ForwardOffset;
    }
    return m_player->m_smoothNormal * s_mode1UpOffset +
           m_player->GetForward() * s_mode1ForwardOffset;
}

void LineHang::fn_8008A65C(float dt) {
    Vector3 targetPos;
    targetPos = m_anchorPos - fn_8008A75C();
    if (m_blendTimer <= 0.0f) {
        m_blendTimer = 0.0f;
        m_player->m_position = targetPos;
    } else {
        float ratio = dt / m_blendTimer;
        ratio = Min(ratio, 1.0f);
        m_player->m_position += (targetPos - m_player->m_position) * ratio;
        m_blendTimer -= dt;
    }
    TurnToDirection(m_player, m_facing, 6.5f * dt);
}

void LineHang::PrintDebug() {}

Behavior *LineHang::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new LineHang(player);
}

void LineHang::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_lineHangBehaviorDesc = {LineHang::Create, LineHang::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
