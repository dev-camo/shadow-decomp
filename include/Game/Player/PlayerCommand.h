#ifndef GAME_PLAYER_PLAYERCOMMAND_H
#define GAME_PLAYER_PLAYERCOMMAND_H

#include "Game/Common/CharCommand.h"
#include "Game/Player/ExternalMotion.h"
#include "Game/Common/ItemKind.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerPath.h"
#include "Game/Weapon/WeaponKind.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class PickupCharInfo;
class Target;
namespace Vehicle {
class TVehicleBase;
}

/* The commands for players and NPCs (class names from RTTI, with Player::PlayerCommand as their
 * base), in the order of their numbers. About half of them come from the control of the player or
 * NPC (Player::Control), the others from gadgets, vehicles, the player's controller
 * (Player::Controller) and functions such as WarpCharacter (PlayerUtility.h).
 * WaitTalkingCommand is in PlayerExecuter.cpp, the only file that uses it.
 *
 * The executer of the player or NPC (Player::Executer) gives a command to the current behaviour
 * (Player::Behavior) first, apart from a few that it handles before. Then it handles the command
 * itself, and calls Execute last. A step that marks the command as received ends this. Most of the
 * Execute functions start the behaviour that has the command's name.
 *
 * Each class declares the overrides of CharCommand's virtual functions that its original vtable
 * holds. The overrides, the vtables and the constructors are in PlayerCommand.cpp, except the
 * constructors that are defined in their classes here. The original has one copy of each of those,
 * after the first function in the link that constructs the command, where an inline function's
 * out-of-line copy goes. None is expanded at its uses, because each calls the inline constructor of
 * the base class. A class without an override has its vtable and the copy of its implicit
 * destructor in the first file of the link that constructs the command. The comment at a function
 * gives its address in USA (GUPE8P), for a constructor that is defined here the address of the
 * copy.
 *
 * The names of the parameters, the members and the enumerations are inferred from what the senders
 * pass and what Execute and the behaviours do with it. That objects are taken as const references
 * is inferred too, as in CharCommonCommand.h.
 *
 * The player's own controls and its controller give the priority 1 or 2
 * (CharCommandManager::Priority), most other senders 4. The constructors without that parameter
 * give 4 as well, except IgnoreInputCommand's and ResetCommand's, which give 0. */
namespace Player {

class PlayerBase;

/* Player::PlayerCommand (class name from RTTI), the base of the commands for players and NPCs. The
 * constructor and the destructor are defined in the class, as CharCommand's are: the original's
 * only copies (0x8006EE30 and 0x8006EDD4, the destructor's first) follow StartAttackCommand's
 * constructor at 0x8006ED90, the first function in the link that calls this one. */
class PlayerCommand : public CharCommand {
  public:
    /* The types of these commands, with the names of the table that GetName searches. There is no
     * class for TYPE_DUMMY, TYPE_DASH, TYPE_IGNORE_SEARCH_PATH and TYPE_TO_ELECTRIC. An enumeration
     * in the original too: the number in a row of that table is a word in the GameCube releases
     * (0x8009CCFC) and a half-word in the PS2 release (SLUS-21261, 0x3A2F18), as the enumerations
     * of the two compilers are, and the constructor narrows its argument for CharCommand's
     * (0x8006EE38). */
    enum Type {
        TYPE_DUMMY = 0x100,
        TYPE_CANCEL_BEHAVIOR,
        TYPE_START_ATTACK,
        TYPE_END_ATTACK,
        TYPE_START_JUMP,
        TYPE_END_JUMP,
        TYPE_START_ACTION,
        TYPE_END_ACTION,
        TYPE_JUMP_DASH,
        TYPE_SLIDING,
        TYPE_HOMING_ATTACK,
        TYPE_HOMING_JUMP,
        TYPE_SET_LOOP_PATH,
        TYPE_GRIND,
        TYPE_SPIN_DASH,
        TYPE_DARK_SPIN,
        TYPE_LIGHT_DASH,
        TYPE_TOUCH_LINE,
        TYPE_TOUCH_HANG,
        TYPE_CHAOS_BLAST,
        TYPE_CHAOS_CONTROL,
        TYPE_START_USE_WEAPON,
        TYPE_CANCEL_USE_WEAPON,
        TYPE_END_USE_WEAPON,
        TYPE_PICKUP_WEAPON,
        TYPE_CAST_WEAPON,
        TYPE_ADD_WEAPON,
        TYPE_GET_ITEM,
        TYPE_APPROACH_CONTROL,
        TYPE_PICKUP_OBJECT,
        TYPE_THROW,
        TYPE_TURN_OVER,
        TYPE_DASH,
        TYPE_LAUNCH,
        TYPE_STREAM,
        TYPE_GET_ON_VEHICLE,
        TYPE_START_PARALLEL_MOVE,
        TYPE_END_PARALLEL_MOVE,
        TYPE_INVINCIBLE,
        TYPE_IGNORE_INPUT,
        TYPE_IGNORE_SEARCH_PATH,
        TYPE_SET_MOTION,
        TYPE_SET_EXTERNAL_MOTION,
        TYPE_START_EXTERNAL_CONTROL,
        TYPE_END_EXTERNAL_CONTROL,
        TYPE_SET_GRAVITY,
        TYPE_PRESS_GROUND,
        TYPE_TO_SUPER,
        TYPE_TO_ELECTRIC,
        TYPE_ELECTRIC_CIRCUIT,
        TYPE_WAIT_TALKING,
        TYPE_SET_LOOK_AT_POSITION,
        TYPE_ACTING_ACCELERATE,
        TYPE_CANCEL_ACTING,
        TYPE_RESET_CAMERA,
        TYPE_RESET
    };

    PlayerCommand(Type type, int priority) : CharCommand(type, priority) {}
    virtual ~PlayerCommand() {}
    virtual const char *GetName() const; /* 0x8009CCE4 */

  protected:
    /* Returns receiver as a player or NPC, or an empty pointer when it is gone or is neither
     * (0x8009CC30, name inferred). */
    boost::shared_ptr<PlayerBase> GetPlayer(const boost::weak_ptr<CharInfo> &receiver);
};
CHECK_SIZEOF(PlayerCommand, 0x14);

/* Ends what a player does: starts Behavior::Idle. The executers of the NPCs and of Boss Sonic
 * ignore it. DashPanel and Spring send it before they launch a character, a Parachute when it lets
 * its rider go. */
class CancelBehaviorCommand : public PlayerCommand {
  public:
    CancelBehaviorCommand(int priority)
        : PlayerCommand(TYPE_CANCEL_BEHAVIOR, priority) {}           /* 0x80100030 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009CB90 */
};
CHECK_SIZEOF(CancelBehaviorCommand, 0x14);

/* The player attacks. In the air this starts Behavior::AirAttack. On the ground a gun, a lock-on
 * weapon or a laser is used (WeaponBase::StartUse); with a stick or without a weapon
 * Behavior::GroundAttack starts; with a cannon or a vacuum weapon nothing happens. */
class StartAttackCommand : public PlayerCommand {
  public:
    StartAttackCommand(int priority)
        : PlayerCommand(TYPE_START_ATTACK, priority) {}              /* 0x8006ED90 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009C9F0 */
};
CHECK_SIZEOF(StartAttackCommand, 0x14);

/* The attack button has gone up. This has no effect: Behavior::AirAttack only marks the command as
 * received, and Behavior::GroundAttack resets a flag with it that nothing sets. */
class EndAttackCommand : public PlayerCommand {
  public:
    EndAttackCommand(int priority) : PlayerCommand(TYPE_END_ATTACK, priority) {} /* 0x800A21A4 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);             /* 0x8009C9E0 */
};
CHECK_SIZEOF(EndAttackCommand, 0x14);

/* The player jumps (Behavior::Jump), when it has the ability Jump. The direction is stored with the
 * length 1. Without one, or with a direction that is close to zero, the player jumps up. The
 * controls send it, and a vehicle that the driver leaves. */
class StartJumpCommand : public PlayerCommand {
  public:
    StartJumpCommand(const Vector3 &direction, int priority);        /* 0x8009C900 */
    StartJumpCommand(int priority);                                  /* 0x8009C994 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009C850 */
    virtual std::string GetDescription() const;                      /* 0x8009C7DC */

    /* 0x14 */ Vector3 m_direction;
};
CHECK_SIZEOF_GC(StartJumpCommand, 0x20);
CHECK_SIZEOF_PS2(StartJumpCommand, 0x30);

/* The jump button has gone up, so it does not make the jump higher any more (Behavior::Jump). The
 * control of the NPCs like Sonic (NpcSonicType) sends it too. */
class EndJumpCommand : public PlayerCommand {
  public:
    EndJumpCommand(int priority) : PlayerCommand(TYPE_END_JUMP, priority) {} /* 0x8006FED8 */
};
CHECK_SIZEOF(EndJumpCommand, 0x14);

/* The action button has gone down. The behaviours use it:
 * - EdgeHang, LineHang, SomethingHang and WallHang let the player go, but on a vertical line it
 *   slides down.
 * - Grind changes the rail or turns the player around.
 * - TurnOver turns the object over.
 * - ChaosControl ends. ShadowExecuter ends the slow motion.
 *
 * A bar of ElecBar also sends it to its rider when it hides, and PlayerBase::StopChaosControl to
 * the player. */
class StartActionCommand : public PlayerCommand {
  public:
    StartActionCommand(int priority)
        : PlayerCommand(TYPE_START_ACTION, priority) {}              /* 0x80079484 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009C7CC */
};
CHECK_SIZEOF(StartActionCommand, 0x14);

/* The action button has gone up: a player that charges its spin dash dashes off
 * (Behavior::SpinDash), one that slides down a line stops (Behavior::LineHang). */
class EndActionCommand : public PlayerCommand {
  public:
    EndActionCommand(int priority) : PlayerCommand(TYPE_END_ACTION, priority) {} /* 0x800A2160 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);             /* 0x8009C7BC */
};
CHECK_SIZEOF(EndActionCommand, 0x14);

/* The player dashes forward in the air (Behavior::JumpDash), because it has no target for a homing
 * attack. ShadowExecuter, SonicTypeExecuter and BossSonicExecuter start the behaviour. */
class JumpDashCommand : public PlayerCommand {
  public:
    JumpDashCommand(int priority) : PlayerCommand(TYPE_JUMP_DASH, priority) {} /* 0x800A10C0 */
};
CHECK_SIZEOF(JumpDashCommand, 0x14);

/* The player slides along the ground (Behavior::Sliding). */
class SlidingCommand : public PlayerCommand {
  public:
    SlidingCommand(int priority) : PlayerCommand(TYPE_SLIDING, priority) {} /* 0x800A1148 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);        /* 0x8009C714 */
};
CHECK_SIZEOF(SlidingCommand, 0x14);

/* The player flies to target and hits it (Behavior::HomingAttack). */
class HomingAttackCommand : public PlayerCommand {
  public:
    HomingAttackCommand(const boost::weak_ptr<Target> &target, int priority)
        : PlayerCommand(TYPE_HOMING_ATTACK, priority), m_target(target) {} /* 0x8006FE88 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);       /* 0x8009C59C */

    /* 0x14 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(HomingAttackCommand, 0x1C);

/* Throws the player into the air, as the rebound after a homing attack does
 * (Behavior::HomingJump). The length of direction scales the speed; a direction that is close to
 * zero stands for PlayerBase::m_worldUp. An ItemBox sends it with zero to a player that takes its
 * item in the air, ElecSearchLight with (0, 1.5, 0) to the character that it lets go. */
class HomingJumpCommand : public PlayerCommand {
  public:
    HomingJumpCommand(const Vector3 &direction, int priority)
        : PlayerCommand(TYPE_HOMING_JUMP, priority), m_direction(direction) {} /* 0x8010DFD0 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);           /* 0x8009C4FC */

    /* 0x14 */ Vector3 m_direction;
};
CHECK_SIZEOF_GC(HomingJumpCommand, 0x20);
CHECK_SIZEOF_PS2(HomingJumpCommand, 0x30);

/* The player touches a loop, whose path is given (Path::KIND_LOOP). Behavior::Ground follows it; no
 * other behaviour uses the command. The controller sends it. */
class SetLoopPathCommand : public PlayerCommand {
  public:
    SetLoopPathCommand(const Path &path, int priority)
        : PlayerCommand(TYPE_SET_LOOP_PATH, priority), m_path(path) {} /* 0x8009F834 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);   /* 0x8009C4EC */

    /* 0x14 */ Path m_path;
};
CHECK_SIZEOF(SetLoopPathCommand, 0x1C);

/* The player grinds on a rail (Behavior::Grind). The controller sends it when the player touches
 * the path of one (Path::KIND_GRIND or KIND_GRIND_DAMAGE). */
class GrindCommand : public PlayerCommand {
  public:
    GrindCommand(const Path &path, int priority)
        : PlayerCommand(TYPE_GRIND, priority), m_path(path) {}       /* 0x8009F7E4 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009C38C */

    /* 0x14 */ Path m_path;
};
CHECK_SIZEOF(GrindCommand, 0x1C);

/* The player rolls up and charges its spin dash (Behavior::SpinDash). */
class SpinDashCommand : public PlayerCommand {
  public:
    SpinDashCommand(int priority) : PlayerCommand(TYPE_SPIN_DASH, priority) {} /* 0x800A1104 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);           /* 0x8009C2E4 */
};
CHECK_SIZEOF(SpinDashCommand, 0x14);

/* The player spins along a path (Behavior::DarkSpin; Path::KIND_DARK_SPIN). */
class DarkSpinCommand : public PlayerCommand {
  public:
    DarkSpinCommand(const Path &path, int priority)
        : PlayerCommand(TYPE_DARK_SPIN, priority), m_path(path) {}   /* 0x800A11D0 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009C184 */

    /* 0x14 */ Path m_path;
};
CHECK_SIZEOF(DarkSpinCommand, 0x1C);

/* The player dashes along a row of rings (Behavior::LightDash). */
class LightDashCommand : public PlayerCommand {
  public:
    LightDashCommand(int priority) : PlayerCommand(TYPE_LIGHT_DASH, priority) {} /* 0x800A118C */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);             /* 0x8009C0DC */
};
CHECK_SIZEOF(LightDashCommand, 0x14);

/* The player touches a line on which it can hang (Behavior::LineHang). CatchStick and the bars of
 * ElecBar send it when the player's movement comes near the line; charInfo is the gadget's. The
 * North American Xbox release passes it by reference and line by value (0x18D2C0); here the call of
 * the bars constructs a temporary for each. */
class TouchLineCommand : public PlayerCommand {
  public:
    TouchLineCommand(const boost::weak_ptr<CharInfo> &charInfo,
                     boost::weak_ptr<Sonicteam::System::Geometry::Line> line, int priority)
        : PlayerCommand(TYPE_TOUCH_LINE, priority), m_charInfo(charInfo), m_line(line) {
    } /* 0x800F618C */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009BF04 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_charInfo;
    /* 0x1C */ boost::weak_ptr<Sonicteam::System::Geometry::Line> m_line;
};
CHECK_SIZEOF(TouchLineCommand, 0x24);

/* The player hangs on target (Behavior::SomethingHang), with its hands at *position and with the
 * rotation *angles. Both belong to the gadget and must exist as long as the player hangs on it
 * (unchecked). Coaster, Helicopter, Parachute, Rocket and UpDownReel send it when the player
 * touches them, some of them again in each update.
 *
 * The North American Xbox release passes target by reference (0x1A9D70). */
class TouchHangCommand : public PlayerCommand {
  public:
    enum HangFlag {
        HANG_CAN_JUMP = 0x1,
        HANG_CAN_USE_WEAPON = 0x2,
        HANG_NO_LET_GO = 0x4 /* the action button does not let the player go */
    };

    TouchHangCommand(const boost::weak_ptr<CharInfo> &target, const Vector3 *position,
                     const Angle3 *angles, int hangFlags, int priority)
        : PlayerCommand(TYPE_TOUCH_HANG, priority), m_target(target), m_position(position),
          m_angles(angles), m_hangFlags(hangFlags) {}                /* 0x80115B70 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009BD80 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_target;
    /* 0x1C */ const Vector3 *m_position;
    /* 0x20 */ const Angle3 *m_angles;
    /* 0x24 */ int m_hangFlags; /* HangFlag */
};
CHECK_SIZEOF(TouchHangCommand, 0x28);

/* The player uses its Chaos Blast (Behavior::ChaosBlast). */
class ChaosBlastCommand : public PlayerCommand {
  public:
    ChaosBlastCommand(int priority) : PlayerCommand(TYPE_CHAOS_BLAST, priority) {} /* 0x800A12F8 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);               /* 0x8009BCD8 */
};
CHECK_SIZEOF(ChaosBlastCommand, 0x14);

/* The player uses its Chaos Control (Behavior::ChaosControl). */
class ChaosControlCommand : public PlayerCommand {
  public:
    ChaosControlCommand(int priority)
        : PlayerCommand(TYPE_CHAOS_CONTROL, priority) {}             /* 0x800A12B4 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009BC30 */
};
CHECK_SIZEOF(ChaosControlCommand, 0x14);

/* The player starts to use its weapon (WeaponBase::StartUse). Only ShadowExecuter handles it. */
class StartUseWeaponCommand : public PlayerCommand {
  public:
    StartUseWeaponCommand(int priority)
        : PlayerCommand(TYPE_START_USE_WEAPON, priority) {} /* 0x800A1380 */
};
CHECK_SIZEOF(StartUseWeaponCommand, 0x14);

/* The player breaks off the use of its weapon (WeaponBase::CancelUse). The controller sends it when
 * the player uses a shooting weapon without the ability UseWeapon. Only ShadowExecuter handles
 * it. */
class CancelUseWeaponCommand : public PlayerCommand {
  public:
    CancelUseWeaponCommand(int priority)
        : PlayerCommand(TYPE_CANCEL_USE_WEAPON, priority) {} /* 0x8009F7A0 */
};
CHECK_SIZEOF(CancelUseWeaponCommand, 0x14);

/* The player stops using its weapon (WeaponBase::EndUse), because the attack button has gone up,
 * the stage is stopped or the input is ignored. Only ShadowExecuter handles it. */
class EndUseWeaponCommand : public PlayerCommand {
  public:
    EndUseWeaponCommand(int priority)
        : PlayerCommand(TYPE_END_USE_WEAPON, priority) {} /* 0x800A133C */
};
CHECK_SIZEOF(EndUseWeaponCommand, 0x14);

/* The player takes a weapon. On the ground this starts Behavior::PickupWeapon. A player that is in
 * the air or runs fast drops the weapon that it has and uses the new one (UseCommand) at once. The
 * North American Xbox release passes weapon by value (0x8A7B0). */
class PickupWeaponCommand : public PlayerCommand {
  public:
    PickupWeaponCommand(boost::weak_ptr<CharInfo> weapon, int priority)
        : PlayerCommand(TYPE_PICKUP_WEAPON, priority), m_weapon(weapon) {} /* 0x800A0F78 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);       /* 0x8009B9CC */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_weapon;
};
CHECK_SIZEOF(PickupWeaponCommand, 0x1C);

/* The player drops its weapon: on the ground with Behavior::PickupWeapon, in the air or while it
 * runs fast at once. */
class CastWeaponCommand : public PlayerCommand {
  public:
    CastWeaponCommand(int priority) : PlayerCommand(TYPE_CAST_WEAPON, priority) {} /* 0x800A1270 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);               /* 0x8009B810 */
};
CHECK_SIZEOF(CastWeaponCommand, 0x14);

/* Gives the player a weapon; it drops one of another kind first. A weapon (Arms) sends it to the
 * character that uses it (UseCommand). */
class AddWeaponCommand : public PlayerCommand {
  public:
    AddWeaponCommand(Weapon::Kind::Id weaponKind, int ammo, int priority)
        : PlayerCommand(TYPE_ADD_WEAPON, priority), m_weaponKind(weaponKind), m_ammo(ammo) {
    } /* 0x8011F478 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009B70C */

    /* 0x14 */ Weapon::Kind::Id m_weaponKind;
    /* 0x18 */ int m_ammo; /* negative: the kind's default amount */
};
CHECK_SIZEOF(AddWeaponCommand, 0x1C);

/* Gives the player an item; an NPC passes it on to the player that it follows. Most senders use
 * SendGetItemCommand (GadgetCharInfo.h). */
class GetItemCommand : public PlayerCommand {
  public:
    /* 0x8015F760 */
    GetItemCommand(ItemKind item, int count, bool showIcon, int priority)
        : PlayerCommand(TYPE_GET_ITEM, priority), m_item(item), m_count(count),
          m_showIcon(showIcon) {}
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009B4CC */

    /* 0x14 */ ItemKind m_item;
    /* The number of rings, or what the gauge gains; the other kinds do not use it. */
    /* 0x18 */ int m_count;
    /* Whether the icon of the item appears on the screen. */
    /* 0x1C */ bool m_showIcon;
};
CHECK_SIZEOF(GetItemCommand, 0x20);

/* The player goes to target and then does what action says (Control::Approach). UserInput sends it
 * for the action button when the nearest target can be picked up (flag 0x20 of Target) or turned
 * over (flag 0x40). */
class ApproachControlCommand : public PlayerCommand {
  public:
    /* An enumeration in the original too: the value is a word in the GameCube releases (USA
     * (GUPE8P) 0x8009B3A8) and a single byte in the PS2 release (SLUS-21261, 0x3A1290), as the
     * enumerations of the two compilers are. The byte is loaded as a signed one there, which
     * suggests that the original also has a negative value. */
    enum Action {
        ACTION_PICKUP_OBJECT = 1, /* PickupObjectCommand */
        ACTION_TURN_OVER = 2      /* TurnOverCommand */
    };

    ApproachControlCommand(Action action, const boost::weak_ptr<Target> &target, int priority)
        : PlayerCommand(TYPE_APPROACH_CONTROL, priority), m_action(action), m_target(target) {
    } /* 0x800A1064 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009B360 */

    /* 0x14 */ Action m_action;
    /* 0x18 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(ApproachControlCommand, 0x20);

/* The player picks target up (Behavior::PickupObject). Control::Approach sends it when the player
 * has reached the target. */
class PickupObjectCommand : public PlayerCommand {
  public:
    PickupObjectCommand(const boost::weak_ptr<Target> &target, int priority)
        : PlayerCommand(TYPE_PICKUP_OBJECT, priority), m_target(target) {} /* 0x8009E114 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);       /* 0x8009B200 */

    /* 0x14 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(PickupObjectCommand, 0x1C);

/* The player throws an object (Behavior::Throw). Not to be confused with the global ThrowCommand
 * (CharCommonCommand.h), which the object gets. */
class ThrowCommand : public PlayerCommand {
  public:
    ThrowCommand(const boost::weak_ptr<PickupCharInfo> &object, int priority)
        : PlayerCommand(TYPE_THROW, priority), m_object(object) {}   /* 0x800A1220 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009B0A0 */

    /* 0x14 */ boost::weak_ptr<PickupCharInfo> m_object; /* empty: the one that the player holds */
};
CHECK_SIZEOF(ThrowCommand, 0x1C);

/* The player turns target over (Behavior::TurnOver). Control::Approach sends it when the player has
 * reached the target. */
class TurnOverCommand : public PlayerCommand {
  public:
    TurnOverCommand(const boost::weak_ptr<Target> &target, int priority)
        : PlayerCommand(TYPE_TURN_OVER, priority), m_target(target) {} /* 0x8009E0C4 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);   /* 0x8009AF40 */

    /* 0x14 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(TurnOverCommand, 0x1C);

/* A gadget launches the player (Behavior::Launch). The velocity comes with a SetVelocityCommand. */
class LaunchCommand : public PlayerCommand {
  public:
    LaunchCommand(int launchFlags, int priority);                    /* 0x8009AEF8 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009ADD8 */

    /* 0x14 */ int m_launchFlags; /* Behavior::InitializeArgsLaunch::Flag */
};
CHECK_SIZEOF(LaunchCommand, 0x18);

/* The player gets into an air stream (enable) or out of it. Execute only starts Behavior::Stream;
 * that behaviour and LineHang handle both. ElecFan, Fan and TornadoTowing send it. */
class StreamCommand : public PlayerCommand {
  public:
    StreamCommand(bool enable, int priority);                        /* 0x8009AD8C */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009ACD8 */

    /* 0x14 */ int m_enable;
};
CHECK_SIZEOF(StreamCommand, 0x18);

/* The player gets on a vehicle and drives it (Behavior::DriveVehicle). */
class GetOnVehicleCommand : public PlayerCommand {
  public:
    GetOnVehicleCommand(const boost::weak_ptr<Vehicle::TVehicleBase> &vehicle,
                        int priority); /* 0x8009AC80 */
    virtual ~GetOnVehicleCommand();
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009AA74 */

    /* 0x14 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
};
CHECK_SIZEOF(GetOnVehicleCommand, 0x1C);

/* From now on the player faces in the camera's direction while it moves (the status bit
 * ParallelMove; Behavior::Ground::UpdateParallelMove). UserInput sends it when
 * PlayerInput::BUTTON_PARALLEL_MOVE is held. */
class StartParallelMoveCommand : public PlayerCommand {
  public:
    StartParallelMoveCommand(int priority)
        : PlayerCommand(TYPE_START_PARALLEL_MOVE, priority) {}       /* 0x800A222C */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009A9F4 */
};
CHECK_SIZEOF(StartParallelMoveCommand, 0x14);

/* Ends what StartParallelMoveCommand started. */
class EndParallelMoveCommand : public PlayerCommand {
  public:
    EndParallelMoveCommand(int priority)
        : PlayerCommand(TYPE_END_PARALLEL_MOVE, priority) {}         /* 0x800A21E8 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009A974 */
};
CHECK_SIZEOF(EndParallelMoveCommand, 0x14);

/* Adds a reason for the player to be invincible (enable) or takes one away
 * (PlayerBase::SetInvincible). TornadoTowing sends it when it takes a character along and when it
 * lets the character go. */
class InvincibleCommand : public PlayerCommand {
  public:
    InvincibleCommand(bool enable, int priority)
        : PlayerCommand(TYPE_INVINCIBLE, priority), m_enable(enable) {} /* 0x800DE768 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);    /* 0x8009A8F8 */

    /* 0x14 */ bool m_enable;
};
CHECK_SIZEOF(InvincibleCommand, 0x18);

/* The player ignores the input, or only the direction in which it is to go. Most senders are
 * gadgets that launch a character. Except with MODE_END the queued commands of the controls are
 * deleted as well (CharCommandManager::Cancel): those with the priority 1, and with KIND_INPUT also
 * those with 2. */
class IgnoreInputCommand : public PlayerCommand {
  public:
    /* Enumerations in the original too: the two values are words in the GameCube releases (USA
     * (GUPE8P) 0x8009A7C4 and 0x8009A7E4) and single bytes in the PS2 release (SLUS-21261, 0x3A0550
     * and 0x3A0570), as the enumerations of the two compilers are. */
    enum Kind {
        KIND_INPUT = 0,       /* the status bit IgnoreInput */
        KIND_ACCELERATION = 1 /* the status bit IgnoreAccel */
    };
    /* See the functions of PlayerBase that Execute calls. */
    enum Mode {
        MODE_TIME = 0,       /* for m_seconds */
        MODE_UNTIL_FALL = 1, /* until the player falls or stands on the ground */
        MODE_START = 2,      /* until a command with MODE_END */
        MODE_END = 3
    };

    /* 0x800DE704 */
    IgnoreInputCommand(Kind kind, float seconds)
        : PlayerCommand(TYPE_IGNORE_INPUT, 0), m_seconds(seconds), m_mode(MODE_TIME), m_kind(kind) {
    }
    /* 0x800774C4: leaves m_seconds unset; no sender gives MODE_TIME. */
    IgnoreInputCommand(Mode mode, Kind kind)
        : PlayerCommand(TYPE_IGNORE_INPUT, 0), m_mode(mode), m_kind(kind) {}
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009A77C */

    /* 0x14 */ float m_seconds;
    /* 0x18 */ Mode m_mode;
    /* 0x1C */ Kind m_kind;
};
CHECK_SIZEOF_GC(IgnoreInputCommand, 0x20);
CHECK_SIZEOF_PS2(IgnoreInputCommand, 0x1C);

/* Lets the player play a motion (PlayerMotion::SetMotion). StretchGrass and ElecSearchLight send
 * it, and the control Bukuu. The PS2 release (SLUS-21261) reads the state as one byte (0x3A04C0).
 * The place of blendFrames among the parameters is inferred from SetExternalMotionCommand: the
 * North American Xbox release expands this constructor at its uses. */
class SetMotionCommand : public PlayerCommand {
  public:
    /* 0x8009E880 */
    SetMotionCommand(PlayerMotion::State state, float blendFrames, int priority)
        : PlayerCommand(TYPE_SET_MOTION, priority), m_state(state), m_blendFrames(blendFrames) {}
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009A6EC */

    /* 0x14 */ PlayerMotion::State m_state;
    /* 0x18 */ float m_blendFrames;
};
CHECK_SIZEOF(SetMotionCommand, 0x1C);

/* Lets the player play a motion that belongs to its vehicle (PlayerMotion::SetExternalMotion).
 * TVehicleCarMove and VehicleModel send it to the driver. The place of blendFrames among the
 * parameters is from the North American Xbox release (0x241F00). */
class SetExternalMotionCommand : public PlayerCommand {
  public:
    /* 0x801BC8A0 */
    SetExternalMotionCommand(const ExternalMotion &motion, float blendFrames, int priority)
        : PlayerCommand(TYPE_SET_EXTERNAL_MOTION, priority), m_motion(motion),
          m_blendFrames(blendFrames) {}
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009A65C */
    virtual std::string GetDescription() const;                      /* 0x8009A5E4 */

    /* 0x14 */ ExternalMotion m_motion;
    /* 0x20 */ float m_blendFrames;
};
CHECK_SIZEOF(SetExternalMotionCommand, 0x24);

/* The sender controls the player from now on (Behavior::ExternalControl). With the first
 * constructor the player follows *position and *rotation as long as controller exists: StretchGrass
 * carries the player like this. Both belong to the controller and must exist as long as it does
 * (unchecked). With the second one the player stays where it is, unless the sender moves it with
 * SetPositionCommands.
 *
 * The North American Xbox release passes controller by reference (0x1E0FC0). */
class StartExternalControlCommand : public PlayerCommand {
  public:
    StartExternalControlCommand(const boost::weak_ptr<CharInfo> &controller,
                                const Vector3 *position, const Angle3 *rotation, int controlFlags,
                                int priority)
        : PlayerCommand(TYPE_START_EXTERNAL_CONTROL, priority), m_controller(controller),
          m_position(position), m_rotation(rotation), m_controlFlags(controlFlags) {
    } /* 0x8014D730 */
    StartExternalControlCommand(int controlFlags, int priority)
        : PlayerCommand(TYPE_START_EXTERNAL_CONTROL, priority), m_position(0), m_rotation(0),
          m_controlFlags(controlFlags) {}                            /* 0x8009E8D8 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009A414 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_controller;
    /* 0x1C */ const Vector3 *m_position;
    /* 0x20 */ const Angle3 *m_rotation;
    /* 0x24 */ int m_controlFlags; /* Behavior::ExternalControl::ControlFlag */
};
CHECK_SIZEOF(StartExternalControlCommand, 0x28);

/* Ends what StartExternalControlCommand started: the player falls (Behavior::ExternalControl). */
class EndExternalControlCommand : public PlayerCommand {
  public:
    EndExternalControlCommand(int priority)
        : PlayerCommand(TYPE_END_EXTERNAL_CONTROL, priority) {} /* 0x8009E614 */
};
CHECK_SIZEOF(EndExternalControlCommand, 0x14);

/* Turns the gravity: direction is up for the player from now on (PlayerBase::m_worldUp). It is
 * stored with the length 1; one that is close to zero becomes (0, 1, 0). SetStageGravityDirection
 * sends the command to the player and the NPCs. */
class SetGravityCommand : public PlayerCommand {
  public:
    SetGravityCommand(const Vector3 &direction, int priority); /* 0x8009A368 */
    virtual ~SetGravityCommand();
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009A298 */
    virtual std::string GetDescription() const;                      /* 0x8009A224 */

    /* 0x14 */ Vector3 m_direction;
};
CHECK_SIZEOF_GC(SetGravityCommand, 0x20);
CHECK_SIZEOF_PS2(SetGravityCommand, 0x30);

/* From now on the player counts as standing on the ground (the status bit OnGround). DashPanel
 * sends it. */
class PressGroundCommand : public PlayerCommand {
  public:
    PressGroundCommand(int priority); /* 0x8009A1E0 */
    virtual ~PressGroundCommand();
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x8009A11C */
};
CHECK_SIZEOF(PressGroundCommand, 0x14);

/* Changes the player to its super form, or back. ChangePlayerToSuper (PlayerUtility.h) sends
 * it with true; nothing sends it with false. */
class ToSuperCommand : public PlayerCommand {
  public:
    ToSuperCommand(bool enable); /* 0x8009A0CC */
    virtual ~ToSuperCommand();
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x80099F1C */

    /* 0x14 */ int m_enable;
};
CHECK_SIZEOF(ToSuperCommand, 0x18);

/* The player travels along a path through an electric circuit (Behavior::ElectricCircuit).
 * ElecCircuitEntrance sends it. */
class ElectricCircuitCommand : public PlayerCommand {
  public:
    /* 0x801F8A5C */
    ElectricCircuitCommand(const Path &path, int priority, bool blendRotation)
        : PlayerCommand(TYPE_ELECTRIC_CIRCUIT, priority), m_path(path),
          m_blendRotation(blendRotation) {}
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x80099DB0 */

    /* 0x14 */ Path m_path;
    /* 0x1C */ bool m_blendRotation;
};
CHECK_SIZEOF(ElectricCircuitCommand, 0x20);

/* The player's head looks at a position for a time (PlayerTargetBase::SetLookAtPosition). While
 * there is input, AirSaucer and Walker send it to the player who rides them, with 0.05 seconds and
 * the position 30 m away in the direction of the input. */
class SetLookAtPositionCommand : public PlayerCommand {
  public:
    SetLookAtPositionCommand(const Vector3 &position, float seconds); /* 0x80099D4C */
    virtual ~SetLookAtPositionCommand();
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x80099C60 */

    /* 0x14 */ Vector3 m_position;
    /* 0x20 */ float m_seconds;
};
CHECK_SIZEOF_GC(SetLookAtPositionCommand, 0x24);
CHECK_SIZEOF_PS2(SetLookAtPositionCommand, 0x40);

/* The player runs in the direction for a time (CreateAccelerateInput in PlayerActingInput.h).
 * DashPanel and JumpBoard send it with the value of their parameter "nocontrol time (sec)". */
class ActingAccelerateCommand : public PlayerCommand {
  public:
    ActingAccelerateCommand(float seconds, const Vector3 &direction); /* 0x80099BFC */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);  /* 0x80099B18 */

    /* 0x14 */ float m_seconds;
    /* 0x18 */ Vector3 m_direction;
};
CHECK_SIZEOF_GC(ActingAccelerateCommand, 0x24);
CHECK_SIZEOF_PS2(ActingAccelerateCommand, 0x30);

/* Ends what ActingAccelerateCommands started (Controller::CancelActing). WarpCharacter
 * (PlayerUtility.h) sends it. */
class CancelActingCommand : public PlayerCommand {
  public:
    CancelActingCommand(int priority);                               /* 0x80099AD4 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x80099A50 */
};
CHECK_SIZEOF(CancelActingCommand, 0x14);

/* Resets the stage camera of the player (PJSCamera::StageCameraSystem::ResetCamera). WarpCharacter
 * (PlayerUtility.h) sends it. */
class ResetCameraCommand : public PlayerCommand {
  public:
    ResetCameraCommand(int priority)
        : PlayerCommand(TYPE_RESET_CAMERA, priority) {}              /* 0x800B81B4 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x80099898 */
};
CHECK_SIZEOF(ResetCameraCommand, 0x14);

/* Takes from the player what it has: its weapon (unless the status bit WeaponLocked is set), the
 * object that it holds, its barrier, the time for which it is invincible and the parallel movement.
 * Then the queued commands with the priorities 1 to 6 are deleted, whoever they are for
 * (CharCommandManager::Cancel). ResetPlayer (PlayerUtility.h) sends it. */
class ResetCommand : public PlayerCommand {
  public:
    ResetCommand(); /* 0x80099854 */
    virtual ~ResetCommand();
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x80099658 */
};
CHECK_SIZEOF(ResetCommand, 0x14);

} // namespace Player

#endif
