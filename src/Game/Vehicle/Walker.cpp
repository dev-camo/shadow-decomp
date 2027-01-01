/* The Walker vehicle (class described in Walker.h), which also serves the WalkerCannon kind.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first).
 *
 * The callbacks it hands to m_vehicleAttack and to the CharaColliMove task are boost::function
 * objects built with boost::bind(&Walker::method, this, _1); their manager, invoker and copy
 * functions come from the boost headers. */
/* GadgetTypeInfo.h comes before Walker.h: the RTTI data of NumEdit.h, which it includes, stands
 * before that of CharaColliBase.h at the start of the unit's .data. */
#include <cmath>
#include <cstdio>
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Vehicle/Walker.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Vehicle/BirdBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/GameState/GameState.h"
#include "Game/Vehicle/VehicleFile.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CharaColliMoveRecord.h"
#include "Game/Math/NearZero.h"
#include "Game/Vehicle/VehicleEffect.h"
#include "Game/Vehicle/VehicleUtility.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/Gadget/Common/ScatteringWeapon.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Player::SetLookAtPositionCommand;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;

/* Names inferred. m_position lies s_rideHeight above the origin of the model (UpdateModel). The
 * sphere that a driven walker collides with is 0.51 units larger. The attack has its own sphere. */
static const float s_rideHeight = MetersToUnits(0.7f);
static const float s_attackRadius = MetersToUnits(1.0f);

namespace Vehicle {

Walker::Walker(Kind::Id kind) : TVehicleBase(kind), m_cannon(0), m_model(0) {
    m_vehicleAttack.SetVehicle(this);
    m_input.Clear();
    m_up = Vector3(0.0f, 1.0f, 0.0f);
    m_damageTimer = 0.0f;
    m_charaColli = new VehicleCharaColli(this);
}

inline void Walker::ReleaseModel() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
    if (m_cannon) {
        delete m_cannon;
        m_cannon = 0;
    }
}

Walker::~Walker() {
    ReleaseModel();
    if (m_charaColli) {
        delete m_charaColli;
    }
}

void Walker::GetSeatTransform(Vector3 *position, Angle3 *rotation) {
    if (m_model) {
        Matrix34 *frame = m_model->GetFrameMatrix(1);

        if (position) {
            *position = GetTranslation(frame);
        }
        if (rotation) {
            Vector3 up = frame->TransformDirection(Vector3(0.0f, 1.0f, 0.0f));
            Vector3 forward = frame->TransformDirection(Vector3(0.0f, 0.0f, 1.0f));

            *rotation = ForwardUpToRotation(&forward, &up, ROTATE_ORDER_ZXY);
        }
    }
}

void Walker::OnStart() {
    if (g_gameState.currentStage.isTwoPlayer) {
        SetMaxHealth(40.0f);
        SetHealth(40.0f);
    } else {
        SetMaxHealth(8.0f);
        SetHealth(8.0f);
    }
    CreateModel();
    m_moveFlags.Set(FLAG_APPLY_GRAVITY);
    m_moveFlags.Set(1);
    CreateIdleColli();
    SetMoveCallback(boost::bind(&Walker::OnMoveWithSurface, this, _1));
    ChangeState(STATE_GROUND);
}

void Walker::OnCommand(CharCommand *command) {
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
            if (m_charaColli->IsOnGround()) {
                m_moveFlags.Set(FLAG_JUMP_REQUEST);
            } else {
                m_moveFlags.Set(FLAG_HOVER_REQUEST);
            }
            break;
        case ControlVehicleCommand::CONTROL_JUMP_RELEASED:
            m_moveFlags.Reset(FLAG_JUMP_THRUST);
            m_moveFlags.Reset(FLAG_HOVER);
            break;
        case ControlVehicleCommand::CONTROL_ACTION_PRESSED:
            m_moveFlags.Set(FLAG_GET_OFF_REQUEST);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        case ControlVehicleCommand::CONTROL_ATTACK_PRESSED:
            if (m_cannon) {
                m_cannon->StartFire();
            }
            break;
        case ControlVehicleCommand::CONTROL_ATTACK_RELEASED:
            if (m_cannon) {
                m_cannon->StopFire();
            }
            break;
        }
        break;
    }

    if (command->m_flags & CharCommand::FLAG_RECEIVED) {
        return;
    }

    ForwardCommandToDriver(command);
}

void Walker::OnCollision(CollisionEventArgs &args) {}

void Walker::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    TVehicleBase::SetTransform(position, rotation);
    UpdateModel(0.0f);
    m_previousPosition = m_position;
    m_moveFlags.Set(FLAG_POSITION_SET);
}

void Walker::Update(float dt) {
    if (m_damageTimer > 0.0f) {
        m_model->StartBlink();
        if (m_cannon) {
            m_cannon->StartBlink();
        }
        m_damageTimer -= dt;
        if (m_damageTimer <= 0.0f) {
            m_damageTimer = 0.0f;
            m_model->StopBlink();
            if (m_cannon) {
                m_cannon->StopBlink();
            }
        }
    }

    if (m_charaColli) {
        m_charaColli->UpdateEffect(dt);
    }

    if (m_charaColli->IsOnGround()) {
        if (m_moveFlags.Test(FLAG_JUMP_REQUEST)) {
            ChangeState(STATE_JUMP);
        }
    } else if (m_moveFlags.Test(FLAG_HOVER_REQUEST)) {
        ChangeState(STATE_HOVER);
    }

    bool canLeave = false;
    switch (m_state) {
    case STATE_GROUND:
        UpdateGround(dt);
        canLeave = true;
        break;
    case STATE_JUMP:
        UpdateJump(dt);
        break;
    case STATE_FALL:
        UpdateFall(dt);
        break;
    case STATE_LAND:
        UpdateLand(dt);
        canLeave = true;
        break;
    case STATE_DAMAGE:
        UpdateDamage(dt);
        if (m_charaColli->IsOnGround()) {
            canLeave = true;
        }
        break;
    case STATE_HOVER:
        UpdateHover(dt);
        break;
    }
    if (canLeave && m_moveFlags.Test(FLAG_GET_OFF_REQUEST)) {
        MakeDriverJump(0);
    }

    TurnTowardInput(dt);
    IntegrateMotion(dt);
    MoveWithCollision(dt);
    UpdateModel(dt);

    {
        CharaColliList ignored;

        ignored.push_back(GetHitColli());
        ignored.push_back(GetRideColli());
        m_ground.Find(m_position, Vector3(0.0f, -1.0f, 0.0f) * 200.0f, &ignored);
        m_moveFlags.Reset(FLAG_POSITION_SET);
    }
    AddShadow(&m_ground, 8.0f);

    PickUpWeapons(this, m_vehicleAttack.GetCollision());
    m_hitList.Decrement(1);
    m_hitList.RemoveExpired();

    m_acceleration.Clear();
    m_input.Clear();
    m_previousPosition = m_position;
    m_moveFlags.Reset(FLAG_GET_OFF_REQUEST);
    m_moveFlags.Reset(FLAG_JUMP_REQUEST);
    m_moveFlags.Reset(FLAG_HOVER_REQUEST);

    if (GetHealth() <= 0.0f) {
        AudioManager::Instance()->Play(SE_WV83_JVBROKEN, 0, 0);
        if (m_vehicleEffect) {
            /* m_vehicleEffect always holds the Vehicle::Effect task (see TVehicleBase). */
            static_cast<Effect *>(m_vehicleEffect)->PlayDestroyedEffect(m_model->GetFrameMatrix(0));
        }
        if (GetKind() == Kind::WalkerCannon) {
            SpawnScatteringWeapon(m_position + Vector3(0.0f, 10.0f, 0.0f), m_rotation,
                                  Vector3(0.0f, 20.0f, 0.0f), Weapon::Kind::AntiAircraftRifle, -1);
        }
        MakeDriverJump(0);
        Finish();
    }

    if (m_charaColli->HitDeadSurface()) {
        KillDriver();
    }
}

void Walker::StartDriving(const boost::weak_ptr<CharInfo> &character) {
    TVehicleBase::StartDriving(character);
    ChangeState(STATE_GROUND);

    /* The local pointer releases its reference before the sound call, as in the original.
     * m_vehicleAttack keeps its own copy (SetCollision), which StopDriving releases
     * (ReleaseCollision). */
    {
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        boost::shared_ptr<CharaColliBase> colli;
        colli = manager->CreateSphere(GetSelf(), s_attackRadius, 0, CULLING_GROUP_PLAYER, 0,
                                      g_zeroVector);
        m_vehicleAttack.SetCollision(colli);
        m_vehicleAttack.SetHitCallbacks(boost::bind(&Walker::OnHitBefore, this, _1),
                                        boost::bind(&Walker::OnHitAfter, this, _1));
        m_vehicleAttack.SetDamageCallback(boost::bind(&Walker::OnDamage, this, _1));
    }

    AudioManager::Instance()->Play(SE_WV74_JVENGINE, 0, 0);
    if (m_cannon) {
        m_cannon->StartAim();
    }
    CreateDrivenColli();
}

void Walker::StopDriving() {
    TVehicleBase::StopDriving();
    m_moveFlags.Reset(FLAG_JUMP_THRUST);
    m_moveFlags.Reset(FLAG_HOVER);
    m_vehicleAttack.ClearDamageCallback();
    m_vehicleAttack.ReleaseCollision();
    if (m_cannon) {
        m_cannon->StopAim();
        m_cannon->StopFire();
    }
    CreateIdleColli();
}

bool Walker::ProvidesDriverMotionFrame() {
    return true;
}

float Walker::GetDriverMotionFrame() {
    return m_model->GetMotionFrame();
}

void Walker::StartBlink() {
    m_model->StartBlink();
    if (m_cannon) {
        m_cannon->StartBlink();
    }
}

void Walker::StopBlink() {
    m_model->StopBlink();
    if (m_cannon) {
        m_cannon->StopBlink();
    }
}

bool Walker::IsBlinking() {
    return m_model->IsBlinking();
}

void Walker::Hide() {
    m_model->Hide();
    if (m_cannon) {
        m_cannon->Hide();
    }
}

void Walker::Show() {
    m_model->Show();
    if (m_cannon) {
        m_cannon->Show();
    }
}

void Walker::SetMaterialParam(const MaterialParam *parameters) {
    m_model->SetMaterialParam(parameters);
    if (m_cannon) {
        m_cannon->SetMaterialParam(parameters);
    }
}

void Walker::CreateIdleColli() {
    ResourceManager *resources = ResourceManager::Instance();

    void *collision = resources->GetData(RESOURCE_VEHICLE, VehicleFile::JV_COL_HIT0_CCL);

    CreateRideColli(collision);
    CreateHitColli(resources->GetData(RESOURCE_VEHICLE, VehicleFile::JV_COL_HIT1_CCL));
}

void Walker::CreateDrivenColli() {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    boost::shared_ptr<CharaColliBase> colli = manager->CreateSphere(
        GetSelf(), 0.51f + s_rideHeight, 0x80302, CULLING_GROUP_PLAYER, 0, g_zeroVector);

    SetHitColli(colli);
    SetRideColli(boost::shared_ptr<CharaColliBase>());
}

void Walker::MoveWithCollision(float dt) {
    Vector3 movement = m_position - m_previousPosition;
    Vector3 position = m_previousPosition;

    m_charaColli->Move(&position, &movement, true, 0);
    if (m_charaColli->IsOnGround() && !IsNearZero(dt)) {
        m_velocity = movement / dt;
    }
    m_position = position;
}

void Walker::OnMoveWithSurface(CharaColliMoveArgs &args) {
    /* The transform from the old pose (m_prevPose) to the new pose (m_currentPose): the walker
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

    Vector3 movement = m_position - m_previousPosition;
    Vector3 position = m_previousPosition;
    CharaColliList ignored;

    if (args.m_record && args.m_record->IsValid() && !args.m_record->m_colli.expired()) {
        ignored.push_back(args.m_record->m_colli.lock());
    }
    m_charaColli->Move(&position, &movement, false, &ignored);
    m_position = position;
    m_previousPosition = position;
}

void Walker::ApplyDamage(float damage, const Vector3 *position, const Vector3 *direction) {
    if (damage >= 1.0f) {
        /* position must be non-null (unchecked, inferred precondition): LaunchEffectAtDirection
         * takes it by reference. */
        LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, *position, direction,
                                COMMON_EFFECT_VEHICLE_HIT, 0);
        if (m_damageTimer <= 0.0f) {
            ChangeState(STATE_DAMAGE);
            AddHealth(-damage);
            m_damageTimer = 2.0f;
            AudioManager::Instance()->Play(SE_WV82_JVDAMAGE, 0, 0);
            if (!GetDriver().expired()) {
                Vibration::Start(4, GetDriver().lock()->GetUserID());
            }
        }
    }
}

void Walker::OnHitBefore(AttackCallbackParam &param) {
    if (!param.m_defender.expired()) {
        if (m_hitList.Contains(param.m_defender)) {
            param.m_isCancelled = true;
        }
        m_hitList.Add(param.m_defender);
        if (param.m_isCancelled != 0) {
            return;
        }
    }

    if (m_state != STATE_FALL) {
        param.m_isCancelled = true;
        return;
    }
    if (param.m_point.y >= m_position.y) {
        param.m_isCancelled = true;
        return;
    }
    param.m_damage = 4.0f;
    param.m_speed = m_velocity.Length();
    param.m_direction = Vector3(0.0f, -1.0f, 0.0f);
}

void Walker::OnHitAfter(AttackCallbackParam &param) {}

void Walker::OnDamage(AttackCallbackParam &param) {
    if (!param.m_attacker.expired() && m_state == STATE_FALL) {
        if (param.m_attacker.lock()->m_strength >= ATTACK_LEVEL_1 &&
            param.m_point.y < m_position.y) {
            param.m_result = ATTACK_RESULT_BLOCKED;
            return;
        }
    }

    ApplyDamage(param.m_damage, &param.m_point, &param.m_normal);
    if (GetHealth() <= 0.0f) {
        param.m_result = ATTACK_RESULT_DESTROYED;
    } else {
        param.m_result = ATTACK_RESULT_DAMAGED;
    }
}

void Walker::UpdateGround(float dt) {
    switch (m_step) {
    case 0:
        m_model->ChangeState(WalkerModel::STATE_GROUND);
        m_step++;
        break;
    }
    m_inputAcceleration = 2400.0f;
    if (m_charaColli->IsOnGround()) {
        return;
    }

    ChangeState(STATE_FALL);
}

void Walker::UpdateJump(float dt) {
    switch (m_step) {
    case 0:
        m_model->ChangeState(WalkerModel::STATE_JUMP);
        m_moveFlags.Set(FLAG_JUMP_THRUST);
        m_inputAcceleration = 0.0f;
        m_step++;
        return;
    case 1:
        if (m_model->GetFlags()->Test(WalkerModel::FLAG_JUMP_LAUNCH)) {
            m_charaColli->ClearOnGround();
            m_velocity += m_up * (GetKind() == Kind::Walker ? 400.0f : 200.0f);
            m_inputAcceleration = 2400.0f;
            m_step++;
        }
        return;
    case 2:
        if (m_moveFlags.Test(FLAG_JUMP_THRUST)) {
            m_acceleration += m_up * (GetKind() == Kind::Walker ? 500.0f : 250.0f);
            m_stateTime += dt;
            if (m_stateTime >= 1.25f) {
                m_moveFlags.Reset(FLAG_JUMP_THRUST);
            }
        } else {
            m_step++;
        }
        break;
    }

    if (Dot(m_velocity, m_up) <= 0.0f) {
        ChangeState(STATE_FALL);
    } else if (m_charaColli->IsOnGround()) {
        ChangeState(STATE_LAND);
    }
}

void Walker::UpdateFall(float dt) {
    switch (m_step) {
    case 0:
        m_model->ChangeState(WalkerModel::STATE_FALL);
        m_inputAcceleration = 2400.0f;
        m_step++;
        break;
    default:
        if (m_charaColli->IsOnGround()) {
            ChangeState(STATE_LAND);
        }
        break;
    }
}

void Walker::UpdateLand(float dt) {
    switch (m_step) {
    case 0:
        m_model->ChangeState(WalkerModel::STATE_LAND);
        m_inputAcceleration = 0.0f;
        m_step++;
        break;
    case 1:
        if (m_model->IsMotionFinished()) {
            ChangeState(STATE_GROUND);
        }
        break;
    }
}

void Walker::UpdateDamage(float dt) {
    switch (m_step) {
    case 0:
        m_model->ChangeState(WalkerModel::STATE_DAMAGE);
        m_step++;
        break;
    case 1:
        if (m_model->GetState() != WalkerModel::STATE_DAMAGE) {
            ChangeState(STATE_GROUND);
        }
        break;
    }
}

void Walker::UpdateHover(float dt) {
    switch (m_step) {
    case 0:
        m_model->ChangeState(WalkerModel::STATE_HOVER);
        m_moveFlags.Set(FLAG_HOVER);
        m_step++;
        break;
    case 1:
        if (!m_moveFlags.Test(FLAG_HOVER)) {
            ChangeState(STATE_FALL);
        } else if (m_charaColli->IsOnGround()) {
            ChangeState(STATE_LAND);
            m_moveFlags.Reset(FLAG_HOVER);
        }
        break;
    }
}

void Walker::IntegrateMotion(float dt) {
    Vector3 up(m_up);

    if (m_moveFlags.Test(FLAG_APPLY_GRAVITY)) {
        float gravity = m_charaColli->IsOnGround() ? -4000.0f : -475.0f;

        /* Within 30 degrees of upright, the ground's normal becomes the up vector. */
        float maxTilt = DegreesToRadians(30.0f);
        if (Dot(m_charaColli->m_groundNormal, Vector3(0.0f, 1.0f, 0.0f)) > std::cos(maxTilt)) {
            up = m_charaColli->m_groundNormal;
        }
        m_acceleration += up * gravity;
    }

    if (m_moveFlags.Test(FLAG_HOVER) && Dot(m_velocity, up) < 0.0f) {
        m_acceleration += up * 400.0f;
        m_dragAcross = 300.0f;
        m_dragAlong = 7.0f;
    } else {
        m_dragAcross = 25.0f;
        m_dragAlong = 2.25f;
    }

    if (!IsNearZero(m_input)) {
        Vector3 forward(0.0f, 0.0f, -1.0f);
        forward = RotateZ(forward, m_rotation.z);
        forward = RotateX(forward, m_rotation.x);
        forward = RotateY(forward, m_rotation.y);

        float speed = Dot(m_input, forward);
        speed = Max(speed, 0.05f);
        if (m_charaColli->IsOnGround()) {
            m_acceleration += forward * speed * m_inputAcceleration;
        } else {
            m_acceleration += m_input * speed * m_inputAcceleration;
        }
    }

    Vector3 velocityAcross;
    Vector3 velocityAlong;
    SplitVector(&velocityAlong, &velocityAcross, m_velocity, up);
    Vector3 accelerationAcross;
    Vector3 accelerationAlong;
    SplitVector(&accelerationAlong, &accelerationAcross, m_acceleration, up);
    ::IntegrateMotion(&m_position, &velocityAcross, &accelerationAcross, m_dragAcross, dt);
    ::IntegrateMotion(&m_position, &velocityAlong, &accelerationAlong, m_dragAlong, dt);
    m_velocity = velocityAcross + velocityAlong;
}

void Walker::TurnTowardInput(float dt) {
    if (!IsNearZero(m_input)) {
        Angle2 angles = ZAxisToAngles(-m_input);
        float turn = dt * DegreesToRadians(125.0f);
        float rate = turn / std::fabs(NormalizeAngle(m_rotation.y - angles.y));
        rate = Clamp(rate, 0.0f, 0.5f);
        m_rotation.y = LerpAngle(m_rotation.y, angles.y, rate);
        m_rotation.y = NormalizeAngle(m_rotation.y);
        if (!GetDriver().expired()) {
            boost::shared_ptr<CharInfo> driver(GetDriver().lock());
            Vector3 lookAt = m_position + m_input.Normalized() * MetersToUnits(30.0f);
            driver->ReceiveCommand(new SetLookAtPositionCommand(lookAt, 0.05f));
        }
    }
}

void Walker::CreateModel() {
    if (m_model) {
        ReleaseModel();
    }

    m_model = new WalkerModel(this);
    if (GetKind() == Kind::WalkerCannon) {
        Matrix34 *frame = m_model->GetFrameMatrix(3);
        m_cannon = new WalkerCannonModel(this, frame);
    }
    if (m_vehicleEffect) {
        static_cast<Effect *>(m_vehicleEffect)->SetMatrix(m_model->GetFrameMatrix(0));
    }
}

void Walker::UpdateModel(float dt) {
    Matrix34 matrix;
    matrix = g_identityMatrix;
    matrix.RotateY(m_rotation.y);
    matrix.RotateX(m_rotation.x);
    matrix.RotateZ(m_rotation.z);

    Vector3 position = m_position + matrix * Vector3(0.0f, -s_rideHeight, 0.0f);

    m_model->SetTransform(&position, &m_rotation);
    m_model->Update(dt);
    if (m_cannon) {
        m_cannon->Update(dt);
    }
}

void Walker::Initialize() {
    printf("%s::Initialize\n", s_name);
    SetAvailable(Kind::Walker);
    WalkerModel::RequestWalkerResources();
    RequestResourceByIndex(VehicleFile::JV_COL_HIT0_CCL, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::JV_COL_HIT1_CCL, REQUEST_FILE);
}

void Walker::Finalize() {
    printf("%s::Finalize\n", s_name);
}

TVehicleBase *Walker::Create(Kind::Id kind) {
    return new Walker(kind);
}

void WalkerCannon::Initialize() {
    printf("%s::Initialize\n", s_name);
    SetAvailable(Kind::WalkerCannon);
    WalkerModel::RequestWalkerCannonResources();
    RequestResourceByIndex(VehicleFile::JV_COL_HIT0_CCL, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::JV_COL_HIT1_CCL, REQUEST_FILE);
}

void WalkerCannon::Finalize() {
    printf("%s::Finalize\n", s_name);
}

TVehicleBase *WalkerCannon::Create(Kind::Id kind) {
    return new Walker(kind);
}

bool Walker::DisappearsWhenIdle() {
    return true;
}

bool Walker::HasWeapon() {
    return GetKind() == Kind::WalkerCannon;
}

const char *Walker::s_name = "Walker";

} // namespace Vehicle

/* The gadget descriptors and vehicle descriptions of Walker and WalkerCannon. The static
 * initialiser copies in their names. */
GadgetTypeInfo g_walkerGadgetTypeInfo = {
    Vehicle::Walker::s_name,
    Vehicle::Walker::Initialize,
    Vehicle::Walker::Finalize,
    0,
    0,
    0x80,
    0x4A,
    4,
    0,
    0,
    0,
};

const Vehicle::Description g_walkerDescription = {Vehicle::Walker::s_name, Vehicle::Walker::Create};

const char *Vehicle::WalkerCannon::s_name = "WalkerCannon";

GadgetTypeInfo g_walkerCannonGadgetTypeInfo = {
    Vehicle::WalkerCannon::s_name,
    Vehicle::WalkerCannon::Initialize,
    Vehicle::WalkerCannon::Finalize,
    0,
    0,
    0x80,
    0x4B,
    4,
    0,
    0,
    0,
};

const Vehicle::Description g_walkerCannonDescription = {Vehicle::WalkerCannon::s_name,
                                                        Vehicle::WalkerCannon::Create};
