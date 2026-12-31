/* Player::Behavior::LineHang (class name from RTTI): the player hangs on a line and moves along it.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorLineHang.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerHistory.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/SoundBase.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Common/CharacterTable.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include <cmath>

using Sonicteam::System::Geometry::Line;

namespace {

/* The place of the hands relative to the player on a horizontal and on a vertical line (names
 * inferred). */
const float s_horizontalUpOffset = MetersToUnits(0.6f);
const float s_horizontalForwardOffset = MetersToUnits(0.05f);
const float s_verticalUpOffset = MetersToUnits(0.4f);
const float s_verticalForwardOffset = MetersToUnits(0.0f);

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
    if (!IsBetweenSegmentEnds(seg.get(), &m_player->m_position)) {
        return false;
    }
    Mode mode = GetHangMode(hangArgs.m_line);
    Vector3 closest(GetClosestPointOnSegment(seg.get(), &m_player->m_position));
    if (mode == MODE_HORIZONTAL) {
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
    m_mode = GetHangMode(m_line);
    if (m_mode == MODE_HORIZONTAL) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_HANG, 2.0f);
    } else {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_VERTICAL_HANG, 2.0f);
        m_player->m_status.Set(PlayerStatus::InputWithoutCamera);
    }
    m_player->m_velocity.Clear();
    if (previousId == Type::Stream) {
        EnterStream();
    }
    m_streamUp = m_player->m_up;
    if (!m_charInfo.expired()) {
        boost::shared_ptr<CharInfo> target = m_charInfo.lock();
        target->ReceiveCommand(new RideCommand(m_player, m_player->m_position));
    }
    m_blendTimer = 0.1f;
    UpdateAnchor();
    m_player->m_sound->PlaySound(0x14);
    Vibration::Start(0xA, m_player->GetUserID());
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
    case CharCommand::TYPE_ACCELERATE_INPUT:
        if (!m_charInfo.expired()) {
            boost::shared_ptr<CharInfo> target = m_charInfo.lock();
            if (target) {
                AccelerateInputCommand *accelCmd = static_cast<AccelerateInputCommand *>(command);
                target->ReceiveCommand(new AccelerateInputCommand(accelCmd->m_input, 4));
            }
        }
        break;
    case CharCommand::TYPE_ACCELERATE: {
        AccelerateCommand *accelCmd = static_cast<AccelerateCommand *>(command);
        if (IsNearZero(accelCmd->m_acceleration)) {
            m_streamUp = m_player->m_worldUp;
        } else {
            m_streamUp = -accelCmd->m_acceleration.Normalized();
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case PlayerCommand::TYPE_START_JUMP:
        if (m_player->m_status.Test(PlayerStatus::Stream)) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Stream));
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    case PlayerCommand::TYPE_START_ACTION:
        switch (m_mode) {
        case MODE_VERTICAL:
            m_flags.Set(FLAG_ACTION_HELD);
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
    case PlayerCommand::TYPE_END_ACTION:
        m_flags.Reset(FLAG_ACTION_HELD);
        break;
    case PlayerCommand::TYPE_TOUCH_LINE: {
        TouchLineCommand *touchCmd = static_cast<TouchLineCommand *>(command);
        if (m_charInfo.lock() == touchCmd->m_charInfo.lock()) {
            m_line = touchCmd->m_line;
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case PlayerCommand::TYPE_STREAM: {
        StreamCommand *streamCmd = static_cast<StreamCommand *>(command);
        if (streamCmd->m_enable != 0) {
            EnterStream();
        } else {
            LeaveStream();
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    }
}

void LineHang::Update(float dt) {
    UpdateAnchor();
    switch (m_mode) {
    case MODE_HORIZONTAL:
        UpdateHorizontalHang(dt);
        break;
    case MODE_VERTICAL:
        UpdateVerticalHang(dt);
        break;
    }
    if (!IsNearZero(dt)) {
        m_player->m_velocity = (m_player->m_position - m_player->m_previousPosition) * (1.0f / dt);
    }
}

void LineHang::UpdateHorizontalHang(float dt) {
    if (m_player->m_status.Test(PlayerStatus::Stream)) {
        m_player->m_up = m_streamUp;
        if (m_player->m_motion->GetMotionState() != PlayerMotion::STATE_STREAM_HANG) {
            m_player->m_motion->SetMotion(PlayerMotion::STATE_STREAM_HANG, 10.0f);
        }
    } else {
        if (m_player->m_motion->GetMotionState() != PlayerMotion::STATE_HANG) {
            m_player->m_motion->SetMotion(PlayerMotion::STATE_HANG, 10.0f);
        }
    }
    AlignToNormal(m_player, m_player->m_up);
    MoveToHangPosition(dt);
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

void LineHang::UpdateVerticalHang(float dt) {
    MoveToHangPosition(dt);
    if ((m_player->m_status.Test(PlayerStatus::HasInput) &&
         m_player->m_inputVector.LengthSquared() > 0.25f) ||
        m_flags.Test(FLAG_ACTION_HELD)) {
        Vector3 cameraForward(GetCameraForward(m_player));
        /* The original ignores the result of this call (USA (GUPE8P) 0x8008ADA0). */
        m_player->m_inputVector.Dot(cameraForward);
        if (m_player->m_inputVector.z < -0.5f) {
            m_player->m_motion->SetMotionParameter(1.0f);
        } else if (m_player->m_inputVector.z > 0.5f || m_flags.Test(FLAG_ACTION_HELD)) {
            if (m_flags.Test(FLAG_AT_LOWER_END) && m_flags.Test(FLAG_CAN_LET_GO)) {
                m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            } else {
                m_player->m_motion->SetMotionParameter(-1.0f);
                m_flags.Reset(FLAG_CAN_LET_GO);
                if (!m_flags.Test(FLAG_AT_LOWER_END)) {
                    AudioManager::Instance()->Play(SE_SD07_SLIPOFF, 0, this, SE_OPTION_RENEW, 0, 5);
                }
            }
        }
        if (std::fabs(m_player->m_inputVector.x) > 0.5f) {
            m_player->m_rotation.y -= 4.5f * dt * m_player->m_inputVector.x;
        }
    } else if (m_flags.Test(FLAG_AT_LOWER_END)) {
        m_flags.Set(FLAG_CAN_LET_GO);
    }
}

void LineHang::EnterStream() {
    m_player->m_status.Set(PlayerStatus::KeepUpVector);
    m_player->m_status.Set(PlayerStatus::Stream);
}

void LineHang::LeaveStream() {
    m_player->m_status.Reset(PlayerStatus::KeepUpVector);
    m_player->m_status.Reset(PlayerStatus::Stream);
}

LineHang::Mode LineHang::GetHangMode(const boost::weak_ptr<Line> &line) {
    boost::shared_ptr<Line> seg = line.lock();
    if (seg) {
        Vector3 dir((seg->start - seg->end).Normalized());
        if (std::fabs(Dot(dir, m_player->m_worldUp)) > 0.5f /* cos(60 degrees) */) {
            return MODE_VERTICAL;
        }
    }
    return MODE_HORIZONTAL;
}

void LineHang::UpdateAnchor() {
    boost::shared_ptr<Line> seg = m_line.lock();
    if (seg) {
        Vector3 handPos(m_player->m_position + GetHangOffset());
        m_anchorPos = GetClosestPointOnSegment(seg.get(), &handPos);
        Vector3 lowerEnd;
        if (Dot(seg->start - seg->end, m_player->m_normal) >= 0.0f) {
            lowerEnd = seg->end;
        } else {
            lowerEnd = seg->start;
        }
        if (DistanceSquared(m_anchorPos, lowerEnd) < 0.01f) {
            m_flags.Set(FLAG_AT_LOWER_END);
        } else {
            m_flags.Reset(FLAG_AT_LOWER_END);
        }
        if (m_mode == MODE_HORIZONTAL) {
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

Vector3 LineHang::GetHangOffset() {
    if (m_mode == MODE_HORIZONTAL) {
        return m_player->m_smoothNormal * s_horizontalUpOffset +
               m_player->GetForward() * s_horizontalForwardOffset;
    }
    return m_player->m_smoothNormal * s_verticalUpOffset +
           m_player->GetForward() * s_verticalForwardOffset;
}

void LineHang::MoveToHangPosition(float dt) {
    Vector3 targetPos;
    targetPos = m_anchorPos - GetHangOffset();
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
