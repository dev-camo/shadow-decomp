/* Player::Behavior::DriveVehicle (class name from RTTI): DriveVehicle behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorDriveVehicle.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerOption.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/TVehicleBase.h"
#include "Game/StageStatus.h"
#include "Game/WeaponBase.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_vector_types.h"

namespace {

/* Foot IK offset and rotation (in radians) for vehicle kind 7 (struct, member, and variable names
 * inferred; initialized at startup at USA (GUPE8P) 0x8007EEF8 into .bss 0x80576780 and
 * 0x80576798). */
struct FootOffset {
    FootOffset(const Vector3 &pos, const UnkRotation3 &rot) : position(pos), rotation(rot) {}

    /* 0x00 */ Vector3 position;
    /* 0x0C */ UnkRotation3 rotation;
};

const FootOffset s_rightFootOffset(Vector3(MetersToUnits(0.2f), MetersToUnits(-0.415f),
                                           MetersToUnits(0.2f)),
                                   UnkRotation3(DegreesToRadians(180.0f), DegreesToRadians(-35.0f),
                                                DegreesToRadians(0.0f)));
const FootOffset s_leftFootOffset(Vector3(MetersToUnits(-0.17f), MetersToUnits(-0.415f),
                                          MetersToUnits(-0.1f)),
                                  UnkRotation3(DegreesToRadians(180.0f), DegreesToRadians(10.0f),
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
    const InitializeArgsDriveVehicle &vehArgs =
        static_cast<const InitializeArgsDriveVehicle &>(args);
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = vehArgs.m_vehicle.lock();
    if (vehicle.get() != 0 && vehicle->fn_801B67C4().expired()) {
        return true;
    }
    return false;
}

void DriveVehicle::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsDriveVehicle &vehArgs =
        static_cast<const InitializeArgsDriveVehicle &>(args);
    m_flags.Clear();
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = vehArgs.m_vehicle.lock();
    if (vehicle.get() == 0) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        return;
    }
    boost::weak_ptr<CharInfo> opt0 = m_player->m_options->GetOption(PlayerOptions::OPTION_INTERNAL);
    if (!vehicle->fn_801B67CC(opt0)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        return;
    }
    boost::weak_ptr<CharInfo> opt1 = m_player->m_options->GetOption(PlayerOptions::OPTION_EXTERNAL);
    vehicle->fn_801B66F4(opt1);
    if (m_player->m_status.Test(PlayerStatus::HasWeapon) &&
        m_player->m_weapon->UnkSlot6() == Weapon::Type::Stick) {
        m_player->m_weapon->UnkSlot11();
    }
    m_vehicle = vehArgs.m_vehicle;
    m_player->m_vehicle = m_vehicle;
    m_player->m_status.Set(PlayerStatus::Drive);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_status.Set(PlayerStatus::NoCollision);
    m_player->m_status.Set(PlayerStatus::AimWithBody);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    if (vehicle->fn_801B624C()) {
        m_player->m_abilities.Set(PlayerAbility::UseVehicleWeapon);
        m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    }
    if (vehicle->fn_801B6244()) {
        m_player->m_status.Set(PlayerStatus::InputWithoutCamera);
    }
    m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 5.0f);
    m_player->m_motion->SetLookAtTarget(true);
    m_player->field_0x18.Clear();
    m_passedTime = 0.0f;
    m_startPos = m_player->m_position;
    m_startRot = m_player->m_rotation;
    m_mode = 0;
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->field_0x54);
    if (playerStatus != 0) {
        playerStatus->m_buttons.SetVehicleKind(vehicle->fn_801B6938());
        playerStatus->m_vehicle.SetMaxHealth(vehicle->fn_801B6564());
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
    if (m_player->m_motion != 0) {
        m_player->m_motion->SetLookAtTarget(true);
    }
    fn_8007DDA4();
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->field_0x54);
    playerStatus->m_buttons.SetVehicleKind(0);
}

void DriveVehicle::OnCommand(CharCommand *command) {
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
    if (vehicle.get() == 0) {
        return;
    }
    switch (command->m_type) {
    case 0x111:
    case 0x112:
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 1:
        if (m_flags.Test(1)) {
            AccelerateInputCommand *accelCmd = static_cast<AccelerateInputCommand *>(command);
            vehicle->ReceiveCommand(new AccelerateInputCommand(accelCmd->m_vector, 4));
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    case 0x15:
        if (m_flags.Test(1)) {
            ControlVehicleCommand *ctrlCmd = static_cast<ControlVehicleCommand *>(command);
            vehicle->ReceiveCommand(new ControlVehicleCommand(ctrlCmd->m_control, 4));
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void DriveVehicle::Update(float dt) {
    m_passedTime += dt;
    if (m_vehicle.expired()) {
        m_flags.Set(0);
    } else {
        boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
        switch (m_mode) {
        case 0:
            fn_8007DC60();
            break;
        case 1:
            fn_8007E51C();
            break;
        }
        PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->field_0x54);
        if (playerStatus != 0) {
            playerStatus->m_vehicle.SetHealth(vehicle->fn_801B64F8());
        }
        if (m_flags.Test(2)) {
            m_player->m_motion->SetRequestedFrame(vehicle->fn_801B6224());
        }
        vehicle->fn_801B66AC(m_player->m_status.Test(PlayerStatus::IgnoreInput));
    }
    if (!fn_8000A950(dt)) {
        m_player->field_0x18 = (m_player->m_position - m_player->m_previousPosition) * (1.0f / dt);
    }
    AlignToNormal(m_player, m_player->m_up);
    if (m_flags.Test(0)) {
        fn_8007DDA4();
        m_player->m_executer->ChangeBehavior(InitializeArgsJump(m_player->GetUp()));
    }
}

void DriveVehicle::fn_8007E51C() {
    Vector3 pos;
    UnkRotation3 rot;
    fn_8007E28C(&pos, &rot);
    m_player->m_position = pos;
    m_player->m_rotation = rot;
}

void DriveVehicle::fn_8007E28C(Vector3 *outPos, UnkRotation3 *outRot) {
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
    if (vehicle.get() != 0) {
        vehicle->GetPosition(outPos, outRot);
        Matrix34 mat(lbl_805E0720);
        mat.RotateY(outRot->y);
        mat.RotateX(outRot->x);
        mat.RotateZ(outRot->z);
        *outPos += mat * Vector3(0.0f, m_player->GetRadius(), 0.0f);
        switch (vehicle->fn_801B6938()) {
        case 7:
            if (m_flags.Test(1)) {
                Matrix34 rightFoot(Matrix34::Translation(*outPos));
                rightFoot.RotateY(outRot->y);
                rightFoot.RotateX(outRot->x);
                rightFoot.RotateZ(outRot->z);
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
            outRot->x = 0.0f;
            outRot->z = 0.0f;
            break;
        }
    } else {
        *outPos = m_player->m_position;
        *outRot = m_player->m_rotation;
    }
}

void DriveVehicle::fn_8007E124() {
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
    if (vehicle.get() != 0) {
        vehicle->fn_801B62C4(m_player->m_self);
        m_flags.Set(1);
        if (vehicle->fn_801B622C()) {
            m_flags.Set(2);
        }
        if (m_player->m_motion != 0) {
            vehicle->SetMaterialParam(m_player->m_motion->GetMaterialParam());
        }
    }
    m_player->m_status.Set(PlayerStatus::InVehicle);
}

void DriveVehicle::fn_8007DDA4() {
    boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
    if (vehicle.get() != 0) {
        vehicle->fn_801B6254();
        boost::weak_ptr<CharInfo> opt0 =
            m_player->m_options->GetOption(PlayerOptions::OPTION_INTERNAL);
        vehicle->fn_801B6718(opt0);
        vehicle->SetMaterialParam(0);
        m_vehicle.reset();
    }
    m_player->m_vehicle.reset();
    m_flags.Reset(1);
    m_flags.Reset(2);
    m_player->m_motion->ClearIKTarget(PlayerMotion::LIMB_RIGHT_LEG);
    m_player->m_motion->ClearIKTarget(PlayerMotion::LIMB_LEFT_LEG);
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->field_0x54);
    if (playerStatus != 0) {
        playerStatus->m_vehicle.SetHealth(0.0f);
    }
    m_player->m_status.Reset(PlayerStatus::InVehicle);
}

void DriveVehicle::fn_8007DC60() {
    Vector3 targetPos;
    UnkRotation3 targetRot;
    fn_8007E28C(&targetPos, &targetRot);
    if (m_passedTime >= 0.5f) {
        m_passedTime = 0.0f;
        fn_8007E51C();
        m_player->m_motion->SetMotion(PlayerMotion::STATE_IDLE, 5.0f);
        fn_8007E124();
        fn_8034DF48(6, m_player->field_0x54);
        m_mode = 1;
    } else {
        float t = m_passedTime / 0.5f;
        m_player->m_position =
            GetParabolaPosition(m_startPos, targetPos, m_player->m_up * -100.0f, t);
        m_player->m_rotation = fn_8040F16C(&m_startRot, &targetRot, 2, t);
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
