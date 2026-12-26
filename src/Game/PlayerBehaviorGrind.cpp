/* Player::Behavior::Grind (class name from RTTI): player rail-grinding behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorGrind.h"
#include "Game/AngleConversion.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerHistory.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerUtility.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/WeaponBase.h"
#include "Game/fn_8000A950_near_zero.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

/* The distance from the rail within which a grind starts, how far to the side the search for a rail
 * to switch to is centred, and its radius (names inferred). */
static const float s_enterRadius = MetersToUnits(0.9f);
static const float s_switchSearchDist = MetersToUnits(3.0f);
static const float s_switchSearchRadius = MetersToUnits(1.0f);

static const char *s_name = "Grind";

/* Rotates from toward to by 0.5f * min(angle, maxAngle) (at most maxAngle / 2), or returns to
 * directly when from and to are nearly collinear. */
static Vector3 fn_800829E8(const Vector3 &from, const Vector3 &to, float maxAngle) {
    Vector3 axis;
    axis = Cross(from, to);
    if (axis.x * axis.x + axis.y * axis.y + axis.z * axis.z < 0.0001f) {
        return to;
    }
    float angle = fn_8040F8FC(&from, &to);
    if (angle > maxAngle) {
        angle = maxAngle;
    }
    Matrix34 rot = fn_8040FD8C(axis.Normalized(), 0.5f * angle);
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

    if (Dot(m_player->field_0x18, railUp) > 0.01f) {
        return false;
    }

    return !(toRail.LengthSquared() > s_enterRadius * s_enterRadius);
}

void Grind::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsGrind &grindArgs = static_cast<const InitializeArgsGrind &>(args);
    m_rail = grindArgs.m_path;
    m_rail.SetRotationBlend(true);
    m_speed = m_player->field_0x18.Length();
    m_flags.Clear();
    m_flags.Set(0);
    m_jumpPos.Clear();
    m_pathUp = m_player->GetUp();
    m_rail.GetTransform(0, &m_forward, 0);
    m_player->field_0x18 = m_forward * m_speed;
    m_player->m_status.Set(PlayerStatus::Grind);
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_status.Set(PlayerStatus::AimWithBody);
    m_player->m_status.Set(PlayerStatus::Lean);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_GRIND, 10.0f);
    m_player->m_motion->SetMotionParameter(1.0f);
    m_player->m_motionEventHandler = boost::bind(&Grind::fn_800816F0, this, _1);
    m_mode = 0;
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
    m_player->m_status.Reset(PlayerStatus::Lean);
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
    case 0x102:
        m_flags.Set(5);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x104:
        m_flags.Set(2);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x106:
        if (!m_player->m_status.Test(PlayerStatus::HoldObject)) {
            m_flags.Set(3);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x11E:
        m_flags.Set(4);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 2:
    case 0x121:
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 3:
        if (m_rail.IsValid()) {
            SetAngleCommand *angleCmd = static_cast<SetAngleCommand *>(command);
            m_player->m_rotation = angleCmd->m_angles;
            m_rail.AlignToPlayer();
            m_rail.GetTransform(0, &m_forward, 0);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 4:
        m_speed = 0.0f;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 5: {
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
    case 0:
        m_player->m_motion->SetMotion(PlayerMotion::STATE_GRIND, 10.0f);
        m_mode = 1;
        /* fall through */
    case 1:
        if (m_rail.GetKind() == Path::KIND_GRIND_DAMAGE) {
            m_player->ReceiveCommand(new DamageCommand(1.0f, 4));
        }
        playing = true;
        if (m_flags.Test(1)) {
            m_mode = 2;
            m_rail.GetTransform(0, &m_forward, &m_pathUp);
        } else if (m_flags.Test(2)) {
            if (fn_80081080()) {
                break;
            }
            Vector3 jumpUp;
            if (m_rail.IsValid()) {
                m_rail.GetTransform(0, 0, &jumpUp);
            } else {
                jumpUp = m_player->GetUp();
            }
            fn_8040F990(&m_player->field_0x18, 0, m_player->field_0x18, m_forward);
            m_player->m_executer->ChangeBehavior(InitializeArgsJump(jumpUp));
            return;
        } else if (m_flags.Test(3)) {
            if (fn_80081080()) {
                break;
            }
            m_flags.Flip(0);
            m_speed += 50.0f;
        } else if (m_flags.Test(5)) {
            m_flags.Reset(5);
            if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
                switch (m_player->m_weapon->UnkSlot6()) {
                case Weapon::Type::Stick:
                    m_player->m_motion->SetMotion(PlayerMotion::STATE_GRIND_ATTACK, 2.0f);
                    m_flags.Reset(6);
                    m_flags.Set(8);
                    m_mode = 5;
                    break;
                }
            }
        } else if (m_flags.Test(4)) {
            m_flags.Reset(4);
            m_player->m_motion->SetMotion(PlayerMotion::STATE_GRIND_THROW, 0.0f);
            m_player->m_status.Reset(PlayerStatus::PickupFinished);
            m_mode = 4;
            break;
        }
        fn_8008156C(dt);
        fn_8008121C(dt);
        if (m_flags.Test(0)) {
            m_player->m_motion->SetMotionParameter(1.0f);
        } else {
            m_player->m_motion->SetMotionParameter(-1.0f);
        }
        break;
    case 2:
        fn_8008156C(dt);
        if (!m_flags.Test(1)) {
            m_mode = 0;
            m_jumpPos.Clear();
        }
        break;
    case 3:
        fn_800813D8(dt);
        break;
    case 4:
        fn_8008156C(dt);
        if (m_flags.Test(7)) {
            ThrowHeldObject(m_player);
            m_flags.Reset(7);
        }
        if (IsMotionEnd(m_player)) {
            ThrowHeldObject(m_player);
            m_mode = 0;
        }
        break;
    case 5:
        playing = true;
        if (IsMotionEnd(m_player)) {
            m_mode = 0;
        }
        if (m_flags.Test(8) && !m_player->m_status.Test(PlayerStatus::HasWeapon)) {
            m_flags.Reset(8);
            m_mode = 0;
        } else if (m_flags.Test(6)) {
            if (!m_flags.Test(5)) {
                m_mode = 0;
            }
            m_flags.Reset(5);
            m_flags.Reset(6);
        }
        fn_8008156C(dt);
        break;
    }

    MoveWithCollision(m_player, 0);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    if (!fn_8000A950(dt)) {
        m_player->field_0x18 = m_forward * m_speed;
    }
    m_flags.Reset(1);
    m_flags.Reset(2);
    m_flags.Reset(3);
    m_player->m_effect->SetGrindPlaying(playing);
}

Path Grind::fn_80081788(RelativeDirection *side) {
    if (m_player->m_status.Test(PlayerStatus::HasInput)) {
        Vector3 localDir;
        switch (GetRelativeDirection(m_player, m_player->m_inputVector)) {
        case DIRECTION_RIGHT:
            localDir = Vector3(1.0f, 0.0f, 0.0f);
            if (side != 0) {
                *side = DIRECTION_RIGHT;
            }
            break;
        case DIRECTION_LEFT:
            localDir = Vector3(-1.0f, 0.0f, 0.0f);
            if (side != 0) {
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

void Grind::fn_800816F0(MotionEventArgs &args) {
    switch (args.eventId) {
    case 0xD003:
        m_flags.Set(1);
        break;
    case 0x5000:
        switch (*static_cast<int *>(args.payload)) {
        case 1:
            m_flags.Set(6);
            break;
        case 3:
            m_flags.Set(7);
            break;
        }
        break;
    }
}

void Grind::fn_8008156C(float dt) {
    Vector3 railPos;
    Vector3 railForward;
    Vector3 railUp;
    m_rail.GetTransform(&railPos, &railForward, &railUp);
    m_jumpPos += m_player->m_rootMove;
    if (m_mode != 2) {
        float maxAngle = dt * DegreesToRadians(360.0f);
        m_pathUp = fn_800829E8(m_pathUp, railUp, maxAngle);
        m_forward = fn_800829E8(m_forward, railForward, maxAngle);
        Vector3 side(Cross(m_forward, m_pathUp));
        m_pathUp.Normalize();
        m_forward = Cross(m_pathUp, side).Normalized();
    }
    railPos += m_pathUp * m_player->GetRadius();
    m_player->m_position = railPos + m_jumpPos;
    m_player->m_rotation = fn_8040F364(m_forward, m_pathUp);
}

void Grind::fn_800813D8(float dt) {
    Vector3 railPos;
    Vector3 railUp;
    m_rail.GetTransform(&railPos, &m_forward, &railUp);
    m_switchStartPos += railPos - m_switchTargetPos;
    m_switchTargetPos = railPos;

    const float duration = 0.47f;
    float nextTimer = m_switchTimer + dt;
    if (nextTimer > duration) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_GRIND, 10.0f);
        if (m_flags.Test(0)) {
            m_player->m_motion->SetMotionParameter(1.0f);
        } else {
            m_player->m_motion->SetMotionParameter(-1.0f);
        }
        m_mode = 0;
    } else {
        m_switchTimer = nextTimer;
        float t = m_switchTimer / duration;
        railPos = GetParabolaPosition(m_switchStartPos, railPos, m_player->m_up * -80.0f, t);
    }

    m_player->m_position = railPos + m_pathUp * m_player->GetRadius();
    m_player->m_rotation = fn_8040F364(m_forward, m_pathUp);
}

void Grind::fn_8008121C(float dt) {
    if (m_player->m_status.Test(PlayerStatus::HasWeapon) && m_player->m_weapon->UnkSlot17()) {
        boost::shared_ptr<Weapon::WeaponBase> weapon = m_player->m_weapon->fn_800813B8();
        float drag = 0.0f;
        if (weapon.get() != 0) {
            drag = weapon->fn_8005CEB0();
        }
        m_speed *= 1.0f - drag;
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

bool Grind::fn_80081080() {
    RelativeDirection side;
    Path nextRail = fn_80081788(&side);
    if (nextRail.IsValid()) {
        m_rail.GetTransform(&m_switchStartPos, 0, 0);
        m_rail = nextRail;
        m_rail.GetTransform(&m_switchTargetPos, 0, 0);
        m_mode = 3;
        m_switchTimer = 0.0f;
        m_player->m_motion->SetMotion(PlayerMotion::STATE_RAIL_SWITCH, 2.0f);
        float rate = (side == DIRECTION_RIGHT) ? 1.0f : -1.0f;
        m_flags.Set(0);
        m_player->m_motion->SetMotionParameter(rate);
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
