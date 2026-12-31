/* Player::Behavior::DriveVehicle (class name from RTTI): the player jumps onto a vehicle and drives
 * it. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorDriveVehicle.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommand.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerOption.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/Vehicle/TVehicleBase.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Weapon/WeaponBase.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Common/CharacterTable.h"
#include "Game/Math/Geometry.h"

namespace {

/* Position and rotation of each foot relative to where the player stands on the AirSaucer (names
 * inferred). */
struct FootOffset {
    FootOffset(const Vector3 &pos, const Angle3 &rot) : position(pos), rotation(rot) {}

    /* 0x00 */ Vector3 position;
    /* 0x0C */ Angle3 rotation;
};

const FootOffset s_rightFootOffset(Vector3(MetersToUnits(0.2f), MetersToUnits(-0.415f),
                                           MetersToUnits(0.2f)),
                                   Angle3(DegreesToRadians(180.0f), DegreesToRadians(-35.0f),
                                          DegreesToRadians(0.0f)));
const FootOffset s_leftFootOffset(Vector3(MetersToUnits(-0.17f), MetersToUnits(-0.415f),
                                          MetersToUnits(-0.1f)),
                                  Angle3(DegreesToRadians(180.0f), DegreesToRadians(10.0f),
                                         DegreesToRadians(0.0f)));

const FootOffset *s_footOffsets[2] = {&s_rightFootOffset, &s_leftFootOffset};

} // namespace

namespace Player {
namespace Behavior {

static const char *s_name = "DriveVehicle";

DriveVehicle::DriveVehicle(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::DriveVehicle) {}

DriveVehicle::~DriveVehicle() {}

bool DriveVehicle::CanInitialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsDriveVehicle &vehicleArgs =
        static_cast<const InitializeArgsDriveVehicle &>(args);
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = vehicleArgs.m_vehicle.lock();
    if (vehicle && vehicle->GetDriver().expired()) {
        return true;
    }
    return false;
}

void DriveVehicle::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsDriveVehicle &vehicleArgs =
        static_cast<const InitializeArgsDriveVehicle &>(args);
    m_flags.Clear();
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = vehicleArgs.m_vehicle.lock();
    if (!vehicle) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        return;
    }
    boost::weak_ptr<CharInfo> driver =
        m_player->m_options->GetOption(PlayerOptions::OPTION_INTERNAL);
    if (!vehicle->SetDriver(driver)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        return;
    }
    boost::weak_ptr<CharInfo> shotOwner =
        m_player->m_options->GetOption(PlayerOptions::OPTION_EXTERNAL);
    vehicle->SetShotOwner(shotOwner);
    if (m_player->m_status.Test(PlayerStatus::HasWeapon) &&
        m_player->m_weapon->GetType() == Weapon::Type::Stick) {
        m_player->m_weapon->CastWeapon();
    }
    m_vehicle = vehicleArgs.m_vehicle;
    m_player->m_vehicle = m_vehicle;
    m_player->m_status.Set(PlayerStatus::Drive);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_status.Set(PlayerStatus::NoCollision);
    m_player->m_status.Set(PlayerStatus::AimWithBody);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    if (vehicle->HasWeapon()) {
        m_player->m_abilities.Set(PlayerAbility::UseVehicleWeapon);
        m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    }
    if (vehicle->UsesInputWithoutCamera()) {
        m_player->m_status.Set(PlayerStatus::InputWithoutCamera);
    }
    m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 5.0f);
    m_player->m_motion->SetLookAtTarget(true);
    m_player->m_velocity.Clear();
    m_passedTime = 0.0f;
    m_startPos = m_player->m_position;
    m_startRot = m_player->m_rotation;
    m_mode = MODE_BOARDING;
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->GetUserID());
    if (playerStatus) {
        playerStatus->m_buttons.SetVehicleKind(vehicle->GetKind());
        playerStatus->m_vehicle.SetMaxHealth(vehicle->GetMaxHealth());
    }
}

void DriveVehicle::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Drive);
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::NoCollision);
    m_player->m_status.Reset(PlayerStatus::AimWithBody);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_abilities.Reset(PlayerAbility::UseVehicleWeapon);
    m_player->m_status.Reset(PlayerStatus::InputWithoutCamera);
    if (m_player->m_motion) {
        m_player->m_motion->SetLookAtTarget(true);
    }
    LeaveVehicle();
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->GetUserID());
    playerStatus->m_buttons.SetVehicleKind(Vehicle::Kind::None);
}

void DriveVehicle::OnCommand(CharCommand *command) {
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
    if (!vehicle) {
        return;
    }
    switch (command->m_type) {
    case PlayerCommand::TYPE_TOUCH_LINE:
    case PlayerCommand::TYPE_TOUCH_HANG:
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_ACCELERATE_INPUT:
        if (m_flags.Test(FLAG_DRIVING)) {
            AccelerateInputCommand *accelerateCommand =
                static_cast<AccelerateInputCommand *>(command);
            vehicle->ReceiveCommand(new AccelerateInputCommand(accelerateCommand->m_input, 4));
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    case CharCommand::TYPE_CONTROL_VEHICLE:
        if (m_flags.Test(FLAG_DRIVING)) {
            ControlVehicleCommand *controlCommand = static_cast<ControlVehicleCommand *>(command);
            vehicle->ReceiveCommand(new ControlVehicleCommand(controlCommand->m_control, 4));
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void DriveVehicle::Update(float dt) {
    m_passedTime += dt;
    if (m_vehicle.expired()) {
        m_flags.Set(FLAG_LEAVE);
    } else {
        boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
        switch (m_mode) {
        case MODE_BOARDING:
            UpdateBoarding();
            break;
        case MODE_DRIVING:
            UpdateSeat();
            break;
        }
        PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->GetUserID());
        if (playerStatus) {
            playerStatus->m_vehicle.SetHealth(vehicle->GetHealth());
        }
        if (m_flags.Test(FLAG_FRAME_FROM_VEHICLE)) {
            m_player->m_motion->SetRequestedFrame(vehicle->GetDriverMotionFrame());
        }
        vehicle->SetInputIgnored(m_player->m_status.Test(PlayerStatus::IgnoreInput));
    }
    if (!IsNearZero(dt)) {
        m_player->m_velocity = (m_player->m_position - m_player->m_previousPosition) * (1.0f / dt);
    }
    AlignToNormal(m_player, m_player->m_up);
    if (m_flags.Test(FLAG_LEAVE)) {
        LeaveVehicle();
        m_player->m_executer->ChangeBehavior(InitializeArgsJump(m_player->GetUp()));
    }
}

void DriveVehicle::UpdateSeat() {
    Vector3 position;
    Angle3 rotation;
    GetSeatTransform(&position, &rotation);
    m_player->m_position = position;
    m_player->m_rotation = rotation;
}

void DriveVehicle::GetSeatTransform(Vector3 *position, Angle3 *rotation) {
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
    if (vehicle) {
        vehicle->GetSeatTransform(position, rotation);
        Matrix34 mat(g_identityMatrix);
        mat.RotateY(rotation->y);
        mat.RotateX(rotation->x);
        mat.RotateZ(rotation->z);
        *position += mat * Vector3(0.0f, m_player->GetRadius(), 0.0f);
        switch (vehicle->GetKind()) {
        case Vehicle::Kind::AirSaucer:
            if (m_flags.Test(FLAG_DRIVING)) {
                Matrix34 rightFoot(Matrix34::Translation(*position));
                rightFoot.RotateY(rotation->y);
                rightFoot.RotateX(rotation->x);
                rightFoot.RotateZ(rotation->z);
                Matrix34 leftFoot(rightFoot);
                rightFoot.Translate(s_footOffsets[0]->position);
                rightFoot.RotateY(s_footOffsets[0]->rotation.y);
                rightFoot.RotateX(s_footOffsets[0]->rotation.x);
                rightFoot.RotateZ(s_footOffsets[0]->rotation.z);
                m_player->m_motion->SetIKTarget(PlayerMotion::LIMB_RIGHT_LEG, rightFoot);
                leftFoot.Translate(s_footOffsets[1]->position);
                leftFoot.RotateY(s_footOffsets[1]->rotation.y);
                leftFoot.RotateX(s_footOffsets[1]->rotation.x);
                leftFoot.RotateZ(s_footOffsets[1]->rotation.z);
                m_player->m_motion->SetIKTarget(PlayerMotion::LIMB_LEFT_LEG, leftFoot);
            }
            rotation->x = 0.0f;
            rotation->z = 0.0f;
            break;
        }
    } else {
        *position = m_player->m_position;
        *rotation = m_player->m_rotation;
    }
}

void DriveVehicle::StartDriving() {
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
    if (vehicle) {
        vehicle->StartDriving(m_player->m_self);
        m_flags.Set(FLAG_DRIVING);
        if (vehicle->ProvidesDriverMotionFrame()) {
            m_flags.Set(FLAG_FRAME_FROM_VEHICLE);
        }
        if (m_player->m_motion) {
            vehicle->SetMaterialParam(m_player->m_motion->GetMaterialParam());
        }
    }
    m_player->m_status.Set(PlayerStatus::InVehicle);
}

void DriveVehicle::LeaveVehicle() {
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
    if (vehicle) {
        vehicle->StopDriving();
        boost::weak_ptr<CharInfo> driver =
            m_player->m_options->GetOption(PlayerOptions::OPTION_INTERNAL);
        vehicle->ReleaseDriver(driver);
        vehicle->SetMaterialParam(0);
        m_vehicle.reset();
    }
    m_player->m_vehicle.reset();
    m_flags.Reset(FLAG_DRIVING);
    m_flags.Reset(FLAG_FRAME_FROM_VEHICLE);
    m_player->m_motion->ClearIKTarget(PlayerMotion::LIMB_RIGHT_LEG);
    m_player->m_motion->ClearIKTarget(PlayerMotion::LIMB_LEFT_LEG);
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->GetUserID());
    if (playerStatus) {
        playerStatus->m_vehicle.SetHealth(0.0f);
    }
    m_player->m_status.Reset(PlayerStatus::InVehicle);
}

void DriveVehicle::UpdateBoarding() {
    Vector3 targetPos;
    Angle3 targetRot;
    GetSeatTransform(&targetPos, &targetRot);
    if (m_passedTime >= 0.5f) {
        m_passedTime = 0.0f;
        UpdateSeat();
        m_player->m_motion->SetMotion(PlayerMotion::STATE_IDLE, 5.0f);
        StartDriving();
        Vibration::Start(6, m_player->GetUserID());
        m_mode = MODE_DRIVING;
    } else {
        float t = m_passedTime / 0.5f;
        m_player->m_position =
            GetParabolaPosition(m_startPos, targetPos, m_player->m_up * -100.0f, t);
        m_player->m_rotation = SlerpRotation(&m_startRot, &targetRot, ROTATE_ORDER_ZXY, t);
    }
}

Behavior *DriveVehicle::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new DriveVehicle(player);
}

void DriveVehicle::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_driveVehicleBehaviorDesc = {DriveVehicle::Create,
                                                 DriveVehicle::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
