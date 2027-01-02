#include "Game/Player/PlayerControlUserInput.h"

#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerInput.h"
#include "Game/Player/PlayerTargetBase.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/Player/SoundBase.h"
#include "Game/Vehicle/VehicleBase.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/GameState/GameState.h"
#include "Game/Player/PlayerPath.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Stage/StageStatus.h"
#include "Game/GameInfo/VehicleArrow.h"
#include "Game/Collision/CharaColliMoveRecord.h"
#include "Game/Player/Npc/HideDistantNpc.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/PlayerKind.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;

namespace Player {
namespace Control {

const char *UserInput::s_name = "UserInput";

namespace {

/* The LightDash target search range (name inferred). */
static const float s_lightDashDistance = MetersToUnits(5.0f);

} // namespace

UserInput::UserInput(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, Type::UserInput) {}

UserInput::~UserInput() {}

void UserInput::Initialize(Type::Id previousId, const InitializeArgs &args) {
    (void)previousId;
    (void)args;
    m_indicator = VehicleArrow::Create();
}

void UserInput::Finalize(Type::Id nextId) {
    (void)nextId;
}

void UserInput::Update(float dt) {
    (void)dt;
    if (m_player->GetCategory() == CharInfo::CATEGORY_NPC) {
        if (HideDistantNpc(m_player->m_self, m_player->m_position)) {
            return;
        }
        if (!CheckIdleTime()) {
            return;
        }
    }

    PlayerInput *input = m_player->GetInput();
    if (m_indicator) {
        m_indicator->SetVisible(false);
    }

    if (g_gameState.currentStage.IsStopped() ||
        m_player->m_status.Test(PlayerStatus::IgnoreInput)) {
        if (m_player->m_status.Test(PlayerStatus::UseWeapon)) {
            m_player->ReceiveCommand(new EndUseWeaponCommand(2));
        }
        if (m_player->m_status.Test(PlayerStatus::Drive) &&
            m_player->m_abilities.Test(PlayerAbility::UseVehicleWeapon)) {
            m_player->ReceiveCommand(
                new ControlVehicleCommand(ControlVehicleCommand::CONTROL_ATTACK_RELEASED, 2));
        }
        ClearCommandY();
        return;
    }

    if (IsParallelMovePressed(input)) {
        if (!m_player->m_status.Test(PlayerStatus::ParallelMove)) {
            m_player->ReceiveCommand(new StartParallelMoveCommand(1));
        }
    } else if (m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        m_player->ReceiveCommand(new EndParallelMoveCommand(1));
    }

    if (!g_gameState.sequence.isHardMode) {
        MissionManager *mgr = MissionManager::Instance();
        Mission::Type::Id cur = mgr->m_selected;
        Mission::Type::Id next = cur;
        if ((input->m_pressed & PlayerInput::BUTTON_DARK_MISSION) != 0) {
            next = Mission::Type::Dark;
        }
        if ((input->m_pressed & PlayerInput::BUTTON_NORMAL_MISSION) != 0) {
            next = Mission::Type::Normal;
        }
        if ((input->m_pressed & PlayerInput::BUTTON_HERO_MISSION) != 0) {
            next = Mission::Type::Hero;
        }
        if (next != cur) {
            if (mgr->IsSelectable(next)) {
                mgr->SelectMission(next);
            } else {
                m_player->m_sound->PlaySound(0);
            }
        }
    }

    if ((input->m_released & PlayerInput::BUTTON_ATTACK) != 0) {
        m_player->ReceiveCommand(new EndAttackCommand(2));
    }
    if ((input->m_pressed & PlayerInput::BUTTON_ACTION) != 0) {
        m_player->ReceiveCommand(new StartActionCommand(2));
    }
    if ((input->m_released & PlayerInput::BUTTON_ACTION) != 0) {
        m_player->ReceiveCommand(new EndActionCommand(2));
    }

    Vector3 moveDir = GetMoveDirection(input);
    if (!m_player->m_status.Test(PlayerStatus::IgnoreAccel) && !IsNearZero(moveDir)) {
        m_player->ReceiveCommand(new AccelerateInputCommand(moveDir, 1));
    }

    CommandPair cmdX = {0, 0};
    CommandPair cmdA = {0, 0};
    CommandPair cmdB = {0, 0};
    CommandPair cmdY = {0, 0};
    boost::shared_ptr<CharInfo> targetA(m_player);
    boost::shared_ptr<CharInfo> targetB(m_player);
    SetupCommands(input, moveDir, targetA, targetB, &cmdX, &cmdA, &cmdB, &cmdY);
    UpdateActionButtons(&cmdX, &cmdA, &cmdB, &cmdY);

    bool consumed = false;
    if (cmdB.press) {
        if ((input->m_pressed & PlayerInput::BUTTON_ACTION) != 0) {
            targetB->ReceiveCommand(cmdB.press);
            if (targetB != m_player) {
                consumed = true;
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
                /* Not in the USA versions: when the B command sent to another character is a
                 * UseCommand, call PlayerBase::IgnoreInputForTime with 0.25f. */
                if (cmdB.press->m_type == CharCommand::TYPE_USE) {
                    m_player->IgnoreInputForTime(0.25f);
                }
#endif
            }
        } else {
            delete cmdB.press;
        }
    }
    if (cmdB.release) {
        if ((input->m_released & PlayerInput::BUTTON_ACTION) != 0) {
            targetB->ReceiveCommand(cmdB.release);
        } else {
            delete cmdB.release;
        }
    }
    if (cmdA.press) {
        if ((input->m_pressed & PlayerInput::BUTTON_JUMP) != 0 && !consumed) {
            targetA->ReceiveCommand(cmdA.press);
            if (targetA != m_player) {
                consumed = true;
            }
        } else {
            delete cmdA.press;
        }
    }
    if (cmdA.release) {
        if ((input->m_released & PlayerInput::BUTTON_JUMP) != 0) {
            targetA->ReceiveCommand(cmdA.release);
        } else {
            delete cmdA.release;
        }
    }
    if (cmdX.press) {
        if ((input->m_pressed & PlayerInput::BUTTON_ATTACK) != 0 && !consumed) {
            m_player->ReceiveCommand(cmdX.press);
        } else {
            delete cmdX.press;
        }
    }
    if (cmdX.release) {
        if ((input->m_released & PlayerInput::BUTTON_ATTACK) != 0) {
            m_player->ReceiveCommand(cmdX.release);
        } else {
            delete cmdX.release;
        }
    }
    if (cmdY.press) {
        if ((input->m_pressed & PlayerInput::BUTTON_CHAOS_POWER) != 0 && !consumed) {
            m_player->ReceiveCommand(cmdY.press);
        } else {
            delete cmdY.press;
        }
    }
    if (cmdY.release) {
        if ((input->m_released & PlayerInput::BUTTON_CHAOS_POWER) != 0) {
            m_player->ReceiveCommand(cmdY.release);
        } else {
            delete cmdY.release;
        }
    }
}

bool UserInput::CheckIdleTime() {
    if (m_player->GetInput()->GetIdleTime() >= 10.0f) {
        m_player->m_controller->ChangeControl(InitializeArgs(Type::Npc));
        return false;
    }
    return true;
}

bool UserInput::IsParallelMovePressed(const PlayerInput *input) {
    if (m_player->GetCategory() == CharInfo::CATEGORY_NPC) {
        return false;
    }
    if (!m_player->m_status.Test(PlayerStatus::IgnoreAccel) &&
        (input->m_buttons & PlayerInput::BUTTON_PARALLEL_MOVE) != 0) {
        return true;
    }
    return false;
}

bool UserInput::IsPathClear(const boost::weak_ptr<Target> &weakTarget) {
    if (weakTarget.expired()) {
        return false;
    }
    boost::shared_ptr<Target> target = weakTarget.lock();
    Vector3 targetPos = target->GetClosestPoint(&m_player->m_position);
    float distSq = DistanceSquared(targetPos, m_player->m_position);
    Line seg(m_player->m_position, targetPos);
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo> hitColli;
    float hitDist =
        FindLineHit(m_player, 0, 0, &hitColli, 0, 0, seg, 0, 0x1A93, 0x40000, CULLING_GROUP_PLAYER);
    //! @bug The second test compares a distance with a squared distance. When the target is more
    //! than about 1.6 units away, it fails even for a hit at the target itself, and only the test
    //! of the owner below lets that one pass.
    if (hitDist <= 0.0f || hitDist >= distSq - 1.0f) {
        return true;
    }
    if (!hitColli.expired()) {
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo> colli =
            hitColli.lock();
        if (colli->GetOwner().lock() == target->GetInfo().lock()) {
            return true;
        }
    }
    return false;
}

bool UserInput::CanLightDash(const Vector3 &moveDir) {
    (void)moveDir;
    if (!m_player->m_abilities.Test(PlayerAbility::LightDash)) {
        return false;
    }
    boost::shared_ptr<Target> target = m_player->m_target->GetNearestTarget().lock();
    if (target && target->TestFlags(Target::Status::LightDash)) {
        Vector3 targetPos = target->GetClosestPoint(&m_player->m_position);
        float distSq = DistanceSquared(targetPos, m_player->m_position);
        if (distSq < s_lightDashDistance * s_lightDashDistance) {
            Line seg(m_player->m_position, targetPos);
            float hitDist = GetHitDistance(m_player, seg, 0, 0x1A93, 0x40000, CULLING_GROUP_PLAYER);
            //! @bug The second test compares a distance with a squared distance. When the target
            //! is more than about 1.6 units away, it fails even for a hit at the target itself.
            if (hitDist <= 0.0f || hitDist >= distSq - 1.0f) {
                return true;
            }
        }
    }
    return false;
}

Vector3 UserInput::GetMoveDirection(const PlayerInput *input) {
    Vector3 dir;
    dir.Clear();
    if (!IsNearZero(input->m_stick.x) || !IsNearZero(input->m_stick.y)) {
        dir.x = input->m_stick.x;
        dir.z = input->m_stick.y;
    }
    if (!m_player->m_status.Test(PlayerStatus::InputWithoutCamera)) {
        dir = RotateByCamera(m_player, dir);
    }
    if (dir.LengthSquared() > 1.0f) {
        dir.Normalize();
    }
    if (m_player->m_abilities.Test(PlayerAbility::StickToGround)) {
        dir = m_player->m_normalMatrix * dir;
    } else {
        dir = m_player->m_upMatrix * dir;
    }
    return dir;
}

void UserInput::SetupCommands(const PlayerInput *input, const Vector3 &moveDir,
                              boost::shared_ptr<CharInfo> &targetA,
                              boost::shared_ptr<CharInfo> &targetB, CommandPair *cmdX,
                              CommandPair *cmdA, CommandPair *cmdB, CommandPair *cmdY) {
    (void)input;

    if (m_player->m_status.Test(PlayerStatus::ChaosBlast) ||
        m_player->m_status.Test(PlayerStatus::ChaosControl)) {
        return;
    }

    if (m_player->m_status.Test(PlayerStatus::Drive)) {
        if (m_player->m_abilities.Test(PlayerAbility::UseVehicleWeapon)) {
            cmdX->press =
                new ControlVehicleCommand(ControlVehicleCommand::CONTROL_ATTACK_PRESSED, 2);
            cmdX->release =
                new ControlVehicleCommand(ControlVehicleCommand::CONTROL_ATTACK_RELEASED, 2);
        } else if (m_player->m_status.Test(PlayerStatus::HasWeapon) &&
                   m_player->m_controller->HasShootingWeapon()) {
            cmdX->press = new StartUseWeaponCommand(2);
            cmdX->release = new EndUseWeaponCommand(2);
        }
        cmdA->press = new ControlVehicleCommand(ControlVehicleCommand::CONTROL_JUMP_PRESSED, 2);
        cmdA->release = new ControlVehicleCommand(ControlVehicleCommand::CONTROL_JUMP_RELEASED, 2);
        cmdB->press = new ControlVehicleCommand(ControlVehicleCommand::CONTROL_ACTION_PRESSED, 2);
        cmdB->release =
            new ControlVehicleCommand(ControlVehicleCommand::CONTROL_ACTION_RELEASED, 2);
        return;
    }

    if (m_player->m_status.Test(PlayerStatus::DarkAwake)) {
        cmdY->press = new ChaosBlastCommand(2);
    } else if (m_player->m_status.Test(PlayerStatus::HeroAwake)) {
        cmdY->press = new ChaosControlCommand(2);
    } else if (!m_player->m_status.Test(PlayerStatus::WeaponLocked) &&
               m_player->m_status.Test(PlayerStatus::HasWeapon) &&
               !m_player->m_status.Test(PlayerStatus::Hang)) {
        cmdY->press = new CastWeaponCommand(2);
    }

    if (m_player->m_status.Test(PlayerStatus::HoldObject)) {
        cmdB->press = new ThrowCommand(boost::weak_ptr<PickupCharInfo>(), 2);
    } else if (m_player->m_controller->GetPath()->GetKind() == Path::KIND_DARK_SPIN) {
        cmdB->press = new DarkSpinCommand(*m_player->m_controller->GetPath(), 2);
    } else if (CanLightDash(moveDir)) {
        cmdB->press = new LightDashCommand(2);
    } else if (m_player->m_abilities.Test(PlayerAbility::Sliding) &&
               m_player->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        cmdB->press = new SlidingCommand(2);
    } else if (m_player->m_abilities.Test(PlayerAbility::SpinDash)) {
        cmdB->press = new SpinDashCommand(2);
    }

    if (m_player->m_status.Test(PlayerStatus::HasWeapon) &&
        m_player->m_abilities.Test(PlayerAbility::UseWeapon) &&
        m_player->m_controller->HasShootingWeapon()) {
        cmdX->press = new StartUseWeaponCommand(2);
        cmdX->release = new EndUseWeaponCommand(2);
    } else if (m_player->m_abilities.Test(PlayerAbility::Sliding) &&
               m_player->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        cmdX->press = new SlidingCommand(2);
    } else if (m_player->m_abilities.Test(PlayerAbility::Attack)) {
        cmdX->press = new StartAttackCommand(2);
    }

    if (m_player->m_abilities.Test(PlayerAbility::HomingAttack)) {
        boost::weak_ptr<Target> target;
        if (g_characterTable[m_player->GetCharacter()].hasHomingAttack) {
            target = m_player->m_target->FindHomingTarget(moveDir);
        }
        if (IsPathClear(target)) {
            cmdA->press = new HomingAttackCommand(target, 2);
        } else {
            cmdA->press = new JumpDashCommand(2);
        }
    } else if (m_player->m_abilities.Test(PlayerAbility::Jump)) {
        cmdA->press = new StartJumpCommand(2);
    }

    if (m_player->m_status.Test(PlayerStatus::Jump)) {
        cmdA->release = new EndJumpCommand(2);
    }

    if (m_player->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        boost::weak_ptr<Target> weakTarget = m_player->m_target->GetNearestTarget();
        boost::shared_ptr<Target> target = weakTarget.lock();
        if (!m_player->m_status.Test(PlayerStatus::HoldObject) && target) {
            float range = target->m_range;
            if (range < 0.0f ||
                range * range > DistanceSquared(target->GetClosestPoint(&m_player->m_position),
                                                m_player->m_position)) {
                Vector3 upScaled = m_player->GetUp() * m_player->GetRadius();
                Vector3 bottom = m_player->m_position - upScaled;
                Vector3 top = m_player->m_position + upScaled * 2.0f;
                Vector3 targetPos = target->GetClosestPoint(&m_player->m_position);
                if (Dot(targetPos - bottom, upScaled) >= 0.0f &&
                    Dot(top - targetPos, upScaled) >= 0.0f) {
                    if (target->TestFlags(Target::Status::PickUp)) {
                        if (cmdB->press) {
                            delete cmdB->press;
                        }
                        cmdB->press = new ApproachControlCommand(
                            ApproachControlCommand::ACTION_PICKUP_OBJECT, weakTarget, 2);
                    } else if (target->TestFlags(Target::Status::TurnOver)) {
                        if (cmdB->press) {
                            delete cmdB->press;
                        }
                        cmdB->press = new ApproachControlCommand(
                            ApproachControlCommand::ACTION_TURN_OVER, weakTarget, 2);
                    }
                }
            }
        }
    }

    if (m_player->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        CharInfo::Id touchedId = CharInfo::ID_NONE;
        boost::shared_ptr<CharInfo> nearChar = m_player->m_charaColli->GetTouchedCharInfo().lock();
        if (nearChar) {
            touchedId = nearChar->GetId();
        }
        switch (touchedId) {
        case CharInfo::ID_NONE:
            break;
        case CharInfo::ID_WARP_HOLE:
            nearChar->ReceiveCommand(new UseCommand(m_player->m_self));
            m_player->IgnoreInputForTime(0.25f);
            if (cmdX->press) {
                delete cmdX->press;
                cmdX->press = 0;
            }
            if (cmdX->release) {
                delete cmdX->release;
                cmdX->release = 0;
            }
            if (cmdA->press) {
                delete cmdA->press;
                cmdA->press = 0;
            }
            if (cmdA->release) {
                delete cmdA->release;
                cmdA->release = 0;
            }
            if (cmdB->press) {
                delete cmdB->press;
                cmdB->press = 0;
            }
            if (cmdB->release) {
                delete cmdB->release;
                cmdB->release = 0;
            }
            return;
        case CharInfo::ID_WEAPON:
            if (!m_player->m_status.Test(PlayerStatus::WeaponLocked) && m_player->m_weapon) {
                if (nearChar->m_weaponKind == m_player->m_weapon->GetKind() &&
                    m_player->m_weapon->CanAddAmmo()) {
                    nearChar->ReceiveCommand(new UseCommand(m_player->m_self));
                } else if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
                    if (!m_player->m_status.Test(PlayerStatus::HoldObject)) {
                        if (cmdB->press) {
                            delete cmdB->press;
                        }
                        cmdB->press = new PickupWeaponCommand(nearChar, 2);
                    }
                } else if (0.0f == m_player->m_pickupWaitTime) {
                    m_player->ReceiveCommand(new PickupWeaponCommand(nearChar, 2));
                    m_player->m_pickupWaitTime = 0.001f;
                    return;
                }
            }
            break;
        case CharInfo::ID_VEHICLE:
            if (!m_player->m_status.Test(PlayerStatus::Hang) &&
                !m_player->m_status.Test(PlayerStatus::HoldObject) &&
                !m_player->m_status.Test(PlayerStatus::Drive)) {
                boost::shared_ptr<Vehicle::TVehicleBase> vehicle =
                    boost::dynamic_pointer_cast<Vehicle::TVehicleBase>(nearChar);
                if (vehicle && vehicle->GetDriver().expired()) {
                    if (cmdB->press) {
                        delete cmdB->press;
                    }
                    cmdB->press = new GetOnVehicleCommand(vehicle, 2);
                    if (m_indicator) {
                        Vector3 pos;
                        Angle3 rot;
                        vehicle->GetSeatTransform(&pos, &rot);
                        m_indicator->SetVisible(true);
                        m_indicator->SetPosition(pos);
                    }
                }
            }
            break;
        case CharInfo::ID_DARK_SPIN_ENTRANCE:
            if (!m_player->m_status.Test(PlayerStatus::Hang) &&
                !m_player->m_status.Test(PlayerStatus::HoldObject)) {
                Vector3 worldDir = RotateVector(Vector3(0.0f, 0.0f, -1.0f), &nearChar->m_rotation,
                                                nearChar->m_rotateOrder);
                Path path;
                if (path.SearchAt(m_player, m_player->m_position, worldDir, 40.0f, true) ==
                    Path::KIND_DARK_SPIN) {
                    if (cmdB->press) {
                        delete cmdB->press;
                    }
                    cmdB->press = new DarkSpinCommand(path, 2);
                }
            }
            break;
        }
    }

    if (m_player->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        CharaColliMoveRecord *colliMove = m_player->GetMoveRecord();
        if (colliMove && colliMove->IsValid()) {
            boost::shared_ptr<CharInfo> rideChar = colliMove->m_charInfo.lock();
            switch (rideChar->GetId()) {
            case CharInfo::ID_SAVE_POINT:
                if (!m_player->m_status.Test(PlayerStatus::HoldObject) &&
                    m_player->m_velocity.LengthSquared() < 900.0f) {
                    if (cmdB->press) {
                        delete cmdB->press;
                    }
                    cmdB->press = new UseCommand(m_player->m_self);
                    targetB = rideChar;
                    m_indicator->SetVisible(true);
                    m_indicator->SetPosition(rideChar->m_position);
                }
                break;
            case CharInfo::ID_CATAPULT_RIDDEN:
                if (cmdA->press) {
                    delete cmdA->press;
                }
                cmdA->press = new UseCommand(m_player->m_self);
                targetA = rideChar;
                break;
            }
        }
    }

    if (m_player->m_status.Test(PlayerStatus::Slow)) {
        if (cmdB->press) {
            delete cmdB->press;
        }
        cmdB->press = 0;
    }
}

void UserInput::UpdateActionButtons(const CommandPair *cmdX, const CommandPair *cmdA,
                                    const CommandPair *cmdB, const CommandPair *cmdY) {
    (void)cmdA;
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->GetUserID());
    ActionButtons::CommandX commandX = ActionButtons::COMMAND_X_NONE;
    ActionButtons::CommandB commandB = ActionButtons::COMMAND_B_NONE;
    ActionButtons::CommandY commandY = ActionButtons::COMMAND_Y_NONE;

    if (cmdX->press) {
        switch (cmdX->press->m_type) {
        case CharCommand::TYPE_CONTROL_VEHICLE:
            break;
        case PlayerCommand::TYPE_GET_ON_VEHICLE:
            commandX = ActionButtons::COMMAND_X_VEHICLE;
            break;
        case PlayerCommand::TYPE_START_ATTACK:
            if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
                commandX = ActionButtons::COMMAND_X_WEAPON;
            }
            break;
        case PlayerCommand::TYPE_START_USE_WEAPON:
            commandX = ActionButtons::COMMAND_X_WEAPON;
            break;
        case PlayerCommand::TYPE_SLIDING:
            commandX = ActionButtons::COMMAND_X_SLIDING;
            break;
        }
    }

    if (cmdB->press) {
        switch (cmdB->press->m_type) {
        case PlayerCommand::TYPE_LIGHT_DASH:
            commandB = ActionButtons::COMMAND_B_LIGHT_DASH;
            break;
        case PlayerCommand::TYPE_CAST_WEAPON:
            commandB = ActionButtons::COMMAND_B_CAST;
            break;
        case PlayerCommand::TYPE_PICKUP_WEAPON:
            if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
                commandB = ActionButtons::COMMAND_B_WEAPON_CHANGE;
            } else {
                commandB = ActionButtons::COMMAND_B_PICKUP;
            }
            break;
        case PlayerCommand::TYPE_DARK_SPIN:
            commandB = ActionButtons::COMMAND_B_DARK_SPIN_DASH;
            break;
        case PlayerCommand::TYPE_THROW:
            commandB = ActionButtons::COMMAND_B_THROW;
            break;
        case PlayerCommand::TYPE_SLIDING:
            commandB = ActionButtons::COMMAND_B_SLIDING;
            break;
        case PlayerCommand::TYPE_SPIN_DASH:
            commandB = ActionButtons::COMMAND_B_SPIN_DASH;
            break;
        case PlayerCommand::TYPE_APPROACH_CONTROL:
            switch (static_cast<ApproachControlCommand *>(cmdB->press)->m_action) {
            case ApproachControlCommand::ACTION_PICKUP_OBJECT:
                commandB = ActionButtons::COMMAND_B_PICKUP;
                break;
            case ApproachControlCommand::ACTION_TURN_OVER:
                commandB = ActionButtons::COMMAND_B_TURN_OVER;
                break;
            }
            break;
        case PlayerCommand::TYPE_GET_ON_VEHICLE: {
            boost::shared_ptr<Vehicle::TVehicleBase> vehicle =
                static_cast<GetOnVehicleCommand *>(cmdB->press)->m_vehicle.lock();
            if (vehicle) {
                commandB = ActionButtons::COMMAND_B_GET_ON_VEHICLE;
                if (playerStatus) {
                    playerStatus->m_buttons.SetVehicleKind(vehicle->GetKind());
                }
            }
            break;
        }
        case CharCommand::TYPE_CONTROL_VEHICLE:
            commandB = ActionButtons::COMMAND_B_CONTROL_VEHICLE;
            break;
        case CharCommand::TYPE_CANCEL:
            commandB = ActionButtons::COMMAND_B_CANCEL;
            break;
        }
    }

    if (cmdY->press) {
        switch (cmdY->press->m_type) {
        case PlayerCommand::TYPE_CAST_WEAPON:
            commandY = ActionButtons::COMMAND_Y_CAST;
            break;
        case PlayerCommand::TYPE_CHAOS_BLAST:
            commandY = ActionButtons::COMMAND_Y_CHAOS_BLAST;
            break;
        case PlayerCommand::TYPE_CHAOS_CONTROL:
            commandY = ActionButtons::COMMAND_Y_CHAOS_CONTROL;
            break;
        }
    }

    if (playerStatus) {
        playerStatus->m_buttons.SetCommandX(commandX);
        playerStatus->m_buttons.SetCommandA(ActionButtons::COMMAND_A_NONE);
        playerStatus->m_buttons.SetCommandB(commandB);
        playerStatus->m_buttons.SetCommandY(commandY);
    }
}

void UserInput::ClearCommandY() {
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(m_player->GetUserID());
    if (playerStatus) {
        playerStatus->m_buttons.SetCommandY(ActionButtons::COMMAND_Y_NONE);
    }
}

ControlBase *UserInput::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new UserInput(player);
}

} // namespace Control
} // namespace Player
