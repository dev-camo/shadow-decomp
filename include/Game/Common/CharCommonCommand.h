#ifndef GAME_COMMON_CHARCOMMONCOMMAND_H
#define GAME_COMMON_CHARCOMMONCOMMAND_H

#include "Game/Common/CharCommand.h"
#include "Game/Math/Geometry.h"
#include "Game/Math/RotateOrder.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class Target;
namespace Weapon {
class WeaponVacuumBase;
}

/* The commands that are not only for players, NPCs or gadgets (class names from RTTI, with
 * CharCommand as their only base), in the order of their numbers. Those for players are in
 * PlayerCommand.h, those for NPCs in NpcCommand.h.
 *
 * Each class declares the overrides of CharCommand's virtual functions that its original vtable
 * holds. The overrides, the vtables and the constructors are in CharCommonCommand.cpp, except
 * the constructors that are defined in their classes here. The original has one copy of each of
 * those, after the first function in the link that constructs the command, where an inline
 * function's out-of-line copy goes. None is expanded at its uses, because each calls the inline
 * constructor of the base class. The North American Xbox release does expand some, for example
 * SetAngleCommand's in TornadoTowing::Launch (0x1CD800). The destructors are implicit, except
 * SpringCommand's and AnnounceAttackCommand's. The comment at a function gives its address in USA
 * (GUPE8P), for a constructor that is defined here the address of the copy.
 *
 * Only the five commands from SetPositionCommand to AccelerateCommand override Execute. A receiver
 * can use them in another way instead, or only mark them as received: Player::Behavior::Grind, for
 * example, takes the length of SetVelocityCommand's vector as the speed on the rail.
 *
 * The names of the parameters, the members and the enumerations are inferred from what the senders
 * pass and what the receivers do with it. Objects are passed by address. That the parameters are
 * const references is inferred: where a sender computes the object, the original builds it into a
 * temporary after the allocation of the command (AccelerateInputCommand's at 0x8018CEFC and
 * 0x80294B94, for example).
 *
 * Most senders give the priority 4 (CharCommandManager::Priority), as the constructors without that
 * parameter do. The player's own controls give 1 or 2, WarpCharacter (PlayerUtility.h) 0. */

/* The direction in which a character is to go, for one frame. The controls of players and NPCs send
 * it, the tasks that CreateAccelerateInput starts (PlayerActingInput.h), and a soldier to the
 * AirSaucer that it rides. The player's control computes the direction from the stick and the
 * camera; it is at most 1 long.
 *
 * Player::Executer adds the directions of a frame up in PlayerBase::m_inputVector. A player that
 * drives a vehicle or hangs on a gadget passes the command on to it: this is how vehicles, the
 * Coaster and the Parachute are steered. */
class AccelerateInputCommand : public CharCommand {
  public:
    AccelerateInputCommand(const Vector3 &input, int priority); /* 0x801DBE84 */
    virtual std::string GetDescription() const;                 /* 0x801DBE10 */
    virtual const char *GetName() const;                        /* 0x801DBE04 */

    /* 0x14 */ Vector3 m_input;
};
CHECK_SIZEOF_GC(AccelerateInputCommand, 0x20);
CHECK_SIZEOF_PS2(AccelerateInputCommand, 0x30);

/* Execute puts the receiver at a position. Most senders are gadgets that catch, hold or launch a
 * character. The controllers of the rail rides (BKTankController, EggBalloonController and
 * EscapePlaneController) take x as the number of a route and y as the fraction of its length at
 * which the ride goes on. */
class SetPositionCommand : public CharCommand {
  public:
    SetPositionCommand(const Vector3 &position, int priority)
        : CharCommand(TYPE_SET_POSITION, priority), m_position(position) {} /* 0x8009E51C */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);        /* 0x801DBD84 */
    virtual std::string GetDescription() const;                             /* 0x801DBD10 */
    virtual const char *GetName() const;                                    /* 0x801DBD04 */

    /* 0x14 */ Vector3 m_position;
};
CHECK_SIZEOF_GC(SetPositionCommand, 0x20);
CHECK_SIZEOF_PS2(SetPositionCommand, 0x30);

/* Execute gives the receiver a rotation. order says how the three angles are applied; all senders
 * give ROTATE_ORDER_ZXY. The angles are converted when the receiver has another order
 * (CharInfo::m_rotateOrder). */
class SetAngleCommand : public CharCommand {
  public:
    /* 0x800B81F8 */
    SetAngleCommand(const Angle3 &angles, RotateOrder order, int priority)
        : CharCommand(TYPE_SET_ANGLE, priority), m_angles(angles), m_order(order) {}
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver); /* 0x801DBBFC */
    virtual std::string GetDescription() const;                      /* 0x801DBB70 */
    virtual const char *GetName() const;                             /* 0x801DBB64 */

    /* 0x14 */ Angle3 m_angles;
    /* 0x20 */ RotateOrder m_order;
};
CHECK_SIZEOF(SetAngleCommand, 0x24);

/* Execute clears the receiver's velocity. Most senders are gadgets that catch or launch a
 * character. */
class ClrVelocityCommand : public CharCommand {
  public:
    ClrVelocityCommand(int priority) : CharCommand(TYPE_CLR_VELOCITY, priority) {} /* 0x8009E934 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);               /* 0x801DBAE4 */
    virtual const char *GetName() const;                                           /* 0x801DBAD8 */
};
CHECK_SIZEOF(ClrVelocityCommand, 0x14);

/* Execute adds a velocity to the receiver's. Only gadgets that launch a character send it, each
 * after a ClrVelocityCommand. */
class SetVelocityCommand : public CharCommand {
  public:
    SetVelocityCommand(const Vector3 &velocity, int priority)
        : CharCommand(TYPE_SET_VELOCITY, priority), m_velocity(velocity) {} /* 0x800DE6B4 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);        /* 0x801DBA50 */
    virtual std::string GetDescription() const;                             /* 0x801DB9DC */
    virtual const char *GetName() const;                                    /* 0x801DB9D0 */

    /* 0x14 */ Vector3 m_velocity;
};
CHECK_SIZEOF_GC(SetVelocityCommand, 0x20);
CHECK_SIZEOF_PS2(SetVelocityCommand, 0x30);

/* Execute adds an acceleration to the receiver's. The fans, the vacuum weapons and the controls of
 * the NPCs send it. The controllers of the rail rides take x as the new speed of the ride, and
 * BKTankController takes z as the time that the change lasts. */
class AccelerateCommand : public CharCommand {
  public:
    AccelerateCommand(const Vector3 &acceleration, int priority)
        : CharCommand(TYPE_ACCELERATE, priority), m_acceleration(acceleration) {} /* 0x8006E354 */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);              /* 0x801DB948 */
    virtual std::string GetDescription() const;                                   /* 0x801DB8D4 */
    virtual const char *GetName() const;                                          /* 0x801DB8C8 */

    /* 0x14 */ Vector3 m_acceleration;
};
CHECK_SIZEOF_GC(AccelerateCommand, 0x20);
CHECK_SIZEOF_PS2(AccelerateCommand, 0x30);

/* Hurts the receiver. Only the vehicles AirSaucer, BirdBase and Walker read m_damage. Players and
 * NPCs start Player::Behavior::Damage with the direction of the hit; the constructor without one
 * leaves it zero. The place of damage among the parameters is from the North American Xbox release
 * (0x506D0 and 0x50730). */
class DamageCommand : public CharCommand {
  public:
    DamageCommand(float damage, int priority);                           /* 0x801DB864 */
    DamageCommand(float damage, const Vector3 &direction, int priority); /* 0x801DB804 */
    virtual const char *GetName() const;                                 /* 0x801DB7FC */

    /* 0x14 */ float m_damage;
    /* 0x18 */ Vector3 m_direction;
};
CHECK_SIZEOF_GC(DamageCommand, 0x24);
CHECK_SIZEOF_PS2(DamageCommand, 0x30);

/* Kills a player. The player's controller sends it when the player has touched something deadly, a
 * vehicle to its rider when that happens to the vehicle. A balloon of the shooting game
 * (PARK_BALLOON) that bursts sends it to its generator, which counts them. */
class DeadCommand : public CharCommand {
  public:
    DeadCommand(int priority) : CharCommand(TYPE_DEAD, priority) {} /* 0x8009EE8C */
    virtual const char *GetName() const;                            /* 0x801DB7F4 */
};
CHECK_SIZEOF(DeadCommand, 0x14);

/* Switches a route of a rail ride over. A rail switch that is hit sends it with its parameter
 * "route" to the EscapePlaneController; BKTankController and EggBalloonController would do the same
 * with it. The command's own text calls the number "UserData". */
class SwitchCommand : public CharCommand {
  public:
    SwitchCommand(s32 userData)
        : CharCommand(TYPE_SWITCH, 4), m_userData(userData) {} /* 0x80257C94 */
    virtual std::string GetDescription() const;                /* 0x801DB780 */
    virtual const char *GetName() const;                       /* 0x801DB7EC */

    /* 0x14 */ s32 m_userData;
};
CHECK_SIZEOF(SwitchCommand, 0x18);

/* A player that hangs on the receiver, a wall, jumps off (Player::Behavior::WallHang). This breaks
 * a BreakWall that is cracked, and the wall keeps the player as the one who broke it. No receiver
 * reads the position, which is the player's. */
class WallJumpCommand : public CharCommand {
  public:
    WallJumpCommand(const boost::weak_ptr<CharInfo> &jumper,
                    const Vector3 &position);   /* 0x801DB71C */
    virtual std::string GetDescription() const; /* 0x801DB6A8 */
    virtual const char *GetName() const;        /* 0x801DB69C */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_jumper;
    /* 0x1C */ Vector3 m_position;
};
CHECK_SIZEOF_GC(WallJumpCommand, 0x28);
CHECK_SIZEOF_PS2(WallJumpCommand, 0x30);

/* From now on rider stands or hangs on the receiver, or the receiver controls it. The behaviours
 * LineHang, SomethingHang and ExternalControl send it when they start, and the CharaColliMove of a
 * player or a vehicle to the object that it comes to stand on. No receiver reads the position,
 * which is the rider's. */
class RideCommand : public CharCommand {
  public:
    RideCommand(const boost::weak_ptr<CharInfo> &rider, const Vector3 &position); /* 0x801DB638 */
    virtual std::string GetDescription() const;                                   /* 0x801DB5C4 */
    virtual const char *GetName() const;                                          /* 0x801DB5BC */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_rider;
    /* 0x1C */ Vector3 m_position;
};
CHECK_SIZEOF_GC(RideCommand, 0x28);
CHECK_SIZEOF_PS2(RideCommand, 0x30);

/* Ends what a RideCommand started; the same classes send it. No receiver reads what it carries. */
class LeaveCommand : public CharCommand {
  public:
    LeaveCommand(const boost::weak_ptr<CharInfo> &rider, const Vector3 &position); /* 0x801DB558 */
    virtual std::string GetDescription() const;                                    /* 0x801DB4E4 */
    virtual const char *GetName() const;                                           /* 0x801DB4DC */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_rider;
    /* 0x1C */ Vector3 m_position;
};
CHECK_SIZEOF_GC(LeaveCommand, 0x28);
CHECK_SIZEOF_PS2(LeaveCommand, 0x30);

/* user uses the receiver: takes the weapon (Arms) or the ring (Ring), enters the warp hole
 * (SetWarpHole), is shot off (Catapult, Rocket), turns the object over (TurnOverTask) and so on.
 * Some gadgets send it to the one that made them: a Bomb and a HealingUnit to their BombServer when
 * they are deleted, a Rocket to its RocketBase when a player boards it.
 *
 * Only Player::Behavior::LightDash gives a target and only Ring reads it: it says which ring of the
 * gadget the player takes. */
class UseCommand : public CharCommand {
  public:
    UseCommand(const boost::weak_ptr<CharInfo> &user); /* 0x801DB480 */
    UseCommand(const boost::weak_ptr<CharInfo> &user,
               const boost::weak_ptr<Target> &target); /* 0x801DB41C */
    virtual const char *GetName() const;               /* 0x801DB414 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_user;
    /* 0x1C */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(UseCommand, 0x24);

/* sender is ready for the next step. An object that a player picks up answers with it, a player who
 * starts to turn an object over sends it to the object, and a rocket that has arrived to its base,
 * which then makes another one. No receiver reads the sender. */
class ReadyCommand : public CharCommand {
  public:
    ReadyCommand(const boost::weak_ptr<CharInfo> &sender); /* 0x801DB3C0 */
    virtual const char *GetName() const;                   /* 0x801DB3B8 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
};
CHECK_SIZEOF(ReadyCommand, 0x1C);

/* sender, a player, breaks off what it does with the receiver. SomethingHang sends it when the
 * player is hurt or dies (UpDownReel then does not launch the player), TurnOver when it ends before
 * the object has been turned over. No receiver reads the sender. */
class CancelCommand : public CharCommand {
  public:
    CancelCommand(const boost::weak_ptr<CharInfo> &sender); /* 0x801DB364 */
    virtual const char *GetName() const;                    /* 0x801DB35C */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
};
CHECK_SIZEOF(CancelCommand, 0x1C);

/* Heals the receiver. A healing blast (HealingUnit::HealingBlast) sends it to what it reaches, with
 * the character that threw the unit or fired the cannon as sender. An enemy gets amount hit points
 * and gives the sender a score the first time; a Researcher that waits for help counts for the
 * mission. */
class RecoverCommand : public CharCommand {
  public:
    RecoverCommand(const boost::weak_ptr<CharInfo> &sender, float amount); /* 0x801DB2F8 */
    virtual const char *GetName() const;                                   /* 0x801DB2F0 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
    /* 0x1C */ float m_amount;
};
CHECK_SIZEOF(RecoverCommand, 0x20);

/* picker picks the receiver up. Player::Behavior::PickupObject sends it with a point near the
 * player, 0.4 seconds and the player's up vector. Only a ThrowBomb uses these three: in that time
 * it flies to the place that is its own radius above the point. ContainerNormal just stores them;
 * the other containers, Bomb and HealingUnit read only the picker. Each receiver answers with a
 * ReadyCommand. The place of duration among the parameters is from the North American Xbox release
 * (0x50D40). */
class PickupCommand : public CharCommand {
  public:
    PickupCommand(const boost::weak_ptr<CharInfo> &picker, const Vector3 &position,
                  const Vector3 &up, float duration); /* 0x801DB26C */
    virtual const char *GetName() const;              /* 0x801DB264 */

    /* 0x14 */ Vector3 m_position;
    /* 0x20 */ float m_duration;
    /* 0x24 */ boost::weak_ptr<CharInfo> m_picker;
    /* 0x2C */ Vector3 m_up;
};
CHECK_SIZEOF_GC(PickupCommand, 0x38);
CHECK_SIZEOF_PS2(PickupCommand, 0x50);

/* caster drops the receiver, which it held (Player::DropHeldObject). The object flies up and falls
 * in the direction of -up. No receiver reads the caster. */
class CastCommand : public CharCommand {
  public:
    CastCommand(const boost::weak_ptr<CharInfo> &caster, const Vector3 &up); /* 0x801DB200 */
    virtual const char *GetName() const;                                     /* 0x801DB1F8 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_caster;
    /* 0x1C */ Vector3 m_up;
};
CHECK_SIZEOF_GC(CastCommand, 0x28);
CHECK_SIZEOF_PS2(CastCommand, 0x30);

/* thrower throws the receiver, which it held (ThrowHeldObject). The object flies forward and falls
 * in the direction of -up. A Bomb and the containers keep the thrower as the one who breaks them.
 * Not to be confused with Player::ThrowCommand, which makes a player throw what it holds. */
class ThrowCommand : public CharCommand {
  public:
    ThrowCommand(const boost::weak_ptr<CharInfo> &thrower, const Vector3 &up); /* 0x801DB194 */
    virtual const char *GetName() const;                                       /* 0x801DB18C */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_thrower;
    /* 0x1C */ Vector3 m_up;
};
CHECK_SIZEOF_GC(ThrowCommand, 0x28);
CHECK_SIZEOF_PS2(ThrowCommand, 0x30);

/* A vacuum weapon (VacuumPod or VacuumEgg) or the magnet barrier of a player (MagnetEffect) sucks
 * the receiver in. The receiver makes a VacuumObject from the command, which copies m_weapon,
 * m_charInfo and m_ammo and flies to the weapon or the player. */
class VacuumCommand : public CharCommand {
  public:
    VacuumCommand(const boost::weak_ptr<Target> &target,
                  const boost::weak_ptr<Weapon::WeaponVacuumBase> &weapon,
                  s32 ammo); /* 0x801DB0D8 */
    /* For the magnet barrier; m_ammo is 1. */
    VacuumCommand(const boost::weak_ptr<Target> &target,
                  const boost::weak_ptr<CharInfo> &charInfo); /* 0x801DB004 */
    virtual const char *GetName() const;                      /* 0x801DAFFC */
    /* Returns the one that vacuums: the weapon's owner while the weapon exists, otherwise
     * m_charInfo while it does, otherwise an empty pointer (0x801DADFC). A member function in the
     * North American Xbox release too (0x51980 takes the command in ecx). Name inferred, as that of
     * VacuumObject's function. */
    boost::weak_ptr<CharInfo> GetOwner() const;

    /* The target that the weapon or the barrier has found. Ring compares it with the targets of its
     * rings. */
    /* 0x14 */ boost::weak_ptr<Target> m_target;
    /* The vacuum weapon that sent the command. The type: the lock copy at 0x801DAEE0 hands its
     * result to the copy constructor and destructor at 0x801AA958 and 0x801AA998, which are
     * shared_ptr<Weapon::WeaponVacuumBase>'s: the functions at 0x801AA8EC and 0x801AA9E8 copy and
     * destroy with them the result of the dynamic_pointer_cast at 0x801ABD08, whose target type
     * record (0x805E8398) is Weapon::WeaponVacuumBase's. */
    /* 0x1C */ boost::weak_ptr<Weapon::WeaponVacuumBase> m_weapon;
    /* The player whose magnet barrier sent the command. */
    /* 0x24 */ boost::weak_ptr<CharInfo> m_charInfo;
    /* The ammunition that the object costs the weapon: 1, or 0 when it is unlimited. */
    /* 0x2C */ s32 m_ammo;
};
CHECK_SIZEOF(VacuumCommand, 0x30);

/* A button for the vehicle that a player drives. Player::Control::UserInput sends it to the player,
 * whose behaviour DriveVehicle passes it on to the vehicle. The attack button only becomes a
 * command while the player has the ability UseVehicleWeapon. */
class ControlVehicleCommand : public CharCommand {
  public:
    /* An enumeration in the original too: the value is a word in the GameCube releases (USA
     * (GUPE8P) 0x801DAD54) and a single byte in the PS2 release (SLUS-21261, 0x2C5E34), as the
     * enumerations of the two compilers are. */
    enum Control {
        CONTROL_GET_OFF = 1, /* the player gets off; nothing sends it */
        CONTROL_JUMP_PRESSED = 2,
        CONTROL_JUMP_RELEASED = 3,
        CONTROL_ACTION_PRESSED = 4,
        CONTROL_ACTION_RELEASED = 5, /* no vehicle handles it */
        CONTROL_ATTACK_PRESSED = 6,
        CONTROL_ATTACK_RELEASED = 7
    };

    ControlVehicleCommand(Control control, int priority); /* 0x801DADB4 */
    virtual std::string GetDescription() const;           /* 0x801DAD4C */
    virtual const char *GetName() const;                  /* 0x801DAD40 */

    /* 0x14 */ Control m_control;
};
CHECK_SIZEOF(ControlVehicleCommand, 0x18);

/* sender attacks the receiver, or aims at it. Boss Sonic answers a homing attack with a counter
 * attack and dodges a shot, and a Shadow Android jumps at the sender of a homing attack. Devil Doom
 * opens the wing on its target's side, whatever the kind is, unless the target is in front of it or
 * behind it. */
class AnnounceAttackCommand : public CharCommand {
  public:
    /* An enumeration in the original too: the value is a word in the GameCube releases (USA
     * (GUPE8P) 0x801DAC1C) and a single byte in the PS2 release (SLUS-21261, 0x2C5A7C), as the
     * enumerations of the two compilers are. */
    enum Kind {
        KIND_HOMING_ATTACK = 0, /* a player starts a homing attack */
        KIND_LOCKON_START = 1,  /* a lock-on mark appears; without a sender */
        KIND_LOCKON_END = 2,    /* the mark goes; without a sender */
        KIND_HOMING_BULLET = 3, /* a homing bullet has been fired */
        KIND_GUN = 4            /* a player fires a gun */
    };

    AnnounceAttackCommand(const boost::weak_ptr<CharInfo> &sender, Kind kind,
                          int priority); /* 0x801DACE4 */
    virtual ~AnnounceAttackCommand();
    virtual std::string GetDescription() const; /* 0x801DABAC */
    virtual const char *GetName() const;        /* 0x801DABA0 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
    /* 0x1C */ Kind m_kind;
};
CHECK_SIZEOF(AnnounceAttackCommand, 0x20);

/* StageCameraPostProcess sends the camera index, enable flag and alpha (field names inferred).
 * Player::Executer uses the index and alpha. EnemyBaseAI uses the index and enable flag.
 * FootingBreak sets or resets opacity according to the flag. FootingRoll tests alpha < 1.0f. */
class SetTransparentCommand : public CharCommand {
  public:
    /* 0x801DAB3C */
    /* Matching workaround: MWCC sees const on cameraIndex at the call site. Without it,
     * StageCameraPostProcess::Update loses the index copy before its final hit loop.
     * The parameter is still passed by value. Revisit if the original declaration is found. */
    SetTransparentCommand(bool enable, float alpha, const int cameraIndex);
    virtual std::string GetDescription() const; /* 0x801DAAB8 */
    virtual const char *GetName() const;        /* 0x801DAAAC */

    /* 0x14 */ u8 m_enable;
    /* 0x18 */ float m_alpha;
    /* 0x1C */ int m_cameraIndex;
};
CHECK_SIZEOF(SetTransparentCommand, 0x20);

/* Gives a character another light. LightColliMasterTask sends it when the light that the LIGHT_COLI
 * gadgets around the character choose, or its default light outside them, is not the present one.
 * Player::Executer passes the number to PlayerMotion::SetLight. */
class SetLightCommand : public CharCommand {
  public:
    SetLightCommand(int lightNum);       /* 0x801DAA60 */
    virtual const char *GetName() const; /* 0x801DAA54 */

    /* 0x14 */ int m_lightNum;
};
CHECK_SIZEOF(SetLightCommand, 0x18);

/* A SetGenerator has made the receiver, a set object. The position and the rotation are those of
 * the object's set data; no receiver reads them. An enemy then waits half a second, invisible.
 *
 * The rotation is taken by non-const reference: the constructor loads each of its floats only after
 * storing the previous one (0x801DAA24-0x801DAA3C), and this compiler orders the loads after the
 * stores only when the source of the copy is not const (with a const reference it loads the second
 * float before the first store). SetGenerator passes two locals that it has just filled in. */
class GenerateCommand : public CharCommand {
  public:
    GenerateCommand(const Vector3 &position, Angle3 &rotation); /* 0x801DA9E4 */
    virtual const char *GetName() const;                        /* 0x801DA9D8 */

    /* 0x14 */ Vector3 m_position;
    /* 0x20 */ Angle3 m_rotation;
};
CHECK_SIZEOF_GC(GenerateCommand, 0x2C);
CHECK_SIZEOF_PS2(GenerateCommand, 0x40);

/* sender, a cage (CAGE or CAPTURE_CAGE), holds the receiver from now on. An ItemBox, a Spring and a
 * SpringPanel then cannot be targeted, a CityBombBig cannot be damaged, and an enemy that has just
 * been made waits. No receiver reads the sender. */
class BindCommand : public CharCommand {
  public:
    BindCommand(const boost::weak_ptr<CharInfo> &sender); /* 0x801DA984 */
    virtual const char *GetName() const;                  /* 0x801DA97C */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
};
CHECK_SIZEOF(BindCommand, 0x1C);

/* sender, a cage, lets the receiver go again (see BindCommand). No receiver reads the sender. */
class ReleaseCommand : public CharCommand {
  public:
    ReleaseCommand(const boost::weak_ptr<CharInfo> &sender); /* 0x801DA928 */
    virtual const char *GetName() const;                     /* 0x801DA920 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
};
CHECK_SIZEOF(ReleaseCommand, 0x1C);

/* Adds to the scores of a player and to the two gauges. AddScore (ScoreData.h) sends it with
 * the numbers of a row of common/ScoreData.bin. TurnOver::TurnOverTask passes the one that it gets
 * on to the player who turns it over. */
class ScoreCommand : public CharCommand {
  public:
    ScoreCommand(int darkScore, int normalScore, int heroScore, int darkGauge,
                 int heroGauge);         /* 0x801DA8B4 */
    virtual const char *GetName() const; /* 0x801DA8AC */

    /* 0x14 */ int m_darkScore;
    /* 0x18 */ int m_normalScore;
    /* 0x1C */ int m_heroScore;
    /* 0x20 */ int m_darkGauge;
    /* 0x24 */ int m_heroGauge;
};
CHECK_SIZEOF(ScoreCommand, 0x28);

/* The first command that LongSpring and Spring send to a character that they launch. Nothing
 * handles it. */
class SpringCommand : public CharCommand {
  public:
    SpringCommand(); /* 0x801DA868 */
    virtual ~SpringCommand();
    virtual const char *GetName() const; /* 0x801DA804 */
};
CHECK_SIZEOF(SpringCommand, 0x14);

#endif
