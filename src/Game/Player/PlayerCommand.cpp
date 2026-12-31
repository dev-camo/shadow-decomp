/* The commands for players and NPCs: the members of Player::PlayerCommand and its children that are
 * not inline (PlayerCommand.h). They are at 0x80099658-0x8009DCC0 in USA (GUPE8P),
 * 0x800999E8-0x8009E050 in Japan (GUPJ8P) and 0x80099A24-0x8009E08C in PAL (GUPP8P).
 * Definitions are ordered in reverse address order for MWCC -inline deferred. */
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/PickupCharInfo.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerActingInput.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerBehaviorDarkSpin.h"
#include "Game/Player/PlayerBehaviorDriveVehicle.h"
#include "Game/Player/PlayerBehaviorElectricCircuit.h"
#include "Game/Player/PlayerBehaviorExternalControl.h"
#include "Game/Player/PlayerBehaviorGrind.h"
#include "Game/Player/PlayerBehaviorHomingAttack.h"
#include "Game/Player/PlayerBehaviorHomingJump.h"
#include "Game/Player/PlayerBehaviorLaunch.h"
#include "Game/Player/PlayerBehaviorLineHang.h"
#include "Game/Player/PlayerBehaviorPickupObject.h"
#include "Game/Player/PlayerBehaviorPickupWeapon.h"
#include "Game/Player/PlayerBehaviorSomethingHang.h"
#include "Game/Player/PlayerBehaviorThrow.h"
#include "Game/Player/PlayerBehaviorTurnOver.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerControl.h"
#include "Game/Player/PlayerControlApproach.h"
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerTargetBase.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/System/Singleton.h"
#include "Game/Player/SoundBase.h"
#include "Game/Vehicle/TVehicleBase.h"
#include "Game/Common/Target.h"
#include "Game/Common/CharCommandManager.h"
#include "Game/Camera/StageCameraSystem.h"
#include "Game/GameInfo/ItemIcon.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Weapon/WeaponBase.h"
#include "Game/Sound/SoundId.h"
#include "layout_check.h"
#include <cstdio>
#include <string>

namespace {

struct CommandName {
    Player::PlayerCommand::Type type;
    const char *name;
};

/* The names of the commands, for PlayerCommand::GetName (USA (GUPE8P) 0x804B18DC; the names of the
 * table and of its type are inferred). */
const CommandName s_commandNames[] = {
    {Player::PlayerCommand::TYPE_DUMMY, "Dummy"},
    {Player::PlayerCommand::TYPE_CANCEL_BEHAVIOR, "CancelBehavior"},
    {Player::PlayerCommand::TYPE_START_ATTACK, "StartAttack"},
    {Player::PlayerCommand::TYPE_END_ATTACK, "EndAttack"},
    {Player::PlayerCommand::TYPE_START_JUMP, "StartJump"},
    {Player::PlayerCommand::TYPE_END_JUMP, "EndJump"},
    {Player::PlayerCommand::TYPE_START_ACTION, "StartAction"},
    {Player::PlayerCommand::TYPE_END_ACTION, "EndAction"},
    {Player::PlayerCommand::TYPE_JUMP_DASH, "JumpDash"},
    {Player::PlayerCommand::TYPE_SLIDING, "Sliding"},
    {Player::PlayerCommand::TYPE_HOMING_ATTACK, "HomingAttack"},
    {Player::PlayerCommand::TYPE_HOMING_JUMP, "HomingJump"},
    {Player::PlayerCommand::TYPE_SET_LOOP_PATH, "SetLoopPath"},
    {Player::PlayerCommand::TYPE_GRIND, "Grind"},
    {Player::PlayerCommand::TYPE_SPIN_DASH, "SpinDash"},
    {Player::PlayerCommand::TYPE_DARK_SPIN, "DarkSpin"},
    {Player::PlayerCommand::TYPE_LIGHT_DASH, "LightDash"},
    {Player::PlayerCommand::TYPE_TOUCH_LINE, "TouchLine"},
    {Player::PlayerCommand::TYPE_TOUCH_HANG, "TouchHang"},
    {Player::PlayerCommand::TYPE_CHAOS_CONTROL, "ChaosControl"},
    {Player::PlayerCommand::TYPE_CHAOS_BLAST, "ChaosBlast"},
    {Player::PlayerCommand::TYPE_START_USE_WEAPON, "StartUseWeapon"},
    {Player::PlayerCommand::TYPE_CANCEL_USE_WEAPON, "CancelUseWeapon"},
    {Player::PlayerCommand::TYPE_END_USE_WEAPON, "EndUseWeapon"},
    {Player::PlayerCommand::TYPE_PICKUP_WEAPON, "PickupWeapon"},
    {Player::PlayerCommand::TYPE_CAST_WEAPON, "CastWeapon"},
    {Player::PlayerCommand::TYPE_ADD_WEAPON, "AddWeapon"},
    {Player::PlayerCommand::TYPE_GET_ITEM, "GetItem"},
    {Player::PlayerCommand::TYPE_APPROACH_CONTROL, "ApproachControl"},
    {Player::PlayerCommand::TYPE_PICKUP_OBJECT, "PickupObject"},
    {Player::PlayerCommand::TYPE_THROW, "Throw"},
    {Player::PlayerCommand::TYPE_TURN_OVER, "TurnOver"},
    {Player::PlayerCommand::TYPE_DASH, "Dash"},
    {Player::PlayerCommand::TYPE_LAUNCH, "Launch"},
    {Player::PlayerCommand::TYPE_STREAM, "Stream"},
    {Player::PlayerCommand::TYPE_GET_ON_VEHICLE, "GetOnVehicle"},
    {Player::PlayerCommand::TYPE_START_PARALLEL_MOVE, "StartParallelMove"},
    {Player::PlayerCommand::TYPE_END_PARALLEL_MOVE, "EndParallelMove"},
    {Player::PlayerCommand::TYPE_INVINCIBLE, "Invincible"},
    {Player::PlayerCommand::TYPE_IGNORE_INPUT, "IgnoreInput"},
    {Player::PlayerCommand::TYPE_IGNORE_SEARCH_PATH, "IgnoreSearchPath"},
    {Player::PlayerCommand::TYPE_SET_MOTION, "SetMotion"},
    {Player::PlayerCommand::TYPE_SET_EXTERNAL_MOTION, "SetExternalMotion"},
    {Player::PlayerCommand::TYPE_START_EXTERNAL_CONTROL, "StartExternalControl"},
    {Player::PlayerCommand::TYPE_END_EXTERNAL_CONTROL, "EndExternalControl"},
    {Player::PlayerCommand::TYPE_SET_GRAVITY, "SetGravity"},
    {Player::PlayerCommand::TYPE_PRESS_GROUND, "PressGround"},
    {Player::PlayerCommand::TYPE_TO_SUPER, "ToSuper"},
    {Player::PlayerCommand::TYPE_TO_ELECTRIC, "ToElectric"},
    {Player::PlayerCommand::TYPE_ELECTRIC_CIRCUIT, "ElectricCircuit"},
    {Player::PlayerCommand::TYPE_WAIT_TALKING, "WaitTalking"},
    {Player::PlayerCommand::TYPE_SET_LOOK_AT_POSITION, "SetLookAtPosition"},
    {Player::PlayerCommand::TYPE_ACTING_ACCELERATE, "ActingAccelerate"},
    {Player::PlayerCommand::TYPE_CANCEL_ACTING, "CancelActing"},
    {Player::PlayerCommand::TYPE_RESET_CAMERA, "ResetCamera"},
    {Player::PlayerCommand::TYPE_RESET, "Reset"},
};

} // namespace

namespace Player {

const char *PlayerCommand::GetName() const {
    for (int i = 0; i < sizeof(s_commandNames) / sizeof(s_commandNames[0]); i++) {
        if (m_type == s_commandNames[i].type) {
            return s_commandNames[i].name;
        }
    }
    return "Unknown PlayerCommand ?";
}

/* The commands of this file trust what it returns (unchecked): most assume that a player has
 * non-null component pointers (Controller *m_controller, Executer *m_executer, PlayerMotion
 * *m_motion, WeaponBase *m_weapon, Effect *m_effect, SoundBase *m_sound, and PlayerTargetBase
 * *m_target). Only ResetCommand checks m_weapon and m_effect for null, and only CancelActingCommand
 * checks m_controller for null. */
boost::shared_ptr<PlayerBase> PlayerCommand::GetPlayer(const boost::weak_ptr<CharInfo> &receiver) {
    if (!receiver.expired()) {
        boost::shared_ptr<PlayerBase> player =
            boost::dynamic_pointer_cast<PlayerBase>(receiver.lock());
        if (player) {
            return player;
        }
    }
    return boost::shared_ptr<PlayerBase>();
}

void CancelBehaviorCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Idle));
    }
    m_flags |= FLAG_RECEIVED;
}

void StartAttackCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        if (player->m_status.Test(PlayerStatus::OnGround)) {
            if (player->m_status.Test(PlayerStatus::HasWeapon)) {
                switch (player->m_weapon->GetType()) {
                case Weapon::Type::Gun:
                case Weapon::Type::Laser:
                case Weapon::Type::Lockon:
                    player->m_weapon->StartUse();
                    break;
                case Weapon::Type::Stick:
                    player->m_executer->ChangeBehavior(
                        Behavior::InitializeArgs(Behavior::Type::GroundAttack));
                    break;
                }
            } else {
                player->m_executer->ChangeBehavior(
                    Behavior::InitializeArgs(Behavior::Type::GroundAttack));
            }
        } else {
            player->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::AirAttack));
        }
        m_flags |= FLAG_RECEIVED;
    }
}

void EndAttackCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    m_flags |= FLAG_RECEIVED;
}

StartJumpCommand::StartJumpCommand(int priority) : PlayerCommand(TYPE_START_JUMP, priority) {
    m_direction.Clear();
}

StartJumpCommand::StartJumpCommand(const Vector3 &direction, int priority)
    : PlayerCommand(TYPE_START_JUMP, priority) {
    if (!IsNearZero(direction)) {
        m_direction = direction.Normalized();
    } else {
        m_direction.Clear();
    }
}

void StartJumpCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player && player->m_abilities.Test(PlayerAbility::Jump)) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsJump(m_direction));
        m_flags |= FLAG_RECEIVED;
    }
}

std::string StartJumpCommand::GetDescription() const {
    char buf[0x40];
    sprintf(buf, " Dir%6.3f % 6.3f % 6.3f", m_direction.x, m_direction.y, m_direction.z);
    return CharCommand::GetDescription() + buf;
}

void StartActionCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    m_flags |= FLAG_RECEIVED;
}

void EndActionCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    m_flags |= FLAG_RECEIVED;
}

void SlidingCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Sliding));
        m_flags |= FLAG_RECEIVED;
    }
}

void HomingAttackCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsHomingAttack(m_target));
        m_flags |= FLAG_RECEIVED;
    }
}

void HomingJumpCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsHomingJump(m_direction, false));
        m_flags |= FLAG_RECEIVED;
    }
}

void SetLoopPathCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    m_flags |= FLAG_RECEIVED;
}

void GrindCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsGrind(m_path));
        m_flags |= FLAG_RECEIVED;
    }
}

void SpinDashCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::SpinDash));
        m_flags |= FLAG_RECEIVED;
    }
}

void DarkSpinCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsDarkSpin(m_path));
        m_flags |= FLAG_RECEIVED;
    }
}

void LightDashCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::LightDash));
        m_flags |= FLAG_RECEIVED;
    }
}

void TouchLineCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsLineHang(m_charInfo, m_line));
        m_flags |= FLAG_RECEIVED;
    }
}

void TouchHangCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(
            Behavior::InitializeArgsSomethingHang(m_target, m_position, m_angles, m_hangFlags));
        m_flags |= FLAG_RECEIVED;
    }
}

void ChaosBlastCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::ChaosBlast));
        m_flags |= FLAG_RECEIVED;
    }
}

void ChaosControlCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::ChaosControl));
        m_flags |= FLAG_RECEIVED;
    }
}

void PickupWeaponCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        if (player->m_status.Test(PlayerStatus::OnGround) &&
            !player->m_status.Test(PlayerStatus::FastRun)) {
            player->m_executer->ChangeBehavior(Behavior::InitializeArgsPickupWeapon(m_weapon));
        } else {
            if (player->m_status.Test(PlayerStatus::HasWeapon)) {
                player->m_weapon->CastWeapon();
            }
            boost::shared_ptr<CharInfo> target = m_weapon.lock();
            if (target) {
                target->ReceiveCommand(new UseCommand(player->m_self));
            }
        }
        m_flags |= FLAG_RECEIVED;
    }
}

void CastWeaponCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        if (player->m_status.Test(PlayerStatus::HasWeapon)) {
            if (player->m_status.Test(PlayerStatus::OnGround) &&
                !player->m_status.Test(PlayerStatus::FastRun)) {
                player->m_executer->ChangeBehavior(Behavior::InitializeArgsPickupWeapon());
            } else {
                player->m_weapon->CastWeapon();
            }
        }
        m_flags |= FLAG_RECEIVED;
    }
}

void AddWeaponCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        if (player->m_status.Test(PlayerStatus::HasWeapon)) {
            if (m_weaponKind != player->m_weapon->GetKind()) {
                player->m_weapon->CastWeapon();
            }
        }
        player->m_weapon->AddWeapon(m_weaponKind, m_ammo);
        Vibration::Start(6, player->GetUserID());
        m_flags |= FLAG_RECEIVED;
    }
}

void GetItemCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        /* A negative player index stands for player 0 and suppresses the pickup sound. */
        int playerIdx = player->m_userID;
        bool playSound = true;
        if (playerIdx < 0) {
            playerIdx = 0;
            playSound = false;
        }
        StageStatus *stageStatus = StageStatus::Instance();
        PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(playerIdx);
        if (playerStatus) {
            switch (m_item) {
            case ITEM_HERO_GAUGE:
                stageStatus->m_gauges.Add(HeroDarkGauges::HERO, m_count);
                break;
            case ITEM_DARK_GAUGE:
                stageStatus->m_gauges.Add(HeroDarkGauges::DARK, m_count);
                break;
            case ITEM_RING:
                playerStatus->AddRings(m_count);
                playSound = false;
                break;
            case ITEM_RECOVER:
                if (!player->m_vehicle.expired()) {
                    player->m_vehicle.lock()->RestoreHealth();
                    AudioManager::Instance()->Play(SE_SY32_REGAIN, 0, 0);
                }
                break;
            case ITEM_1UP:
                playerStatus->m_lives.Add(1);
                break;
            case ITEM_BLANK:
                AudioManager::Instance()->Play(SE_SY31_EMPTY, 0, 0);
                break;
            }
            if (m_showIcon) {
                ItemIcon::ManagerSingleton::Instance()->CreateIconForItem(playerIdx, m_item,
                                                                          m_count);
            }
            player->m_effect->StartItemEffect(m_item);
        }
        if (playSound) {
            player->m_sound->PlaySound(0x18);
        }
        m_flags |= FLAG_RECEIVED;
    }
}

void ApproachControlCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_controller->ChangeControl(Control::InitializeArgsApproach(m_action, m_target));
        m_flags |= FLAG_RECEIVED;
    }
}

void PickupObjectCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsPickupObject(m_target));
        m_flags |= FLAG_RECEIVED;
    }
}

void ThrowCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsThrow(m_object));
        m_flags |= FLAG_RECEIVED;
    }
}

void TurnOverCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsTurnOver(m_target));
        m_flags |= FLAG_RECEIVED;
    }
}

LaunchCommand::LaunchCommand(int launchFlags, int priority)
    : PlayerCommand(TYPE_LAUNCH, priority), m_launchFlags(launchFlags) {}

void LaunchCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsLaunch(m_launchFlags));
        m_flags |= FLAG_RECEIVED;
    }
}

StreamCommand::StreamCommand(bool enable, int priority)
    : PlayerCommand(TYPE_STREAM, priority), m_enable(enable) {}

void StreamCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player && m_enable != 0) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Stream));
        m_flags |= FLAG_RECEIVED;
    }
}

GetOnVehicleCommand::GetOnVehicleCommand(const boost::weak_ptr<Vehicle::TVehicleBase> &vehicle,
                                         int priority)
    : PlayerCommand(TYPE_GET_ON_VEHICLE, priority) {
    m_vehicle = vehicle;
}

GetOnVehicleCommand::~GetOnVehicleCommand() {}

void GetOnVehicleCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsDriveVehicle(m_vehicle));
        m_flags |= FLAG_RECEIVED;
    }
}

void StartParallelMoveCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_status.Set(PlayerStatus::ParallelMove);
        m_flags |= FLAG_RECEIVED;
    }
}

void EndParallelMoveCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_status.Reset(PlayerStatus::ParallelMove);
        m_flags |= FLAG_RECEIVED;
    }
}

void InvincibleCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->SetInvincible(m_enable);
        m_flags |= FLAG_RECEIVED;
    }
}

void IgnoreInputCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        bool cleared = false;
        switch (m_kind) {
        case KIND_INPUT:
            switch (m_mode) {
            case MODE_TIME:
                player->IgnoreInputForTime(m_seconds);
                cleared = true;
                break;
            case MODE_UNTIL_FALL:
                player->IgnoreInputUntilFall();
                cleared = true;
                break;
            case MODE_START:
                player->StartIgnoreInput();
                cleared = true;
                break;
            case MODE_END:
                player->EndIgnoreInput();
                break;
            }
            if (cleared) {
                CharCommandManagerSingleton::Instance()->Cancel(CharCommandManager::PRIORITY_1);
                CharCommandManagerSingleton::Instance()->Cancel(CharCommandManager::PRIORITY_2);
            }
            break;
        case KIND_ACCELERATION:
            switch (m_mode) {
            case MODE_TIME:
                player->IgnoreAccelForTime(m_seconds);
                cleared = true;
                break;
            case MODE_UNTIL_FALL:
                player->IgnoreAccelUntilFall();
                cleared = true;
                break;
            case MODE_START:
                player->StartIgnoreAccel();
                cleared = true;
                break;
            case MODE_END:
                player->EndIgnoreAccel();
                break;
            }
            if (cleared) {
                CharCommandManagerSingleton::Instance()->Cancel(CharCommandManager::PRIORITY_1);
            }
            break;
        }
        m_flags |= FLAG_RECEIVED;
    }
}

void SetMotionCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_motion->SetMotion(m_state, m_blendFrames);
        m_flags |= FLAG_RECEIVED;
    }
}

void SetExternalMotionCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_motion->SetExternalMotion(m_motion, m_blendFrames);
        m_flags |= FLAG_RECEIVED;
    }
}

std::string SetExternalMotionCommand::GetDescription() const {
    char buf[0x40];
    sprintf(buf, " %4d %4d %4d T%6.3f", m_motion.body, m_motion.leftHand, m_motion.rightHand,
            m_blendFrames);
    return CharCommand::GetDescription() + buf;
}

void StartExternalControlCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        if (!m_controller.expired()) {
            m_controlFlags |= Behavior::ExternalControl::CONTROL_HAS_CONTROLLER;
        }
        if (m_position != NULL) {
            m_controlFlags |= Behavior::ExternalControl::CONTROL_POSITION;
        }
        if (m_rotation != NULL) {
            m_controlFlags |= Behavior::ExternalControl::CONTROL_ROTATION;
        }
        player->m_executer->ChangeBehavior(Behavior::InitializeArgsExternalControl(
            m_controller, m_position, m_rotation, m_controlFlags));
        m_flags |= FLAG_RECEIVED;
    }
}

SetGravityCommand::SetGravityCommand(const Vector3 &direction, int priority)
    : PlayerCommand(TYPE_SET_GRAVITY, priority) {
    if (!IsNearZero(direction)) {
        m_direction = direction.Normalized();
    } else {
        m_direction = Vector3(0.0f, 1.0f, 0.0f);
    }
}

SetGravityCommand::~SetGravityCommand() {}

void SetGravityCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        /* The original does not mark the command as received here (same in PressGroundCommand). */
        player->m_worldUp = m_direction;
    }
}

std::string SetGravityCommand::GetDescription() const {
    char buf[0x40];
    /* Original bug (USA (GUPE8P) 0x8009A234..0x8009A254): passes three float arguments to "%4d"
     * integer format specifiers (undefined behaviour, reproduced verbatim for byte matching). */
    sprintf(buf, " %4d %4d %4d", m_direction.x, m_direction.y, m_direction.z);
    return CharCommand::GetDescription() + buf;
}

PressGroundCommand::PressGroundCommand(int priority) : PlayerCommand(TYPE_PRESS_GROUND, priority) {}

PressGroundCommand::~PressGroundCommand() {}

void PressGroundCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        /* The original does not mark the command as received here (same in SetGravityCommand). */
        player->m_status.Set(PlayerStatus::OnGround);
    }
}

ToSuperCommand::ToSuperCommand(bool enable) : PlayerCommand(TYPE_TO_SUPER, 4), m_enable(enable) {}

ToSuperCommand::~ToSuperCommand() {}

void ToSuperCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        if (m_enable != 0) {
            if (!player->m_status.Test(PlayerStatus::Super)) {
                player->m_effect->StartSuper();
            }
            if (!player->m_executer->IsBehavior(Behavior::Type::Super)) {
                player->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Idle));
            }
        } else {
            if (player->m_status.Test(PlayerStatus::Super)) {
                player->m_effect->StopSuper();
            }
            if (player->m_executer->IsBehavior(Behavior::Type::Super)) {
                player->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Fall));
            }
        }
        m_flags |= FLAG_RECEIVED;
    }
}

void ElectricCircuitCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_executer->ChangeBehavior(
            Behavior::InitializeArgsElectricCircuit(m_path, m_blendRotation));
        m_flags |= FLAG_RECEIVED;
    }
}

SetLookAtPositionCommand::SetLookAtPositionCommand(const Vector3 &position, float seconds)
    : PlayerCommand(TYPE_SET_LOOK_AT_POSITION, 4), m_position(position), m_seconds(seconds) {}

SetLookAtPositionCommand::~SetLookAtPositionCommand() {}

void SetLookAtPositionCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        player->m_target->SetLookAtPosition(m_position, m_seconds);
        m_flags |= FLAG_RECEIVED;
    }
}

ActingAccelerateCommand::ActingAccelerateCommand(float seconds, const Vector3 &direction)
    : PlayerCommand(TYPE_ACTING_ACCELERATE, 4), m_seconds(seconds), m_direction(direction) {}

void ActingAccelerateCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        CreateAccelerateInput(player->m_controller, player, m_direction, m_seconds);
        m_flags |= FLAG_RECEIVED;
    }
}

CancelActingCommand::CancelActingCommand(int priority)
    : PlayerCommand(TYPE_CANCEL_ACTING, priority) {}

void CancelActingCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        if (player->m_controller) {
            player->m_controller->CancelActing();
        }
        m_flags |= FLAG_RECEIVED;
    }
}

void ResetCameraCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        boost::shared_ptr<Player> player = boost::dynamic_pointer_cast<Player>(info);
        if (player) {
            PJSCamera::StageCameraSystem::Instance()->ResetCamera(player->GetUserID());
        }
        m_flags |= FLAG_RECEIVED;
    }
}

ResetCommand::ResetCommand() : PlayerCommand(TYPE_RESET, 0) {}

ResetCommand::~ResetCommand() {}

void ResetCommand::Execute(const boost::weak_ptr<CharInfo> &receiver) {
    boost::shared_ptr<PlayerBase> player = GetPlayer(receiver);
    if (player) {
        if (player->m_weapon && !player->m_status.Test(PlayerStatus::WeaponLocked)) {
            player->m_weapon->RemoveWeapon();
        }
        player->DropHeldObject();
        if (player->m_effect) {
            player->m_effect->ClearBarrierImmediate();
        }
        player->m_status.Reset(PlayerStatus::ParallelMove);
        player->ClearInvincibleTime();
        m_flags |= FLAG_RECEIVED;
    }
    /* Even when receiver is not a PlayerBase. */
    CharCommandManagerSingleton::Instance()->Cancel(CharCommandManager::PRIORITY_1);
    CharCommandManagerSingleton::Instance()->Cancel(CharCommandManager::PRIORITY_2);
    CharCommandManagerSingleton::Instance()->Cancel(CharCommandManager::PRIORITY_3);
    CharCommandManagerSingleton::Instance()->Cancel(CharCommandManager::PRIORITY_4);
    CharCommandManagerSingleton::Instance()->Cancel(CharCommandManager::PRIORITY_5);
    CharCommandManagerSingleton::Instance()->Cancel(CharCommandManager::PRIORITY_6);
}

} // namespace Player
