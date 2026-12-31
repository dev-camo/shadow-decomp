/* The AirSaucer vehicle (class described in AirSaucer.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to the attack object, to m_vehicleAttack and to the CharaColliMove task
 * are boost::function objects built with boost::bind(&AirSaucer::method, this, _1); their manager,
 * invoker and copy functions come from the boost headers. */
#include <cmath>
#include <cstdio>
#include "Game/Vehicle/AirSaucer.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Vehicle/BirdBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Vehicle/VehicleFile.h"
#include "Game/Vehicle/VehicleMotionId.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CollisionResult.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CharaColliMoveRecord.h"
#include "Game/Vehicle/VehicleEffect.h"
#include "Game/Vehicle/VehicleResource.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/SafeAcos.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Player::SetLookAtPositionCommand;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionDetail;

const char *Vehicle::AirSaucer::s_name = "AirSaucer";

/* The first length has no known reader. The saucer rides 0.7 m above a rail and
 * can attach from up to 0.8 m away. The mounted sphere radius uses the ride height
 * plus 0.51 game units. Names inferred. */
static const float lbl_805EF7A4 = MetersToUnits(0.725f);
static const float s_saucerRideHeight = MetersToUnits(0.7f);
static const float s_grindAttachDistance = MetersToUnits(0.8f);

/* In vehicleResource.one, AIRSAUCER.BON names 9000 airsaucer and 9001 saucerbody. The body plays
 * AIRSAUCER_FLY. SAUCERLIGHT.DFF attaches its node 9003 to the body. The effect task follows node
 * 9000. */
static const WeaponModelMotionDesc s_saucerMotions[1] = {
    {VehicleFile::AIRSAUCER_MTP, AIRSAUCER_FLY, 0},
};
static const WeaponModelPartDesc s_saucerParts[2] = {
    {-1, -1, VehicleFile::AIRSAUCER_DFF, VehicleFile::AIRSAUCER_BON, s_saucerMotions, 1},
    {0x2329, 0x232B, VehicleFile::SAUCERLIGHT_DFF, -1, 0, 0},
};
static const int s_saucerNodeIds[1] = {0x2328};
static const WeaponModelDesc s_saucerModelDesc = {s_saucerParts, 2, s_saucerNodeIds, 1};

/* Limit the angle to maxAngle, then turn through half that angle. A near-zero
 * cross product snaps straight to the target, even for opposite directions. */
static Vector3 TurnToward(const Vector3 &from, const Vector3 &to, float maxAngle) {
    Vector3 axis;
    axis = Cross(from, to);
    if (IsNearZero(axis)) {
        return to;
    }

    float angle = AngleBetween(&from, &to);
    if (angle > maxAngle) {
        angle = maxAngle;
    }

    Matrix34 rotation;
    rotation = AxisAngleToMatrix(axis.Normalized(), 0.5f * angle);
    return rotation * from;
}

namespace Vehicle {

AirSaucer::AirSaucer(Kind::Id kind) : TVehicleBase(kind), m_model(0) {
    m_vehicleAttack.SetVehicle(this);
    m_velocity.Clear();
    m_baseRotation.Clear();
    m_bodyTilt.SetIdentity();
    m_groundTilt.SetIdentity();
    m_input.Clear();
    m_turnDamping = 0.0f;
    m_up.Set(0.0f, 1.0f, 0.0f);
    m_grindWaitTimer = 0.0f;
    m_damageTimer = 0.0f;
    m_charaColli = new VehicleCharaColli(this);
    m_state = STATE_IDLE;
}

inline void AirSaucer::ReleaseModel() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

AirSaucer::~AirSaucer() {
    ReleaseModel();
    if (m_charaColli) {
        delete m_charaColli;
    }
    m_flyingSound.Stop();
}

void AirSaucer::OnStart() {
    SetMaxHealth(10.0f);
    SetHealth(10.0f);
    CreateModel();
    CreateSweepAttack();
    CreateIdleColli();
    SetMoveCallback(boost::bind(&AirSaucer::OnMoveWithSurface, this, _1));
}

void AirSaucer::OnCommand(CharCommand *command) {
    if (m_moveFlags.Test(FLAG_SKIP_COLLISION_MOVE)) {
        m_velocity.Clear();
        m_moveFlags.Reset(FLAG_APPLY_GRAVITY);
    } else {
        m_moveFlags.Set(FLAG_APPLY_GRAVITY);
    }

    switch (command->m_type) {
    case CharCommand::TYPE_ACCELERATE_INPUT:
        m_input += static_cast<AccelerateInputCommand *>(command)->m_input;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_SET_POSITION: {
        SetPositionCommand *setPosition = static_cast<SetPositionCommand *>(command);

        m_previousPosition = setPosition->m_position;
        m_position = setPosition->m_position;
        m_moveFlags.Set(FLAG_POSITION_SET);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case CharCommand::TYPE_SET_ANGLE:
        m_rotation.y = static_cast<SetAngleCommand *>(command)->m_angles.y;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_CLR_VELOCITY:
    case CharCommand::TYPE_SET_VELOCITY:
        command->Execute(GetSelf());
        m_charaColli->ClearOnGround();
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
        case ControlVehicleCommand::CONTROL_JUMP_PRESSED: {
            CharaColliMoveRecord *record = GetMoveRecord();

            if (record && record->IsValid()) {
                boost::shared_ptr<CharInfo> character = record->m_charInfo.lock();

                /* The catapult on which the saucer stands gets a UseCommand that names the
                 * saucer. */
                if (character->GetId() == CharInfo::ID_CATAPULT_RIDDEN) {
                    character->ReceiveCommand(new UseCommand(GetSelf()));
                    command->m_flags |= CharCommand::FLAG_RECEIVED;
                    break;
                }
            }
            m_moveFlags.Set(FLAG_JUMP_REQUEST);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        }
        case ControlVehicleCommand::CONTROL_ACTION_PRESSED:
            if (m_moveFlags.Test(FLAG_GRINDING)) {
                m_moveFlags.Set(FLAG_BOOST_REQUEST);
            } else {
                MakeDriverJump(0);
            }
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        }
        break;
    }

    if (command->m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    ForwardCommandToDriver(command);
}

void AirSaucer::OnCollision(CollisionEventArgs &args) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    CollisionDetail *detail = args.result->GetDetail();
    Vector3 normal(detail->GetNormal());
    Vector3 point(detail->GetPoint());

    if (m_attack && manager->HasDamageCallback(args.result) && !GetDriver().expired()) {
        /* OnHitBefore and OnHitAfter borrow the normal through param.m_payload. */
        manager->RunAttackCallbacks(m_attack, args.result, &normal);
    } else {
        ApplyCrashDamage(&point, &normal, 2.0f);
    }
}

void AirSaucer::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    TVehicleBase::SetTransform(position, rotation);
    m_model->SetTransform(position, rotation);
    m_velocity.Clear();
    m_previousPosition = m_position;
    m_baseRotation = m_rotation;
    m_bodyTilt.SetIdentity();
    m_groundTilt.SetIdentity();
    m_tiltTarget = m_position + Vector3(0.0f, 5.0f, 0.0f);
    m_moveFlags.Set(FLAG_POSITION_SET);
}

void AirSaucer::Update(float dt) {
    if (m_damageTimer > 0.0f) {
        m_model->StartBlink();
        m_damageTimer -= dt;
        if (m_damageTimer <= 0.0f) {
            m_damageTimer = 0.0f;
            m_model->StopBlink();
        }
    }

    if (m_charaColli) {
        m_charaColli->SetEffectEnabled(m_velocity.LengthSquared() > 100.0f);
        m_charaColli->UpdateEffect(dt);
    }

    switch (m_state) {
    case STATE_IDLE:
        IntegrateMotion(dt);
        MoveWithCollision(dt);
        UpdateTiltTarget(dt);
        TurnTowardInput(dt, &m_input);
        UpdateBodyTilt(dt);
        UpdateGroundTilt(dt);
        SlowWhenIdle(dt);
        if (!GetDriver().expired()) {
            m_state = STATE_RIDE;
        }
        break;
    case STATE_RIDE:
        if (GetDriver().expired()) {
            m_state = STATE_IDLE;
            break;
        }
        IntegrateMotion(dt);
        MoveWithCollision(dt);
        UpdateTiltTarget(dt);
        TurnTowardInput(dt, &m_input);
        UpdateBodyTilt(dt);
        UpdateGroundTilt(dt);
        if (m_charaColli->IsOnGround() && m_moveFlags.Test(FLAG_JUMP_REQUEST)) {
            m_state = STATE_JUMP_START;
            break;
        }
        if (TryStartGrind(dt)) {
            m_state = STATE_GRIND_START;
        }
        break;
    case STATE_JUMP_START:
        SplitVector(0, &m_velocity, m_velocity, m_up);
        m_velocity += m_charaColli->m_groundNormal * 100.0f;
        m_charaColli->ClearOnGround();
        AudioManager::Instance()->Play(SE_WV68_ASJUMP, &m_position, 0, SE_OPTION_POSITION);
        m_state = STATE_JUMP;
        /* fall through */
    case STATE_JUMP:
        if (m_moveFlags.Test(FLAG_JUMP_REQUEST)) {
            SplitVector(0, &m_velocity, m_velocity, m_up);
            m_velocity += m_up * 100.0f;
            AudioManager::Instance()->Play(SE_WV69_ASDBLJUMP, &m_position, 0, SE_OPTION_POSITION);
            m_state = STATE_DOUBLE_JUMP;
        }
        /* fall through */
    case STATE_DOUBLE_JUMP:
        IntegrateMotion(dt);
        MoveWithCollision(dt);
        UpdateTiltTarget(dt);
        TurnTowardInput(dt, &m_input);
        UpdateBodyTilt(dt);
        UpdateGroundTilt(dt);
        if (TryStartGrind(dt)) {
            m_state = STATE_GRIND_START;
            break;
        }
        if (m_charaColli->IsOnGround()) {
            m_state = STATE_RIDE;
        }
        break;
    case STATE_GRIND_START:
        m_grindSpeed = m_velocity.Length();
        m_railUp = Vector3(0.0f, 1.0f, 0.0f);
        m_pathFollower.GetPose(0, &m_railForward, 0);
        m_grindWaitTimer = 0.25f;
        m_grindHopTimer = 0.0f;
        m_moveFlags.Set(FLAG_GRINDING);
        m_moveFlags.Set(FLAG_GRIND_SETTLED);
        m_state = STATE_GRIND;
        /* fall through */
    case STATE_GRIND:
        if (m_moveFlags.Test(FLAG_BOOST_REQUEST) && 0.0f == m_grindHopTimer) {
            m_grindSpeed += 50.0f;
            m_grindHopTimer = 0.5f;
        }
        if (m_pathFollower.Advance(dt * m_grindSpeed)) {
            UpdateGrindPose(dt);
            UpdateGrindSpeed(dt);
        } else {
            m_moveFlags.Reset(FLAG_GRINDING);
            m_state = STATE_RIDE;
            break;
        }
        UpdateTiltTarget(dt);
        TurnTowardInput(dt, &m_railForward);
        UpdateBodyTilt(dt);
        UpdateGroundTilt(dt);
        if (m_moveFlags.Test(FLAG_JUMP_REQUEST)) {
            m_moveFlags.Reset(FLAG_GRINDING);
            m_state = STATE_JUMP_START;
            break;
        }
        if (!IsNearZero(dt)) {
            m_velocity = (m_position - m_previousPosition) / dt;
        }
        break;
    }

    Matrix34 matrix;
    matrix = g_identityMatrix;

    Quat rotation(m_groundTilt * m_bodyTilt);
    matrix.Rotate(rotation);

    /* Keep the saucer within 50 degrees of upright. */
    Vector3 up = matrix * Vector3(0.0f, 1.0f, 0.0f);
    float cosine = Dot(up, Vector3(0.0f, 1.0f, 0.0f));
    if (cosine < std::cos(DegreesToRadians(50.0f))) {
        float angle = std::acos(cosine);
        rotation = Quat::Slerp(g_identityQuat, rotation, DegreesToRadians(50.0f) / angle);
        matrix = g_identityMatrix;
        matrix.Rotate(rotation);
    }

    matrix.RotateY(m_baseRotation.y);
    matrix.RotateX(m_baseRotation.x);
    matrix.RotateZ(m_baseRotation.z);
    m_rotation = ForwardUpToRotationZXY(matrix * Vector3(0.0f, 0.0f, -1.0f),
                                        matrix * Vector3(0.0f, 1.0f, 0.0f));

    m_model->SetTransform(&m_position, &m_rotation);
    m_model->Update(dt);

    {
        CharaColliList ignored;

        ignored.push_back(GetHitColli());
        ignored.push_back(GetRideColli());
        m_ground.Find(m_position, Vector3(0.0f, -1.0f, 0.0f) * 100.0f, &ignored);
        m_moveFlags.Reset(FLAG_POSITION_SET);
    }
    AddShadow(&m_ground, 6.0f);

    if (GetHealth() <= 0.0f) {
        AudioManager::Instance()->Play(SE_WV73_ASDAMAGED, &m_position, 0, SE_OPTION_POSITION);
        if (m_vehicleEffect) {
            /* m_vehicleEffect always holds the Vehicle::Effect task (see TVehicleBase). */
            static_cast<Effect *>(m_vehicleEffect)->PlayDestroyedEffect(m_model->GetFrameMatrix(0));
        }
        MakeDriverJump(0);
        Finish();
    }

    PickUpWeapons(this, m_vehicleAttack.GetCollision());

    if (!m_moveFlags.Test(FLAG_GRINDING) && m_charaColli->IsJustLanded() &&
        !GetDriver().expired()) {
        Vibration::Start(10, GetDriver().lock()->GetUserID());
    }
    if (m_charaColli->HitDeadSurface()) {
        KillDriver();
    }

    m_acceleration.Clear();
    m_input.Clear();
    m_previousPosition = m_position;
    m_moveFlags.Reset(FLAG_JUMP_REQUEST);
    m_moveFlags.Reset(FLAG_BOOST_REQUEST);
}

void AirSaucer::StartDriving(const boost::weak_ptr<CharInfo> &character) {
    TVehicleBase::StartDriving(character);
    m_flyingSound.Stop();
    m_flyingSound = PlayLoopFollowing(SE_WV67_ASFLYING, &m_position, this);
    CreateDrivenColli();
}

void AirSaucer::StopDriving() {
    TVehicleBase::StopDriving();
    m_flyingSound.Stop();
    CreateIdleColli();
}

void AirSaucer::StartBlink() {
    m_model->StartBlink();
}

void AirSaucer::StopBlink() {
    m_model->StopBlink();
}

bool AirSaucer::IsBlinking() {
    return m_model->IsBlinking();
}

void AirSaucer::Hide() {
    m_model->Hide();
    m_vehicleAttack.DisableCollision();
}

void AirSaucer::Show() {
    m_model->Show();
    m_vehicleAttack.EnableCollision();
}

void AirSaucer::SetMaterialParam(const MaterialParam *parameters) {
    m_model->SetMaterialParam(parameters);
}

void AirSaucer::CreateIdleColli() {
    ResourceManager *resources = ResourceManager::Instance();

    void *collision = resources->GetData(RESOURCE_VEHICLE, VehicleFile::VH_COL_AIRSAUSER0_CCL);

    CreateRideColli(collision);
    CreateHitColli(resources->GetData(RESOURCE_VEHICLE, VehicleFile::VH_COL_AIRSAUSER1_CCL));
    m_vehicleAttack.ClearDamageCallback();
    m_vehicleAttack.ReleaseCollision();
}

void AirSaucer::CreateDrivenColli() {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    boost::shared_ptr<CharaColliBase> colli = manager->CreateSphere(
        GetSelf(), 0.51f + s_saucerRideHeight, 0x302, CULLING_GROUP_PLAYER, 0, g_zeroVector);

    SetHitColli(colli);
    SetRideColli(boost::shared_ptr<CharaColliBase>());
    m_vehicleAttack.SetCollision(colli);
    m_vehicleAttack.SetDamageCallback(boost::bind(&AirSaucer::OnDamage, this, _1));
}

void AirSaucer::MoveWithCollision(float dt) {
    if (!m_moveFlags.Test(FLAG_SKIP_COLLISION_MOVE)) {
        Vector3 movement = m_position - m_previousPosition;
        Vector3 position = m_previousPosition;

        m_charaColli->Move(&position, &movement, true, 0);
        if (m_charaColli->IsOnGround() && !IsNearZero(dt)) {
            m_velocity = movement / dt;
        }
        m_position = position;
    }
}

void AirSaucer::OnMoveWithSurface(CharaColliMoveArgs &args) {
    /* The transform from the old pose (m_prevPose) to the new pose (m_currentPose): the saucer
     * (args.m_owner) moves and turns with the surface it rides. */
    Matrix34 matrix;
    matrix = Matrix34::Translation(args.m_currentPose.m_position);
    matrix =
        GetRotatedMatrix(matrix, &args.m_currentPose.m_rotation, args.m_currentPose.m_rotateOrder);
    matrix = GetInverseRotatedMatrix(&matrix, &args.m_prevPose.m_rotation,
                                     args.m_prevPose.m_rotateOrder);
    matrix.Translate(-args.m_prevPose.m_position);

    args.m_owner->m_position = matrix * args.m_owner->m_position;
    args.m_owner->m_rotation.y += args.m_currentPose.m_rotation.y - args.m_prevPose.m_rotation.y;

    if (m_moveFlags.Test(FLAG_SKIP_COLLISION_MOVE)) {
        m_previousPosition = m_position;
    } else {
        Vector3 movement = m_position - m_previousPosition;
        Vector3 position = m_previousPosition;
        CharaColliList ignored;

        if (args.m_record && args.m_record->IsValid() && !args.m_record->m_colli.expired()) {
            ignored.push_back(args.m_record->m_colli.lock());
        }
        m_charaColli->Move(&position, &movement, 0, &ignored);
        m_position = position;
        m_previousPosition = position;
    }
}

void AirSaucer::IntegrateMotion(float dt) {
    float push;
    float damping;
    float verticalDamping;
    float acceleration;

    if (m_charaColli->IsOnGround()) {
        acceleration = 270.0f;
        push = -1300.0f;
        damping = 0.98f;
        verticalDamping = 0.75f;
    } else {
        acceleration = 220.0f;
        push = -320.0f;
        damping = 3.0f;
        verticalDamping = 1.0f;
    }

    if (m_moveFlags.Test(FLAG_APPLY_GRAVITY)) {
        m_acceleration += m_up * push;
    }
    m_acceleration += m_input * acceleration;

    /* Split the velocity and the acceleration into their parts along m_up and across it,
     * and advance each pair with its own damping. */
    Vector3 velocityAcross;
    Vector3 velocityAlong;
    Vector3 accelerationAcross;
    Vector3 accelerationAlong;
    SplitVector(&velocityAlong, &velocityAcross, m_velocity, m_up);
    SplitVector(&accelerationAlong, &accelerationAcross, m_acceleration, m_up);
    IntegrateDampedMotion(&m_position, &velocityAcross, accelerationAcross, damping, dt);
    IntegrateDampedMotion(&m_position, &velocityAlong, accelerationAlong, verticalDamping, dt);
    m_velocity = velocityAcross + velocityAlong;
}

void AirSaucer::UpdateTiltTarget(float dt) {
    m_tiltTarget += GetVelocity() * dt;

    float target = 0.96875f * (1.0f - m_velocity.Length() / 100.0f);
    if (!IsNearZero(m_input) && target > m_turnDamping) {
        target = m_turnDamping;
    }

    static const float kMaxBlend = 0.96875f;
    m_turnDamping += 0.1f * (target - m_turnDamping);
    m_turnDamping = Clamp(m_turnDamping, 0.0f, kMaxBlend);

    Vector3 goal = m_position + Vector3(0.0f, 5.0f, 0.0f) + m_velocity * 0.0078125f;
    float blend = (1.0f - m_turnDamping) * (60.0f * dt);
    blend = Clamp(blend, 0.0f, 1.0f);
    m_tiltTarget += (goal - m_tiltTarget) * blend;

    float height = Dot(goal - m_tiltTarget, Vector3(0.0f, 1.0f, 0.0f));
    if (height > 2.0f) {
        m_tiltTarget += Vector3(0.0f, 1.0f, 0.0f) * (height - 2.0f);
    } else if (height < -2.0f) {
        m_tiltTarget += Vector3(0.0f, 1.0f, 0.0f) * (2.0f + height);
    }
}

void AirSaucer::TurnTowardInput(float dt, const Vector3 *input) {
    if (!IsNearZero(*input)) {
        Angle2 angles = ZAxisToAngles(-*input);
        float turn = dt * DegreesToRadians(250.0f);
        float rate = turn / std::fabs(NormalizeAngle(m_baseRotation.y - angles.y));
        rate *= 1.0f - m_turnDamping;
        rate = Clamp(rate, 0.0f, 0.1f);
        m_baseRotation.y = LerpAngle(m_baseRotation.y, angles.y, rate);
        m_baseRotation.y = NormalizeAngle(m_baseRotation.y);

        if (!GetDriver().expired()) {
            boost::shared_ptr<CharInfo> driver(GetDriver().lock());

            if (driver->GetCategory() == CharInfo::CATEGORY_PLAYER) {
                Vector3 lookAt = m_position + input->Normalized() * MetersToUnits(30.0f);

                driver->ReceiveCommand(new SetLookAtPositionCommand(lookAt, 0.05f));
            }
        }
    }
}

void AirSaucer::UpdateBodyTilt(float dt) {
    Vector3 up;
    Vector3 towardsTarget;
    up = Vector3(0.0f, 5.0f, 0.0f).Normalized();
    towardsTarget = (m_tiltTarget - m_position).Normalized();
    Vector3 axis = Cross(up, towardsTarget).Normalized();

    Quat target;
    float cosine = Dot(up, towardsTarget);
    if (cosine >= 0.9998f) {
        target = g_identityQuat;
    } else {
        float angle = SafeAcos(cosine);
        target = Quat::FromAxisAngle(axis, angle);
    }

    float rate = 15.0f * dt;
    rate = Min(rate, 1.0f);
    m_bodyTilt = Quat::Slerp(m_bodyTilt, target, rate);
}

void AirSaucer::UpdateGroundTilt(float dt) {
    Vector3 up;
    Vector3 normal;
    up = Vector3(0.0f, 1.0f, 0.0f);
    if (m_charaColli->IsOnGround()) {
        normal = m_charaColli->m_groundNormal;
    } else {
        normal = Vector3(0.0f, 1.0f, 0.0f);
    }
    Vector3 axis = Cross(up, normal).Normalized();

    Quat target;
    float cosine = Dot(up, normal);
    if (cosine >= 0.9998f) {
        target = g_identityQuat;
    } else {
        float angle = SafeAcos(cosine);
        target = Quat::FromAxisAngle(axis, angle);
    }

    float rate = 7.5f * dt;
    rate = Min(rate, 1.0f);
    m_groundTilt = Quat::Slerp(m_groundTilt, target, rate);
}

bool AirSaucer::TryStartGrind(float dt) {
    if (m_grindWaitTimer >= 0.0f) {
        m_grindWaitTimer -= dt;
        return false;
    }
    if (m_pathFollower.AttachNearest(&m_position, &m_velocity)) {
        Vector3 point;
        Vector3 forward;
        Vector3 normal;
        m_pathFollower.GetPose(&point, &forward, &normal);
        Vector3 offset = point - m_position;
        if (Dot(normal, offset) >= 0.0f) {
            return false;
        }
        if (Dot(m_velocity, normal) > 0.01f) {
            return false;
        }
        if (offset.LengthSquared() > s_grindAttachDistance * s_grindAttachDistance) {
            return false;
        }
        return true;
    }
    return false;
}

void AirSaucer::UpdateGrindPose(float dt) {
    bool settled = true;
    Vector3 point;
    Vector3 forward;
    Vector3 normal;
    m_pathFollower.GetPose(&point, &forward, &normal);

    float maxTurn = dt * DegreesToRadians(360.0f);
    m_railUp = TurnToward(m_railUp, normal, maxTurn);
    m_railForward = TurnToward(m_railForward, forward, maxTurn);
    Vector3 side = Cross(m_railForward, m_railUp);
    m_railUp.Normalize();
    m_railForward = Cross(m_railUp, side).Normalized();

    point += m_railUp * s_saucerRideHeight;
    m_position = point;

    float timer = m_grindHopTimer;
    if (timer > 0.0f) {
        m_position = GetParabolaPosition(point, point, m_railUp * -100.0f, timer / 0.5f);
        m_grindHopTimer -= dt;
        if (m_grindHopTimer <= 0.0f) {
            m_grindHopTimer = 0.0f;
        }
        settled = false;
    }
    m_rotation = ForwardUpToRotationZXY(m_railForward, m_railUp);

    if (settled) {
        if (!m_moveFlags.Test(FLAG_GRIND_SETTLED)) {
            m_moveFlags.Set(FLAG_GRIND_SETTLED);
            if (!GetDriver().expired()) {
                Vibration::Start(10, GetDriver().lock()->GetUserID());
            }
        }
    } else {
        m_moveFlags.Reset(FLAG_GRIND_SETTLED);
    }
}

void AirSaucer::UpdateGrindSpeed(float dt) {
    float slope = Dot(Vector3(0.0f, 1.0f, 0.0f), m_railForward);
    if (slope >= 0.0f) {
        m_grindSpeed -= dt * (100.0f * slope);
    } else {
        m_grindSpeed -= dt * (40.0f * slope);
    }

    if (m_grindSpeed > 360.0f) {
        m_grindSpeed -= 100.0f * dt;
        m_grindSpeed = m_grindSpeed > 360.0f ? m_grindSpeed : 360.0f;
    }
    m_grindSpeed = m_grindSpeed > 10.0f ? m_grindSpeed : 10.0f;
}

bool AirSaucer::SlowWhenIdle(float dt) {
    if (GetDriver().expired() && m_charaColli->IsOnGround()) {
        m_velocity *= 0.7f;
    }
    return false;
}

void AirSaucer::CreateModel() {
    if (m_model) {
        ReleaseModel();
    }
    m_model = new WeaponModel(RESOURCE_VEHICLE, &s_saucerModelDesc);
    if (m_vehicleEffect) {
        static_cast<Effect *>(m_vehicleEffect)->SetMatrix(m_model->GetFrameMatrix(0));
    }
}

void AirSaucer::CreateSweepAttack() {
    m_attack = CreateVehicleAttack(GetSelf(), boost::bind(&AirSaucer::OnHitBefore, this, _1),
                                   boost::bind(&AirSaucer::OnHitAfter, this, _1));
}

void AirSaucer::ApplyDamage(float damage, const Vector3 *position, const Vector3 *direction) {
    int vibration = -1;

    if (damage >= 1.0f) {
        /* position must be non-null (unchecked, inferred precondition): LaunchEffectAtDirection
         * takes it by reference. */
        LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, *position, direction,
                                COMMON_EFFECT_VEHICLE_HIT, 0);
        if (m_damageTimer <= 0.0f) {
            AddHealth(-std::floor(damage));
            m_damageTimer = 2.0f;
            AudioManager::Instance()->Play(SE_WV72_ASCRASH, &m_position, 0, SE_OPTION_POSITION);
            vibration = 4;
        }
    } else if (damage > 0.3f) {
        vibration = 1;
    }

    if (vibration != -1 && !GetDriver().expired()) {
        Vibration::Start(vibration, GetDriver().lock()->GetUserID());
    }
}

void AirSaucer::OnHitBefore(AttackCallbackParam &param) {
    static const float kMaxDamage = 2.0f;
    float speed = m_velocity.Length();
    /* The original stores the zero before the quotient replaces it (USA (GUPE8P) 0x801AF974): the
     * variable is kept in memory, as Min takes it by reference. */
    float damage = 0.0f;
    damage = speed / 100.0f;
    damage = Min(damage, kMaxDamage);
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
 * nothing. The compiler tests the value between the two cases first (USA (GUPE8P) 0x801AF8FC) and
 * leaves a jump for the values from 3 upwards that nothing reaches (0x801AF914). The PS2 release
 * (SLUS-21261) compares with 3 and with 1 (0x419764, 0x419770). */
void AirSaucer::OnHitAfter(AttackCallbackParam &param) {
    float damage = 1.0f;

    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
        damage = 2.0f;
        break;
    case ATTACK_RESULT_DESTROYED:
        break;
    }
    /* The payload is the hit normal that OnCollision passes. */
    const Vector3 *normal = static_cast<const Vector3 *>(param.m_payload);
    if (normal) {
        ApplyCrashDamage(&param.m_point, normal, damage);
    }
}

void AirSaucer::ApplyCrashDamage(const Vector3 *position, const Vector3 *normal, float damage) {
    if (std::fabs(Dot(*normal, Vector3(0.0f, 1.0f, 0.0f))) > 0.087f) {
        return;
    }

    Vector3 across;
    SplitVector(0, &across, m_velocity.Normalized(), Vector3(0.0f, 1.0f, 0.0f));
    if (across.LengthSquared() < 0.1f) {
        return;
    }

    static const float kMaxSpeedFactor = 3.0f;
    float speed = m_velocity.Length();
    /* Stored as zero first, as in OnHitBefore (USA (GUPE8P) 0x801AF874). */
    float speedFactor = 0.0f;
    speedFactor = speed / 200.0f;
    speedFactor = Min(speedFactor, kMaxSpeedFactor);
    damage *= speedFactor;

    float facing = -Dot(across, *normal);
    if (facing <= 0.0f) {
        damage = 0.0f;
    } else {
        damage *= facing;
    }
    ApplyDamage(damage, position, normal);
}

void AirSaucer::OnDamage(AttackCallbackParam &param) {
    ApplyDamage(param.m_damage, &param.m_point, &param.m_normal);
    if (GetHealth() <= 0.0f) {
        param.m_result = ATTACK_RESULT_DESTROYED;
    } else {
        param.m_result = ATTACK_RESULT_DAMAGED;
    }
}

void AirSaucer::Initialize() {
    printf("%s::Initialize\n", s_name);
    SetAvailable(Kind::AirSaucer);
    RequestResourceByIndex(VehicleFile::AIRSAUCER_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::AIRSAUCER_BON, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::AIRSAUCER_MTP, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::SAUCERLIGHT_UVA, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::SAUCERLIGHT_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::VH_COL_AIRSAUSER0_CCL, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::VH_COL_AIRSAUSER1_CCL, REQUEST_FILE);
}

void AirSaucer::Finalize() {
    printf("%s::Finalize\n", s_name);
}

TVehicleBase *AirSaucer::Create(Kind::Id kind) {
    return new AirSaucer(kind);
}

bool AirSaucer::DisappearsWhenIdle() {
    return true;
}

} // namespace Vehicle

/* The descriptor of the gadget type "AirSaucer" (layout in GadgetTypeInfo.h). Its name, like the
 * name of the vehicle kind record below, is copied in by the static initialiser. */
GadgetTypeInfo g_airSaucerGadgetTypeInfo = {
    Vehicle::AirSaucer::s_name,
    Vehicle::AirSaucer::Initialize,
    Vehicle::AirSaucer::Finalize,
    0,
    0,
    0x80,
    0x4C,
    4,
    0,
    0,
    0,
};

/* The description of Vehicle::Kind::AirSaucer. */
const Vehicle::Description g_airSaucerDescription = {Vehicle::AirSaucer::s_name,
                                                     Vehicle::AirSaucer::Create};
