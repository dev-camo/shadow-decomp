/* Player::PlayerCommand and its 45 derived Player::*Command subclasses
 * (USA (GUPE8P) 0x80099658..0x8009DCC0, Japan (GUPJ8P) 0x800999E8..0x8009E050,
 * PAL (GUPP8P) 0x80099A24..0x8009E08C).
 * Definitions are ordered in reverse address order for MWCC -inline deferred. */
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/PickupCharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerActingInput.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerBehaviorDarkSpin.h"
#include "Game/PlayerBehaviorDriveVehicle.h"
#include "Game/PlayerBehaviorElectricCircuit.h"
#include "Game/PlayerBehaviorExternalControl.h"
#include "Game/PlayerBehaviorGrind.h"
#include "Game/PlayerBehaviorHomingAttack.h"
#include "Game/PlayerBehaviorHomingJump.h"
#include "Game/PlayerBehaviorLaunch.h"
#include "Game/PlayerBehaviorLineHang.h"
#include "Game/PlayerBehaviorPickupObject.h"
#include "Game/PlayerBehaviorPickupWeapon.h"
#include "Game/PlayerBehaviorSomethingHang.h"
#include "Game/PlayerBehaviorThrow.h"
#include "Game/PlayerBehaviorTurnOver.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerControlApproach.h"
#include "Game/PlayerControlCommands.h"
#include "Game/PlayerController.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerTargetBase.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/Singleton.h"
#include "Game/SoundBase.h"
#include "Game/TVehicleBase.h"
#include "Game/Target.h"
#include "Game/UnkCharCommandManager_8009978C.h"
#include "Game/UnkFollowerManager_80099954.h"
#include "Game/UnkItemDisplay_8009B6A0.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkObject_80169BB0.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkString_8004F888.h"
#include "layout_check.h"
#include <cstdio>

namespace {

struct UnkCommandNameEntry_804B18DC {
    int id;
    const char *name;
};

/* Name table read by PlayerCommand::fn_801D9CA8 (USA (GUPE8P) 0x804B18DC; name inferred). */
const UnkCommandNameEntry_804B18DC s_commandNames[0x38] = {
    {0x100, "Dummy"},
    {0x101, "CancelBehavior"},
    {0x102, "StartAttack"},
    {0x103, "EndAttack"},
    {0x104, "StartJump"},
    {0x105, "EndJump"},
    {0x106, "StartAction"},
    {0x107, "EndAction"},
    {0x108, "JumpDash"},
    {0x109, "Sliding"},
    {0x10A, "HomingAttack"},
    {0x10B, "HomingJump"},
    {0x10C, "SetLoopPath"},
    {0x10D, "Grind"},
    {0x10E, "SpinDash"},
    {0x10F, "DarkSpin"},
    {0x110, "LightDash"},
    {0x111, "TouchLine"},
    {0x112, "TouchHang"},
    {0x114, "ChaosControl"},
    {0x113, "ChaosBlast"},
    {0x115, "StartUseWeapon"},
    {0x116, "CancelUseWeapon"},
    {0x117, "EndUseWeapon"},
    {0x118, "PickupWeapon"},
    {0x119, "CastWeapon"},
    {0x11A, "AddWeapon"},
    {0x11B, "GetItem"},
    {0x11C, "ApproachControl"},
    {0x11D, "PickupObject"},
    {0x11E, "Throw"},
    {0x11F, "TurnOver"},
    {0x120, "Dash"},
    {0x121, "Launch"},
    {0x122, "Stream"},
    {0x123, "GetOnVehicle"},
    {0x124, "StartParallelMove"},
    {0x125, "EndParallelMove"},
    {0x126, "Invincible"},
    {0x127, "IgnoreInput"},
    {0x128, "IgnoreSearchPath"},
    {0x129, "SetMotion"},
    {0x12A, "SetExternalMotion"},
    {0x12B, "StartExternalControl"},
    {0x12C, "EndExternalControl"},
    {0x12D, "SetGravity"},
    {0x12E, "PressGround"},
    {0x12F, "ToSuper"},
    {0x130, "ToElectric"},
    {0x131, "ElectricCircuit"},
    {0x132, "WaitTalking"},
    {0x133, "SetLookAtPosition"},
    {0x134, "ActingAccelerate"},
    {0x135, "CancelActing"},
    {0x136, "ResetCamera"},
    {0x137, "Reset"},
};

} // namespace

namespace Player {

const char *PlayerCommand::fn_801D9CA8() const {
    for (int i = 0; i < 0x38; i++) {
        if (m_type == s_commandNames[i].id) {
            return s_commandNames[i].name;
        }
    }
    return "Unknown PlayerCommand ?";
}

/* Locks receiver and dynamic-casts it to Player::PlayerBase (USA (GUPE8P) 0x8009CC30).
 * Unchecked receiver contracts across this file: most command handlers assume a live PlayerBase
 * has non-null component pointers (Controller *field_0x224, Executer *field_0x22C,
 * PlayerMotion *field_0x230, WeaponBase *field_0x238, Effect *field_0x23C,
 * SoundBase *field_0x240, and PlayerTargetBase *field_0x24C). Only ResetCommand checks
 * field_0x238 and field_0x23C for null, and only CancelActingCommand checks field_0x224 for
 * null. */
boost::shared_ptr<PlayerBase>
PlayerCommand::fn_8009CC30(const boost::weak_ptr<CharInfo> &receiver) {
    if (!receiver.expired()) {
        boost::shared_ptr<PlayerBase> player =
            boost::dynamic_pointer_cast<PlayerBase>(receiver.lock());
        if (player) {
            return player;
        }
    }
    return boost::shared_ptr<PlayerBase>();
}

void CancelBehaviorCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0));
    }
    m_flags |= 2;
}

void StartAttackCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        if (fn_8006CD78(player->field_0xA8.field_0x0, 2)) {
            if (fn_8006CD78(player->field_0xA8.field_0x0, 0x1F)) {
                switch (player->field_0x238->UnkSlot6()) {
                case 1:
                case 3:
                case 6:
                    player->field_0x238->UnkSlot8();
                    break;
                case 5:
                    player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0x19));
                    break;
                }
            } else {
                player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0x19));
            }
        } else {
            player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0x1A));
        }
        m_flags |= 2;
    }
}

void EndAttackCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    m_flags |= 2;
}

StartJumpCommand::StartJumpCommand(int arg1) : PlayerCommand(0x104, arg1) {
    fn_8040CE60(&field_0x14);
}

StartJumpCommand::StartJumpCommand(const Fn8040Vector3 &direction, int arg1)
    : PlayerCommand(0x104, arg1) {
    if (!(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z <
          0.0001f)) {
        field_0x14 = fn_8040CEE8(direction);
    } else {
        fn_8040CE60(&field_0x14);
    }
}

void StartJumpCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player && player->field_0xA0.Test(1)) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsJump(field_0x14));
        m_flags |= 2;
    }
}

std::string StartJumpCommand::fn_801D9CB0() const {
    char buf[0x40];
    sprintf(buf, " Dir%6.3f % 6.3f % 6.3f", field_0x14.x, field_0x14.y, field_0x14.z);
    return fn_8004F5DC(CharCommand::fn_801D9CB0(), buf);
}

void StartActionCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    m_flags |= 2;
}

void EndActionCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    m_flags |= 2;
}

void SlidingCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(7));
        m_flags |= 2;
    }
}

void HomingAttackCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsHomingAttack(m_target));
        m_flags |= 2;
    }
}

void HomingJumpCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsHomingJump(m_vector, false));
        m_flags |= 2;
    }
}

void SetLoopPathCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    m_flags |= 2;
}

void GrindCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsGrind(m_handle));
        m_flags |= 2;
    }
}

void SpinDashCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0x12));
        m_flags |= 2;
    }
}

void DarkSpinCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsDarkSpin(m_handle));
        m_flags |= 2;
    }
}

void LightDashCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0x14));
        m_flags |= 2;
    }
}

void TouchLineCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsLineHang(m_charInfo, m_line));
        m_flags |= 2;
    }
}

void TouchHangCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(
            Behavior::InitializeArgsSomethingHang(m_target, field_0x1C, field_0x20, field_0x24));
        m_flags |= 2;
    }
}

void ChaosBlastCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0x1C));
        m_flags |= 2;
    }
}

void ChaosControlCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0x1D));
        m_flags |= 2;
    }
}

void PickupWeaponCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        if (fn_8006CD78(player->field_0xA8.field_0x0, 2) &&
            !fn_8006CD78(player->field_0xA8.field_0x0, 3)) {
            player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsPickupWeapon(m_weapon));
        } else {
            if (fn_8006CD78(player->field_0xA8.field_0x0, 0x1F)) {
                player->field_0x238->UnkSlot11();
            }
            boost::shared_ptr<CharInfo> target = m_weapon.lock();
            if (target) {
                target->fn_801DC980(new UseCommand(player->field_0x260));
            }
        }
        m_flags |= 2;
    }
}

void CastWeaponCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        if (fn_8006CD78(player->field_0xA8.field_0x0, 0x1F)) {
            if (fn_8006CD78(player->field_0xA8.field_0x0, 2) &&
                !fn_8006CD78(player->field_0xA8.field_0x0, 3)) {
                player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsPickupWeapon());
            } else {
                player->field_0x238->UnkSlot11();
            }
        }
        m_flags |= 2;
    }
}

void AddWeaponCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        if (fn_8006CD78(player->field_0xA8.field_0x0, 0x1F)) {
            if (m_weaponType != player->field_0x238->UnkSlot5()) {
                player->field_0x238->UnkSlot11();
            }
        }
        player->field_0x238->UnkSlot2(m_weaponType, field_0x18);
        fn_8034DF48(6, player->field_0x54);
        m_flags |= 2;
    }
}

void GetItemCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        /* A negative player index maps to manager entry 0 and suppresses the pickup sound. */
        int playerIdx = player->field_0x54;
        bool playSound = true;
        if (playerIdx < 0) {
            playerIdx = 0;
            playSound = false;
        }
        UnkManager_80079808 *mgr = fn_80079808();
        UnkEntry_80178B5C *entry = fn_80178B5C(fn_80079808(), playerIdx);
        if (entry != NULL) {
            switch (m_item) {
            case 7:
                fn_8016F0CC(&mgr->field_0x70C, 0, m_count);
                break;
            case 8:
                fn_8016F0CC(&mgr->field_0x70C, 1, m_count);
                break;
            case 0:
                fn_80178B20(entry, m_count);
                playSound = false;
                break;
            case 5:
                if (!player->field_0x258.expired()) {
                    player->field_0x258.lock()->fn_801B64E8();
                    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE020, 0, 0);
                }
                break;
            case 6:
                fn_8016EF8C(&entry->field_0x20, 1);
                break;
            case 9:
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE01F, 0, 0);
                break;
            }
            if (field_0x1C != 0) {
                UnkItemDisplaySingleton_8009B6A0::Instance()->fn_80344E78(playerIdx, m_item,
                                                                          m_count);
            }
            fn_800A2920(player->field_0x23C, m_item);
        }
        if (playSound) {
            player->field_0x240->fn_80305CA8(0x18);
        }
        m_flags |= 2;
    }
}

void ApproachControlCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x224->fn_8009EBA4(Control::InitializeArgsApproach(m_mode, m_target));
        m_flags |= 2;
    }
}

void PickupObjectCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsPickupObject(m_target));
        m_flags |= 2;
    }
}

void ThrowCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsThrow(m_pickup));
        m_flags |= 2;
    }
}

void TurnOverCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsTurnOver(m_target));
        m_flags |= 2;
    }
}

LaunchCommand::LaunchCommand(int arg0, int arg1) : PlayerCommand(0x121, arg1), m_arg0(arg0) {}

void LaunchCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsLaunch(m_arg0));
        m_flags |= 2;
    }
}

StreamCommand::StreamCommand(bool arg0, int arg1) : PlayerCommand(0x122, arg1), m_arg0(arg0) {}

void StreamCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player && m_arg0 != 0) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0x18));
        m_flags |= 2;
    }
}

GetOnVehicleCommand::GetOnVehicleCommand(const boost::weak_ptr<Vehicle::TVehicleBase> &vehicle,
                                         int arg1)
    : PlayerCommand(0x123, arg1) {
    m_vehicle = vehicle;
}

GetOnVehicleCommand::~GetOnVehicleCommand() {}

void GetOnVehicleCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsDriveVehicle(m_vehicle));
        m_flags |= 2;
    }
}

void StartParallelMoveCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0xA8.Set(0x3C);
        m_flags |= 2;
    }
}

void EndParallelMoveCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0xA8.Reset(0x3C);
        m_flags |= 2;
    }
}

void InvincibleCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        fn_8007939C(player.get(), m_enable);
        m_flags |= 2;
    }
}

void IgnoreInputCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        bool cleared = false;
        switch (m_arg0) {
        case 0:
            switch (field_0x18) {
            case 0:
                fn_800792D4(player.get(), m_seconds);
                cleared = true;
                break;
            case 1:
                fn_80079284(player.get());
                cleared = true;
                break;
            case 2:
                fn_8007922C(player.get());
                cleared = true;
                break;
            case 3:
                fn_800791BC(player.get());
                break;
            }
            if (cleared) {
                UnkCharCommandManagerSingleton::Instance()->fn_801D9F00(1);
                UnkCharCommandManagerSingleton::Instance()->fn_801D9F00(2);
            }
            break;
        case 1:
            switch (field_0x18) {
            case 0:
                fn_8007914C(player.get(), m_seconds);
                cleared = true;
                break;
            case 1:
                fn_800790EC(player.get());
                cleared = true;
                break;
            case 2:
                fn_800790B4(player.get());
                cleared = true;
                break;
            case 3:
                fn_80079074(player.get());
                break;
            }
            if (cleared) {
                UnkCharCommandManagerSingleton::Instance()->fn_801D9F00(1);
            }
            break;
        }
        m_flags |= 2;
    }
}

void SetMotionCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x230->fn_8006CB7C(field_0x14, field_0x18);
        m_flags |= 2;
    }
}

void SetExternalMotionCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x230->fn_8006C094(field_0x14, field_0x20);
        m_flags |= 2;
    }
}

std::string SetExternalMotionCommand::fn_801D9CB0() const {
    char buf[0x40];
    sprintf(buf, " %4d %4d %4d T%6.3f", field_0x14.field_0x0, field_0x14.field_0x4,
            field_0x14.field_0x8, field_0x20);
    return fn_8004F5DC(CharCommand::fn_801D9CB0(), buf);
}

void StartExternalControlCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        if (!m_target.expired()) {
            field_0x24 |= 2;
        }
        if (m_position != NULL) {
            field_0x24 |= 4;
        }
        if (m_angles != NULL) {
            field_0x24 |= 8;
        }
        player->field_0x22C->fn_800A7F14(
            Behavior::InitializeArgsExternalControl(m_target, m_position, m_angles, field_0x24));
        m_flags |= 2;
    }
}

SetGravityCommand::SetGravityCommand(const Fn8040Vector3 *direction, int arg1)
    : PlayerCommand(0x12D, arg1) {
    if (!(direction->x * direction->x + direction->y * direction->y + direction->z * direction->z <
          0.0001f)) {
        m_direction = fn_8040CEE8(*direction);
    } else {
        m_direction = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    }
}

SetGravityCommand::~SetGravityCommand() {}

void SetGravityCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        /* Original leaves m_flags bit 1 unmarked here (same in PressGroundCommand). */
        player->field_0xE8 = m_direction;
    }
}

std::string SetGravityCommand::fn_801D9CB0() const {
    char buf[0x40];
    /* Original bug (USA (GUPE8P) 0x8009A234..0x8009A254): passes three float arguments to "%4d"
     * integer format specifiers (undefined behaviour, reproduced verbatim for byte matching). */
    sprintf(buf, " %4d %4d %4d", m_direction.x, m_direction.y, m_direction.z);
    return fn_8004F5DC(CharCommand::fn_801D9CB0(), buf);
}

PressGroundCommand::PressGroundCommand(int arg1) : PlayerCommand(0x12E, arg1) {}

PressGroundCommand::~PressGroundCommand() {}

void PressGroundCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        /* Original leaves m_flags bit 1 unmarked here (same in SetGravityCommand). */
        player->field_0xA8.Set(2);
    }
}

ToSuperCommand::ToSuperCommand(bool enable) : PlayerCommand(0x12F, 4), m_enable(enable) {}

ToSuperCommand::~ToSuperCommand() {}

void ToSuperCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        if (m_enable != 0) {
            if (!fn_8006CD78(player->field_0xA8.field_0x0, 0x24)) {
                fn_800A2B78(player->field_0x23C);
            }
            if (!player->field_0x22C->fn_800A7EEC(0x22)) {
                player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0));
            }
        } else {
            if (fn_8006CD78(player->field_0xA8.field_0x0, 0x24)) {
                fn_800A2B44(player->field_0x23C);
            }
            if (player->field_0x22C->fn_800A7EEC(0x22)) {
                player->field_0x22C->fn_800A7F14(Behavior::InitializeArgs(2));
            }
        }
        m_flags |= 2;
    }
}

void ElectricCircuitCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x22C->fn_800A7F14(Behavior::InitializeArgsElectricCircuit(m_handle, m_flag));
        m_flags |= 2;
    }
}

SetLookAtPositionCommand::SetLookAtPositionCommand(const Fn8040Vector3 &position, float arg1)
    : PlayerCommand(0x133, 4), m_position(position), field_0x20(arg1) {}

SetLookAtPositionCommand::~SetLookAtPositionCommand() {}

void SetLookAtPositionCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        player->field_0x24C->UnkSlot4(m_position, field_0x20);
        m_flags |= 2;
    }
}

ActingAccelerateCommand::ActingAccelerateCommand(const Fn8040Vector3 *vector, float seconds)
    : PlayerCommand(0x134, 4), m_seconds(seconds), m_vector(*vector) {}

void ActingAccelerateCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        fn_800773A4(player->field_0x224, player, m_vector, m_seconds);
        m_flags |= 2;
    }
}

CancelActingCommand::CancelActingCommand(int arg1) : PlayerCommand(0x135, arg1) {}

void CancelActingCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        if (player->field_0x224 != NULL) {
            player->field_0x224->fn_8009EBEC();
        }
        m_flags |= 2;
    }
}

void ResetCameraCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        boost::shared_ptr<Player> player = boost::dynamic_pointer_cast<Player>(info);
        if (player) {
            UnkFollowerManagerSingleton_80099954::Instance()->fn_801CF04C(player->field_0x54);
        }
        m_flags |= 2;
    }
}

ResetCommand::ResetCommand() : PlayerCommand(0x137, 0) {}

ResetCommand::~ResetCommand() {}

void ResetCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    boost::shared_ptr<PlayerBase> player = fn_8009CC30(receiver);
    if (player) {
        if (player->field_0x238 != NULL && !fn_8006CD78(player->field_0xA8.field_0x0, 0x33)) {
            player->field_0x238->UnkSlot12();
        }
        player->fn_80073600();
        if (player->field_0x23C != NULL) {
            fn_800A28B0(player->field_0x23C);
        }
        player->field_0xA8.Reset(0x3C);
        fn_80078FEC(player.get());
        m_flags |= 2;
    }
    /* Clears command manager slots 1..6 even when receiver is not a PlayerBase. */
    UnkCharCommandManagerSingleton::Instance()->fn_801D9F00(1);
    UnkCharCommandManagerSingleton::Instance()->fn_801D9F00(2);
    UnkCharCommandManagerSingleton::Instance()->fn_801D9F00(3);
    UnkCharCommandManagerSingleton::Instance()->fn_801D9F00(4);
    UnkCharCommandManagerSingleton::Instance()->fn_801D9F00(5);
    UnkCharCommandManagerSingleton::Instance()->fn_801D9F00(6);
}

} // namespace Player
