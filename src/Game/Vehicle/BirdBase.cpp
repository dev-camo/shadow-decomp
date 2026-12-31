/* Vehicle::BirdBase::BirdBase, the base class of the flying vehicles (class described in
 * BirdBase.h). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to its attack object and to m_vehicleAttack are boost::function objects
 * built with boost::bind(&BirdBase::method, this, _1); their manager, invoker and copy functions
 * come from the boost headers. */
#include <cmath>
#include "Game/Vehicle/BirdBase.h"
#include "Game/Vehicle/AirWingCamera.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Math/MinMax.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Vehicle/VehicleEffect.h"
#include "Game/Vehicle/VehicleResource.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/SafeAcos.h"
#include "Game/Vehicle/VehicleCollision.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace Vehicle {
namespace BirdBase {

BirdBase::BirdBase(Kind::Id kind, const BirdBaseParams *params)
    : TVehicleBase(kind), m_params(params) {
    m_model = 0;
    m_camera = 0;
    m_vehicleAttack.SetVehicle(this);
    m_pathRotation.Clear();
    m_pathOffset.Clear();
    m_pathVelocity.Clear();
    m_pathAccel.Clear();
    m_pathReturnTimer = 0.0f;
    m_damageCooldown = 0.0f;
    m_state = STATE_IDLE;
    m_substate = 0;
}

BirdBase::~BirdBase() {
    if (m_camera) {
        delete m_camera;
        m_camera = 0;
    }
}

void BirdBase::OnCommand(CharCommand *command) {
    if (!(command->m_flags & CharCommand::FLAG_RECEIVED)) {
        switch (command->m_type) {
        case CharCommand::TYPE_ACCELERATE_INPUT:
            if (m_flags.Test(FLAG_CAN_STEER) && !m_flags.Test(FLAG_NO_INPUT)) {
                m_steerInput += static_cast<AccelerateInputCommand *>(command)->m_input;
                m_flags.Set(FLAG_HAS_STEER_INPUT);
                m_flags.Reset(FLAG_AUTO_LEVEL);
                command->m_flags |= CharCommand::FLAG_RECEIVED;
            }
            break;
        case CharCommand::TYPE_CLR_VELOCITY:
            m_pathVelocity.Clear();
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        case CharCommand::TYPE_SET_VELOCITY: /* the velocity is given in the path's frame */
            m_pathVelocity =
                GetInversePathFrame() * static_cast<SetVelocityCommand *>(command)->m_velocity;
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        case CharCommand::TYPE_DAMAGE: {
            DamageCommand *damage = static_cast<DamageCommand *>(command);

            ApplyDamage(damage->m_damage, &m_position, &damage->m_direction);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        }
        case CharCommand::TYPE_CONTROL_VEHICLE:
            switch (static_cast<ControlVehicleCommand *>(command)->m_control) {
            case ControlVehicleCommand::CONTROL_GET_OFF:
                MakeDriverJump(0);
                command->m_flags |= CharCommand::FLAG_RECEIVED;
                break;
            case ControlVehicleCommand::CONTROL_JUMP_PRESSED:
                m_flags.Set(FLAG_BOOST);
                command->m_flags |= CharCommand::FLAG_RECEIVED;
                break;
            case ControlVehicleCommand::CONTROL_JUMP_RELEASED:
                m_flags.Reset(FLAG_BOOST);
                command->m_flags |= CharCommand::FLAG_RECEIVED;
                break;
            case ControlVehicleCommand::CONTROL_ACTION_PRESSED:
                MakeDriverJump(0);
                command->m_flags |= CharCommand::FLAG_RECEIVED;
                break;
            }
            break;
        }

        if (!(command->m_flags & CharCommand::FLAG_RECEIVED)) {
            ForwardCommandToDriver(command);
        }
    }
}

void BirdBase::OnCollision(CollisionEventArgs &args) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    CollisionDetail *detail = args.result->GetDetail();
    Vector3 normal(detail->GetNormal());
    Vector3 point(detail->GetPoint());

    if (m_attackColli && manager->HasDamageCallback(args.result)) {
        /* The payload is the hit's normal, which OnHitBefore and OnHitAfter read from
         * AttackCallbackParam::m_payload while this call runs. */
        manager->RunAttackCallbacks(m_attackColli, args.result, &normal);
    } else {
        ApplyImpactDamage(&point, &normal, m_params->impactDamageScale);
    }
}

void BirdBase::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    TVehicleBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
    m_prevPosition = m_position;
}

void BirdBase::Update(float dt) {
    if (m_damageCooldown > 0.0f) {
        m_model->StartBlink();
        m_damageCooldown -= dt;
        if (m_damageCooldown <= 0.0f) {
            m_damageCooldown = 0.0f;
            m_model->StopBlink();
        }
    }

    switch (m_state) {
    case STATE_IDLE:
        m_flags.Reset(FLAG_AUTO_LEVEL);
        break;
    case STATE_JOIN_PATH:
        UpdateJoinPath(dt);
        break;
    case STATE_FLY:
        UpdateFly(dt);
        break;
    case STATE_STOP:
        UpdateStop(dt);
        break;
    case STATE_DESTROYED:
        switch (m_substate) {
        case 0:
            if (m_vehicleEffect) {
                /* m_vehicleEffect always holds the Vehicle::Effect task (see TVehicleBase). */
                static_cast<Effect *>(m_vehicleEffect)
                    ->PlayDestroyedEffect(m_model->GetFrameMatrix(0));
            }
            m_flags.Reset(FLAG_WORLD_COLLISION);
            m_flags.Reset(FLAG_PULL_TO_PATH);
            NextStep();
            break;
        case 1:
            Finish();
            break;
        }
        break;
    }

    CheckNoInput();
    if (m_flags.Test(FLAG_PULL_TO_PATH)) {
        ApplyPathPull(dt);
    }
    UpdateRotation(dt);
    if (m_flags.Test(FLAG_ON_PATH)) {
        UpdatePathFlight(dt);
    } else {
        UpdateFreeFlight(dt);
    }

    if (m_flags.Test(FLAG_WORLD_COLLISION)) {
        Vector3 position(m_prevPosition);
        Vector3 movement(m_position - m_prevPosition);
        if (MoveSphereWithCollision(this, &position, &movement, &m_sweepFlags,
                                    m_params->worldCollisionRadius, 0)) {
            m_position = position;
            if (!IsNearZero(dt)) {
                m_velocity = movement * (1.0f / dt);
            }
            if (m_flags.Test(FLAG_ON_PATH)) {
                EnterPathFlight();
            }
            if (m_flags.Test(FLAG_DESTROY_ON_HIT)) {
                m_state = STATE_DESTROYED;
                m_substate = 0;
            }
        } else {
            m_position = position;
        }
    }

    m_model->SetTransform(&m_position, &m_rotation);
    m_model->Update(dt);
    PickUpWeapons(this, m_vehicleAttack.GetCollision());
    m_pathAccel.Clear();
    m_acceleration.Clear();
    m_steerInput.Clear();
    m_prevPosition = m_position;
    m_flags.Reset(FLAG_HAS_STEER_INPUT);
    m_flags.Set(FLAG_AUTO_LEVEL);
}

void BirdBase::StartDriving(const boost::weak_ptr<CharInfo> &character) {
    TVehicleBase::StartDriving(character);
    m_state = STATE_JOIN_PATH;
    m_substate = 0;
    m_flags.Set(FLAG_LIMIT_ANGLES);
    m_flags.Set(FLAG_WORLD_COLLISION);

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    boost::shared_ptr<CharaColliBase> colli;
    colli =
        manager->CreateSphere(GetSelf(), m_params->bodyRadius, 0, CULLING_GROUP_1, 0, g_zeroVector);
    m_vehicleAttack.SetCollision(colli);
    m_vehicleAttack.SetDamageCallback(boost::bind(&BirdBase::OnDamage, this, _1));
}

void BirdBase::StopDriving() {
    TVehicleBase::StopDriving();
    m_vehicleAttack.ClearDamageCallback();
    m_vehicleAttack.ReleaseCollision();
    m_flags.Reset(FLAG_ON_PATH);
    m_flags.Reset(FLAG_CAN_STEER);
    m_flags.Reset(FLAG_CLAMP_TO_PATH);
    m_flags.Reset(FLAG_LIMIT_ANGLES);
    if (m_state == STATE_JOIN_PATH || m_state == STATE_FLY) {
        m_state = STATE_STOP;
        m_substate = 0;
    }
    if (m_camera) {
        delete m_camera;
        m_camera = 0;
    }
}

bool BirdBase::UsesInputWithoutCamera() {
    return true;
}

bool BirdBase::ProvidesDriverMotionFrame() {
    return true;
}

float BirdBase::GetDriverMotionFrame() {
    return m_model->GetMotionFrame();
}

void BirdBase::SetMaterialParam(const MaterialParam *parameters) {
    m_model->SetMaterialParam(parameters);
}

void BirdBase::UpdateJoinPath(float dt) {
    m_flags.Set(FLAG_AUTO_LEVEL);
    if (m_pathFollower.IsAttached() && !m_camera) {
        m_camera = new AirWingCamera(&m_position, &m_pathFollower);
    }

    switch (m_substate) {
    case 0:
        m_flags.Reset(FLAG_DESTROY_ON_HIT);
        m_pathPullAccel = m_params->baseAccel;
        if (m_pathFollower.AttachNearest(m_position)) {
            m_model->ChangeState(BirdModelBase::STATE_FLY);
            m_flags.Set(FLAG_PULL_TO_PATH);
            NextStep();
        }
        break;
    case 1: {
        m_pathFollower.AttachAtPosition(&m_position);
        Vector3 point;
        m_pathFollower.GetPose(&point, 0, 0);
        if (Distance(m_position, point) < m_params->pathArriveDist && m_camera) {
            NextStep();
        }
        break;
    }
    case 2:
        EnterPathFlight();
        m_flags.Set(FLAG_CAN_STEER);
        m_flags.Set(FLAG_CLAMP_TO_PATH);
        m_flags.Reset(FLAG_PULL_TO_PATH);
        m_state = STATE_FLY;
        m_substate = 0;
        break;
    }
}

void BirdBase::UpdateFly(float dt) {
    if (m_flags.Test(FLAG_BOOST)) {
        m_forwardAccel +=
            dt * (m_params->boostAccel - m_params->baseAccel) / m_params->boostRampUpTime;
    } else {
        m_forwardAccel +=
            dt * (m_params->baseAccel - m_params->boostAccel) / m_params->boostRampDownTime;
    }
    m_forwardAccel = Clamp(m_forwardAccel, m_params->baseAccel, m_params->boostAccel);
    m_pathPullAccel = m_params->flyPathPullAccel;

    if (m_flags.Test(FLAG_HAS_STEER_INPUT) || m_flags.Test(FLAG_BOOST)) {
        m_flags.Reset(FLAG_PULL_TO_PATH);
        m_pathReturnTimer = 0.0f;
    } else if (m_params->pathReturnDelay >= 0.0f) {
        Vector3 point;
        m_pathFollower.GetPose(&point, 0, 0);
        if (Distance(m_position, point) < m_params->pathArriveDist) {
            m_flags.Reset(FLAG_PULL_TO_PATH);
        } else {
            m_pathReturnTimer += dt;
            if (m_pathReturnTimer >= m_params->pathReturnDelay) {
                m_pathReturnTimer = m_params->pathReturnDelay;
                m_flags.Set(FLAG_PULL_TO_PATH);
            }
        }
    }

    if (GetHealth() <= 0.0f) {
        AudioManager::Instance()->Play(SE_WV91_AWVOICE4, &m_position, 0, SE_OPTION_POSITION);
        MakeDriverJump(0);
        m_state = STATE_DESTROYED;
        m_substate = 0;
    }
}

void BirdBase::UpdateStop(float dt) {
    switch (m_substate) {
    case 0:
        m_flags.Reset(FLAG_ON_PATH);
        m_flags.Set(FLAG_DESTROY_ON_HIT);
        m_flags.Reset(FLAG_PULL_TO_PATH);
        NextStep();
        break;
    case 1:
        break;
    }
    m_forwardAccel = m_params->baseAccel;
}

void BirdBase::SetupAttack() {
    m_attackColli = CreateVehicleAttack(GetSelf(), boost::bind(&BirdBase::OnHitBefore, this, _1),
                                        boost::bind(&BirdBase::OnHitAfter, this, _1));
}

void BirdBase::Cleanup() {}

void BirdBase::ApplyDamage(float damage, const Vector3 *position, const Vector3 *direction) {
    int vibration = -1;

    if (damage >= 1.0f) {
        /* position must be non-null (unchecked, inferred precondition): LaunchEffectAtDirection
         * takes it by reference. */
        LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, *position, direction,
                                COMMON_EFFECT_VEHICLE_HIT, 0);
        if (m_damageCooldown <= 0.0f) {
            m_model->ChangeState(BirdModelBase::STATE_DAMAGE);
            AddHealth(-std::floor(damage));
            m_damageCooldown = m_params->damageCooldown;
            AudioManager::Instance()->Play(SE_WV90_AWVOICE3, &m_position, 0, SE_OPTION_POSITION);
            vibration = 4;
        }
    } else if (damage >= 0.3f) {
        vibration = 1;
    }

    if (vibration != -1 && !GetDriver().expired()) {
        Vibration::Start(vibration, GetDriver().lock()->GetUserID());
    }
}

void BirdBase::OnHitBefore(AttackCallbackParam &param) {
    float speed = m_velocity.Length();
    float damage = 0.0f;
    damage = speed / m_params->attackSpeedDivisor;
    damage = Min(damage, m_params->maxAttackDamage);
    param.m_damage = damage;

    /* The payload is the hit normal that OnCollision passes. */
    const Vector3 *normal = static_cast<const Vector3 *>(param.m_payload);
    if (normal) {
        float facing = -Dot(m_velocity.Normalized(), *normal);
        if (facing <= 0.0f) {
            param.m_damage = 0.0f;
        } else {
            param.m_damage *= facing;
        }
    }
    param.m_damage = std::floor(param.m_damage);
}

/* ATTACK_RESULT_DESTROYED (3), which OnDamage stores when GetHealth returns 0 or less, changes
 * nothing. The compiler tests the value between the two cases first (USA (GUPE8P) 0x802CAB0C) and
 * leaves a jump for the values from 3 upwards that nothing reaches (0x802CAB24). The PS2 release
 * (SLUS-21261) compares with 3 and with 1 (0x5B1884, 0x5B1890). */
void BirdBase::OnHitAfter(AttackCallbackParam &param) {
    float scale = 1.0f;

    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
        scale = m_params->impactDamageScale;
        break;
    case ATTACK_RESULT_DESTROYED:
        break;
    }
    /* The payload is the hit normal that OnCollision passes. */
    const Vector3 *normal = static_cast<const Vector3 *>(param.m_payload);
    if (normal) {
        ApplyImpactDamage(&param.m_point, normal, scale);
    }
}

void BirdBase::ApplyImpactDamage(const Vector3 *position, const Vector3 *normal, float scale) {
    /* The part of the flight direction along the hit normal. */
    Vector3 intoSurface;
    SplitVector(&intoSurface, 0, m_velocity.Normalized(), *normal);
    if (intoSurface.LengthSquared() < 0.1f) {
        return;
    }

    float speed = m_velocity.Length();
    float ratio = 0.0f;
    ratio = speed / m_params->impactSpeedDivisor;
    ratio = Min(ratio, m_params->maxImpactDamage);
    float scaled = ratio;

    float facing = -Dot(intoSurface, *normal);
    scaled *= scale;
    if (facing <= 0.0f) {
        scaled = 0.0f;
    } else {
        scaled *= facing;
    }
    ApplyDamage(scaled, position, normal);
}

void BirdBase::OnDamage(AttackCallbackParam &param) {
    ApplyDamage(param.m_damage, &param.m_point, &param.m_normal);
    if (GetHealth() <= 0.0f) {
        param.m_result = ATTACK_RESULT_DESTROYED;
    } else {
        param.m_result = ATTACK_RESULT_DAMAGED;
    }
}

void BirdBase::UpdateFreeFlight(float dt) {
    Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = RotateZ(forward, m_rotation.z);
    forward = RotateX(forward, m_rotation.x);
    forward = RotateY(forward, m_rotation.y);
    m_acceleration += forward * m_forwardAccel;
    IntegrateMotion(&m_position, &m_velocity, &m_acceleration, m_params->drag, dt);
    if (m_flags.Test(FLAG_CLAMP_TO_PATH)) {
        ClampToPath();
    }
}

void BirdBase::UpdatePathFlight(float dt) {
    Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = RotateZ(forward, m_pathRotation.z);
    forward = RotateX(forward, m_pathRotation.x);
    forward = RotateY(forward, m_pathRotation.y);
    m_pathAccel += forward * m_forwardAccel;

    if (m_pathFollower.IsAttached()) {
        float speed = -1.0f;
        if (IsInputIgnored()) {
            speed = m_pathVelocity.Length();
        }
        IntegrateMotion(&m_pathOffset, &m_pathVelocity, &m_pathAccel, m_params->drag, dt);
        if (speed >= 0.0f) {
            m_pathVelocity = m_pathVelocity.Normalized() * speed;
        }

        if (m_flags.Test(FLAG_CLAMP_TO_PATH)) {
            if (m_pathOffset.x < -m_params->maxPathOffset) {
                m_pathOffset.x = -m_params->maxPathOffset;
            } else if (m_pathOffset.x > m_params->maxPathOffset) {
                m_pathOffset.x = m_params->maxPathOffset;
            }
            if (m_pathOffset.y < -m_params->maxPathOffset) {
                m_pathOffset.y = -m_params->maxPathOffset;
            } else if (m_pathOffset.y > m_params->maxPathOffset) {
                m_pathOffset.y = m_params->maxPathOffset;
            }
        }

        bool attached = m_pathFollower.Advance(-m_pathOffset.z * m_params->pathAdvanceScale);
        Vector3 point;
        Vector3 pathForward;
        Vector3 pathUp;
        m_pathFollower.GetPose(&point, &pathForward, &pathUp);
        Angle3 pathRotation = ForwardUpToRotationZXY(pathForward, pathUp);
        Vector3 offset(m_pathOffset.x, m_pathOffset.y, 0.0f);
        offset = RotateZ(offset, pathRotation.z);
        offset = RotateX(offset, pathRotation.x);
        offset = RotateY(offset, pathRotation.y);
        m_pathOffset.z = 0.0f;
        m_position = point + offset;
        if (!attached) {
            MakeDriverJump(0);
            return;
        }
        if (!IsNearZero(dt)) {
            m_velocity = (m_position - m_prevPosition) * (1.0f / dt);
        }
    }
}

Matrix34 BirdBase::GetInversePathFrame() {
    m_pathFollower.AttachAtPosition(&m_position);
    Vector3 point;
    Vector3 forward;
    Vector3 up;
    m_pathFollower.GetPose(&point, &forward, &up);
    Angle3 rotation = ForwardUpToRotationZXY(forward, up);
    Matrix34 frame = g_identityMatrix;
    frame.RotateY(rotation.y);
    frame.RotateX(rotation.x);
    frame.RotateZ(rotation.z);
    return frame.Inverse();
}

void BirdBase::EnterPathFlight() {
    m_flags.Set(FLAG_ON_PATH);
    Matrix34 toPath(GetInversePathFrame());
    Vector3 point;
    m_pathFollower.GetPose(&point, 0, 0);
    m_pathOffset = m_position - point;
    m_pathOffset = toPath * m_pathOffset;
    m_pathVelocity = toPath * m_velocity;
    toPath.RotateY(m_rotation.y);
    toPath.RotateX(m_rotation.x);
    toPath.RotateZ(m_rotation.z);
    m_pathRotation = ForwardUpToRotationZXY(toPath * Vector3(0.0f, 0.0f, -1.0f),
                                            toPath * Vector3(0.0f, 1.0f, 0.0f));
}

void BirdBase::ClampToPath() {
    Vector3 point;
    m_pathFollower.GetPose(&point, 0, 0);
    Vector3 offset;
    offset = m_position - point;
    if (offset.Length() > m_params->maxPathOffset) {
        m_position = offset.Normalized() * m_params->maxPathOffset + point;
    }
}

void BirdBase::ApplyPathPull(float dt) {
    if (m_flags.Test(FLAG_ON_PATH)) {
        Vector3 toward(-m_pathOffset.x, -m_pathOffset.y, 0.0f);
        toward = toward.Normalized() * m_pathPullAccel;
        m_pathAccel += toward;
        if (m_pathAccel.LengthSquared() > m_params->baseAccel * m_params->baseAccel) {
            m_pathAccel = m_pathAccel.Normalized() * m_params->baseAccel;
        }
    } else {
        m_pathFollower.AttachAtPosition(&m_position);
        Vector3 point;
        m_pathFollower.GetPose(&point, 0, 0);
        Vector3 toward;
        toward = point - m_position;
        toward = toward.Normalized() * m_pathPullAccel;
        m_acceleration += toward;
        if (m_acceleration.LengthSquared() > m_params->baseAccel * m_params->baseAccel) {
            m_acceleration = m_acceleration.Normalized() * m_params->baseAccel;
        }
    }
}

void BirdBase::UpdateRotation(float dt) {
    if (m_flags.Test(FLAG_ON_PATH)) {
        Vector3 forward;
        Vector3 up;
        m_pathFollower.GetPose(0, &forward, &up);
        Angle3 pathRotation = ForwardUpToRotationZXY(forward, up);
        Matrix34 frame = g_identityMatrix;
        frame.RotateY(pathRotation.y);
        frame.RotateX(pathRotation.x);
        frame.RotateZ(pathRotation.z);

        if (m_flags.Test(FLAG_HAS_STEER_INPUT)) {
            if (!IsNearZero(m_steerInput.x)) {
                m_pathRotation.y += dt * (-m_steerInput.x * m_params->yawRate);
            }
            if (!IsNearZero(m_steerInput.z)) {
                m_pathRotation.x += dt * (m_steerInput.z * m_params->pitchRate);
            }
        }

        if (m_flags.Test(FLAG_AUTO_LEVEL)) {
            Angle3 level;
            level.Clear();
            Vector3 heading(0.0f, 0.0f, -1.0f);
            heading = RotateX(heading, m_pathRotation.x);
            heading = RotateY(heading, m_pathRotation.y);
            float angle = SafeAcos(Dot(heading, Vector3(0.0f, 0.0f, -1.0f)));
            float t = DegreesToRadians(m_params->autoLevelDeg) / angle;
            if (t > 0.5f) {
                t = 0.5f;
            }
            m_pathRotation = SlerpRotation(&m_pathRotation, &level, ROTATE_ORDER_ZXY, t);
        }

        if (m_flags.Test(FLAG_LIMIT_ANGLES)) {
            float yLimit = ToRadians(m_params->maxYawDeg);
            float xLimit = ToRadians(m_params->maxPitchDeg);
            Angle2 unused;
            unused.Clear();
            if (m_pathRotation.x > xLimit) {
                m_pathRotation.x = xLimit;
            } else if (m_pathRotation.x < -xLimit) {
                m_pathRotation.x = -xLimit;
            }
            if (m_pathRotation.y > yLimit) {
                m_pathRotation.y = yLimit;
            } else if (m_pathRotation.y < -yLimit) {
                m_pathRotation.y = -yLimit;
            }
        }

        frame.RotateY(m_pathRotation.y);
        frame.RotateX(m_pathRotation.x);
        frame.RotateZ(m_pathRotation.z);
        m_rotation = ForwardUpToRotationZXY(frame * Vector3(0.0f, 0.0f, -1.0f),
                                            frame * Vector3(0.0f, 1.0f, 0.0f));
    } else if (m_pathFollower.IsAttached()) {
        Vector3 forward;
        Vector3 up;
        m_pathFollower.GetPose(0, &forward, &up);
        Angle3 pathRotation = ForwardUpToRotationZXY(forward, up);
        Matrix34 frame = g_identityMatrix;
        frame.RotateY(pathRotation.y);
        frame.RotateX(pathRotation.x);
        frame.RotateZ(pathRotation.z);

        Matrix34 local(frame.Inverse());
        local.RotateY(m_rotation.y);
        local.RotateX(m_rotation.x);
        local.RotateZ(m_rotation.z);
        Angle3 rotation;
        rotation = ForwardUpToRotationZXY(local * Vector3(0.0f, 0.0f, -1.0f),
                                          local * Vector3(0.0f, 1.0f, 0.0f));

        if (m_flags.Test(FLAG_HAS_STEER_INPUT)) {
            Angle2 turn;
            turn.Clear();
            if (!IsNearZero(m_steerInput.x)) {
                turn.y = dt * (-m_steerInput.x * m_params->yawRate);
            }
            if (!IsNearZero(m_steerInput.z)) {
                turn.x = dt * (m_steerInput.z * m_params->pitchRate);
            }
            if (0.0f != turn.x) {
                local.RotateX(turn.x);
            }
            if (0.0f != turn.y) {
                local.RotateY(turn.y);
            }
            rotation = ForwardUpToRotationZXY(local * Vector3(0.0f, 0.0f, -1.0f),
                                              local * Vector3(0.0f, 1.0f, 0.0f));
        }

        if (m_flags.Test(FLAG_AUTO_LEVEL)) {
            Angle3 level;
            level.Clear();
            Vector3 heading(local * Vector3(0.0f, 0.0f, -1.0f));
            float angle = SafeAcos(Dot(heading, Vector3(0.0f, 0.0f, -1.0f)));
            float t = DegreesToRadians(m_params->autoLevelDeg) / angle;
            if (t > 0.5f) {
                t = 0.5f;
            }
            rotation = SlerpRotation(&rotation, &level, ROTATE_ORDER_ZXY, t);
            local.SetIdentity();
            local.RotateY(rotation.y);
            local.RotateX(rotation.x);
            local.RotateZ(rotation.z);
        }

        if (m_flags.Test(FLAG_LIMIT_ANGLES)) {
            float yLimit = ToRadians(m_params->maxYawDeg);
            float xLimit = ToRadians(m_params->maxPitchDeg);
            Angle2 correction;
            correction.Clear();
            if (rotation.x > xLimit) {
                correction.x = -(rotation.x - xLimit);
            } else if (rotation.x < -xLimit) {
                correction.x = -(rotation.x + xLimit);
            }
            if (rotation.y > yLimit) {
                correction.y = -(rotation.y - yLimit);
            } else if (rotation.y < -yLimit) {
                correction.y = -(rotation.y + yLimit);
            }
            if (0.0f != correction.x) {
                local.RotateX(correction.x);
            }
            if (0.0f != correction.y) {
                local.RotateY(correction.y);
            }
        }

        Matrix34 world(frame * local);
        m_rotation = ForwardUpToRotationZXY(world * Vector3(0.0f, 0.0f, -1.0f),
                                            world * Vector3(0.0f, 1.0f, 0.0f));
    }
}

void BirdBase::CheckNoInput() {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    boost::shared_ptr<CharaColliBase> colli = m_vehicleAttack.GetCollision();

    m_flags.Reset(FLAG_NO_INPUT);
    if (colli) {
        CollisionResultList *hits = colli->GetHits();
        if (hits) {
            for (CollisionResultIterator iterator = hits->Begin(); iterator != hits->End();
                 iterator++) {
                boost::weak_ptr<CharaColliBase> target = (*iterator)->GetTarget();
                boost::shared_ptr<CharInfo> charInfo = manager->GetOwner(target).lock();
                if (charInfo) {
                    /* SetCollision kind 10 ("NoInput") blocks steering input. */
                    switch (charInfo->GetId()) {
                    case CharInfo::ID_NO_INPUT:
                        m_flags.Set(FLAG_NO_INPUT);
                        break;
                    }
                }
            }
        }
    }
}

} // namespace BirdBase
} // namespace Vehicle
