/* Player::Behavior::Grind (class name from RTTI): the player grinds along a rail. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorGrind.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerHistory.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/Weapon/WeaponBase.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

/* The distance from the rail within which a grind starts, how far to the side the search for a rail
 * to switch to is centred, and its radius (names inferred). */
static const float s_enterRadius = MetersToUnits(0.9f);
static const float s_switchSearchDist = MetersToUnits(3.0f);
static const float s_switchSearchRadius = MetersToUnits(1.0f);

static const char *s_name = "Grind";

/* Returns from, turned halfway towards to, but by no more than half of maxAngle. When the two are
 * nearly parallel, returns to. (Name inferred.) */
static Vector3 RotateToward(const Vector3 &from, const Vector3 &to, float maxAngle) {
    Vector3 axis;
    axis = Cross(from, to);
    if (IsNearZero(axis)) {
        return to;
    }
    float angle = AngleBetween(&from, &to);
    if (angle > maxAngle) {
        angle = maxAngle;
    }
    Matrix34 rot = AxisAngleToMatrix(axis.Normalized(), 0.5f * angle);
    return rot * from;
}

Grind::Grind(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, Type::Grind) {}

Grind::~Grind() {}

bool Grind::CanInitialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsGrind &grindArgs = dynamic_cast<const InitializeArgsGrind &>(args);
    Vector3 railPos;
    Vector3 railForward;
    Vector3 railUp;
    grindArgs.m_path.GetTransform(&railPos, &railForward, &railUp);

    Vector3 toRail(railPos - m_player->m_position);
    if (Dot(railUp, toRail) >= 0.0f) {
        PlayerHistoryRecord *prev = m_player->GetHistoryRecord(1);
        Vector3 prevToRail(railPos - prev->position);
        if (Dot(railUp, prevToRail) >= 0.0f) {
            return false;
        }
    }

    if (Dot(m_player->m_velocity, railUp) > 0.01f) {
        return false;
    }

    return !(toRail.LengthSquared() > s_enterRadius * s_enterRadius);
}

void Grind::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsGrind &grindArgs = static_cast<const InitializeArgsGrind &>(args);
    m_rail = grindArgs.m_path;
    m_rail.SetRotationBlend(true);
    m_speed = m_player->m_velocity.Length();
    m_flags.Clear();
    m_flags.Set(FLAG_FORWARD);
    m_jumpPos.Clear();
    m_pathUp = m_player->GetUp();
    m_rail.GetTransform(0, &m_forward, 0);
    m_player->m_velocity = m_forward * m_speed;
    m_player->m_status.Set(PlayerStatus::Grind);
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_status.Set(PlayerStatus::AimWithBody);
    m_player->m_status.Set(PlayerStatus::AimToSide);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_GRIND, 10.0f);
    m_player->m_motion->SetMotionParameter(1.0f);
    m_player->m_motionEventHandler = boost::bind(&Grind::OnMotionEvent, this, _1);
    m_mode = MODE_START;
    m_player->m_motion->SetLookAtTarget(true);
    m_player->m_effect->StartGrind();
}

void Grind::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Grind);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::AimWithBody);
    m_player->m_status.Reset(PlayerStatus::AimToSide);
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPathUntilLeft);
    m_rail.Reset();
    float zero = DegreesToRadians(0.0f);
    m_player->m_rotation.x = zero;
    m_player->m_rotation.z = zero;
    m_player->m_motionEventHandler.Clear();
    m_player->m_motion->SetLookAtTarget(false);
    m_player->m_effect->StopGrind();
}

void Grind::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case PlayerCommand::TYPE_START_ATTACK:
        m_flags.Set(FLAG_ATTACK);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_START_JUMP:
        m_flags.Set(FLAG_JUMP);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_START_ACTION:
        if (!m_player->m_status.Test(PlayerStatus::HoldObject)) {
            m_flags.Set(FLAG_ACTION);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_THROW:
        m_flags.Set(FLAG_THROW);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_LAUNCH:
    case CharCommand::TYPE_SET_POSITION:
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_SET_ANGLE:
        if (m_rail.IsValid()) {
            SetAngleCommand *angleCmd = static_cast<SetAngleCommand *>(command);
            m_player->m_rotation = angleCmd->m_angles;
            m_rail.AlignToPlayer();
            m_rail.GetTransform(0, &m_forward, 0);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_CLR_VELOCITY:
        m_speed = 0.0f;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_SET_VELOCITY: {
        SetVelocityCommand *velCmd = static_cast<SetVelocityCommand *>(command);
        m_speed = velCmd->m_velocity.Length();
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    }
}

void Grind::Update(float dt) {
    if (!m_rail.IsValid() || !m_rail.Move(dt * m_speed)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        MoveWithCollision(m_player, 0);
        return;
    }

    bool playing = false;
    switch (m_mode) {
    case MODE_START:
        m_player->m_motion->SetMotion(PlayerMotion::STATE_GRIND, 10.0f);
        m_mode = MODE_GRIND;
        /* fall through */
    case MODE_GRIND:
        if (m_rail.GetKind() == Path::KIND_GRIND_DAMAGE) {
            m_player->ReceiveCommand(new DamageCommand(1.0f, 4));
        }
        playing = true;
        if (m_flags.Test(FLAG_FLIPPING)) {
            m_mode = MODE_FLIP;
            m_rail.GetTransform(0, &m_forward, &m_pathUp);
        } else if (m_flags.Test(FLAG_JUMP)) {
            if (TrySwitchRail()) {
                break;
            }
            Vector3 jumpUp;
            if (m_rail.IsValid()) {
                m_rail.GetTransform(0, 0, &jumpUp);
            } else {
                jumpUp = m_player->GetUp();
            }
            SplitVector(&m_player->m_velocity, 0, m_player->m_velocity, m_forward);
            m_player->m_executer->ChangeBehavior(InitializeArgsJump(jumpUp));
            return;
        } else if (m_flags.Test(FLAG_ACTION)) {
            if (TrySwitchRail()) {
                break;
            }
            m_flags.Flip(FLAG_FORWARD);
            m_speed += 50.0f;
        } else if (m_flags.Test(FLAG_ATTACK)) {
            m_flags.Reset(FLAG_ATTACK);
            if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
                switch (m_player->m_weapon->GetType()) {
                case Weapon::Type::Stick:
                    m_player->m_motion->SetMotion(PlayerMotion::STATE_GRIND_ATTACK, 2.0f);
                    m_flags.Reset(FLAG_BLOW_ENDED);
                    m_flags.Set(FLAG_WITH_WEAPON);
                    m_mode = MODE_ATTACK;
                    break;
                }
            }
        } else if (m_flags.Test(FLAG_THROW)) {
            m_flags.Reset(FLAG_THROW);
            m_player->m_motion->SetMotion(PlayerMotion::STATE_GRIND_THROW, 0.0f);
            m_player->m_status.Reset(PlayerStatus::PickupFinished);
            m_mode = MODE_THROW;
            break;
        }
        UpdateTransform(dt);
        UpdateSpeed(dt);
        if (m_flags.Test(FLAG_FORWARD)) {
            m_player->m_motion->SetMotionParameter(1.0f);
        } else {
            m_player->m_motion->SetMotionParameter(-1.0f);
        }
        break;
    case MODE_FLIP:
        UpdateTransform(dt);
        if (!m_flags.Test(FLAG_FLIPPING)) {
            m_mode = MODE_START;
            m_jumpPos.Clear();
        }
        break;
    case MODE_SWITCH_RAIL:
        UpdateRailSwitch(dt);
        break;
    case MODE_THROW:
        UpdateTransform(dt);
        if (m_flags.Test(FLAG_RELEASE_OBJECT)) {
            ThrowHeldObject(m_player);
            m_flags.Reset(FLAG_RELEASE_OBJECT);
        }
        if (IsMotionEnd(m_player)) {
            ThrowHeldObject(m_player);
            m_mode = MODE_START;
        }
        break;
    case MODE_ATTACK:
        playing = true;
        if (IsMotionEnd(m_player)) {
            m_mode = MODE_START;
        }
        if (m_flags.Test(FLAG_WITH_WEAPON) && !m_player->m_status.Test(PlayerStatus::HasWeapon)) {
            m_flags.Reset(FLAG_WITH_WEAPON);
            m_mode = MODE_START;
        } else if (m_flags.Test(FLAG_BLOW_ENDED)) {
            if (!m_flags.Test(FLAG_ATTACK)) {
                m_mode = MODE_START;
            }
            m_flags.Reset(FLAG_ATTACK);
            m_flags.Reset(FLAG_BLOW_ENDED);
        }
        UpdateTransform(dt);
        break;
    }

    MoveWithCollision(m_player, 0);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    if (!IsNearZero(dt)) {
        m_player->m_velocity = m_forward * m_speed;
    }
    m_flags.Reset(FLAG_FLIPPING);
    m_flags.Reset(FLAG_JUMP);
    m_flags.Reset(FLAG_ACTION);
    m_player->m_effect->SetGrindPlaying(playing);
}

Path Grind::FindSwitchRail(RelativeDirection *side) {
    if (m_player->m_status.Test(PlayerStatus::HasInput)) {
        Vector3 localDir;
        switch (GetRelativeDirection(m_player, m_player->m_inputVector)) {
        case DIRECTION_RIGHT:
            localDir = Vector3(1.0f, 0.0f, 0.0f);
            if (side) {
                *side = DIRECTION_RIGHT;
            }
            break;
        case DIRECTION_LEFT:
            localDir = Vector3(-1.0f, 0.0f, 0.0f);
            if (side) {
                *side = DIRECTION_LEFT;
            }
            break;
        default:
            return Path();
        }

        Vector3 probePos(
            m_player->m_position +
            m_player->TransformDirection(Vector3(0.0f, -1.0f, 0.0f) * m_player->GetRadius() +
                                         localDir * s_switchSearchDist));
        Path candidate;
        Path::Kind railKind = candidate.SearchAt(m_player, probePos, m_player->GetForward(),
                                                 s_switchSearchRadius, false);
        if (railKind == Path::KIND_GRIND || railKind == Path::KIND_GRIND_DAMAGE) {
            return candidate;
        }
    }
    return Path();
}

void Grind::OnMotionEvent(MotionEventArgs &args) {
    switch (args.eventId) {
    case MOTION_EVENT_FLIP_WINDOW:
        m_flags.Set(FLAG_FLIPPING);
        break;
    case MOTION_EVENT_ATTRIBUTE:
        switch (*static_cast<int *>(args.payload)) {
        case MOTION_ATTRIBUTE_ACTION:
            m_flags.Set(FLAG_BLOW_ENDED);
            break;
        case MOTION_ATTRIBUTE_RELEASE_OBJECT:
            m_flags.Set(FLAG_RELEASE_OBJECT);
            break;
        }
        break;
    }
}

void Grind::UpdateTransform(float dt) {
    Vector3 railPos;
    Vector3 railForward;
    Vector3 railUp;
    m_rail.GetTransform(&railPos, &railForward, &railUp);
    m_jumpPos += m_player->m_rootMove;
    if (m_mode != MODE_FLIP) {
        float maxAngle = dt * DegreesToRadians(360.0f);
        m_pathUp = RotateToward(m_pathUp, railUp, maxAngle);
        m_forward = RotateToward(m_forward, railForward, maxAngle);
        Vector3 side(Cross(m_forward, m_pathUp));
        m_pathUp.Normalize();
        m_forward = Cross(m_pathUp, side).Normalized();
    }
    railPos += m_pathUp * m_player->GetRadius();
    m_player->m_position = railPos + m_jumpPos;
    m_player->m_rotation = ForwardUpToRotationZXY(m_forward, m_pathUp);
}

void Grind::UpdateRailSwitch(float dt) {
    Vector3 railPos;
    Vector3 railUp;
    m_rail.GetTransform(&railPos, &m_forward, &railUp);
    m_switchStartPos += railPos - m_switchTargetPos;
    m_switchTargetPos = railPos;

    const float duration = 0.47f;
    float nextTimer = m_switchTimer + dt;
    if (nextTimer > duration) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_GRIND, 10.0f);
        if (m_flags.Test(FLAG_FORWARD)) {
            m_player->m_motion->SetMotionParameter(1.0f);
        } else {
            m_player->m_motion->SetMotionParameter(-1.0f);
        }
        m_mode = MODE_START;
    } else {
        m_switchTimer = nextTimer;
        float t = m_switchTimer / duration;
        railPos = GetParabolaPosition(m_switchStartPos, railPos, m_player->m_up * -80.0f, t);
    }

    m_player->m_position = railPos + m_pathUp * m_player->GetRadius();
    m_player->m_rotation = ForwardUpToRotationZXY(m_forward, m_pathUp);
}

void Grind::UpdateSpeed(float dt) {
    if (m_player->m_status.Test(PlayerStatus::HasWeapon) && m_player->m_weapon->HasFired()) {
        boost::shared_ptr<Weapon::WeaponBase> weapon = m_player->m_weapon->GetWeapon();
        float brake = 0.0f;
        if (weapon) {
            brake = weapon->GetShootBrake();
        }
        m_speed *= 1.0f - brake;
    }
    if (!m_player->m_status.Test(PlayerStatus::IgnoreAccel)) {
        float slope = Dot(m_player->m_up, m_forward);
        if (slope >= 0.0f) {
            m_speed -= dt * (100.0f * slope);
        } else {
            m_speed -= dt * (40.0f * slope);
        }
        if (m_speed > 360.0f) {
            m_speed -= 100.0f * dt;
            m_speed = m_speed > 360.0f ? m_speed : 360.0f;
        }
        m_speed = m_speed > 10.0f ? m_speed : 10.0f;
    }
}

bool Grind::TrySwitchRail() {
    RelativeDirection side;
    Path nextRail = FindSwitchRail(&side);
    if (nextRail.IsValid()) {
        m_rail.GetTransform(&m_switchStartPos, 0, 0);
        m_rail = nextRail;
        m_rail.GetTransform(&m_switchTargetPos, 0, 0);
        m_mode = MODE_SWITCH_RAIL;
        m_switchTimer = 0.0f;
        m_player->m_motion->SetMotion(PlayerMotion::STATE_RAIL_SWITCH, 2.0f);
        float parameter = (side == DIRECTION_RIGHT) ? 1.0f : -1.0f;
        m_flags.Set(FLAG_FORWARD);
        m_player->m_motion->SetMotionParameter(parameter);
        return true;
    }
    return false;
}

void Grind::PrintDebug() {}

Behavior *Grind::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Grind(player);
}

void Grind::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_grindBehaviorDesc = {Grind::Create, Grind::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
