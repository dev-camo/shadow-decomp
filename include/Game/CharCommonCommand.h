#ifndef GAME_CHARCOMMONCOMMAND_H
#define GAME_CHARCOMMONCOMMAND_H

#include "Game/CharCommand.h"
#include "Game/Geometry.h"
#include "Game/RotateOrder.h"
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
 * Game/PlayerCommand.h, those for NPCs in Game/NpcCommand.h.
 *
 * Each class declares the overrides of CharCommand's virtual functions that its original vtable
 * holds, with the address of the override in USA (GUPE8P) in a comment. The overrides, the vtables
 * and the constructors are in Game/CharCommonCommand.cpp, except SetAngleCommand's constructor
 * (0x800B81F8, in Game/PlayerUtility.cpp) and those that are defined in their classes here. The
 * original has one copy of each of those, after the first function in the link that constructs the
 * command, where an inline function's out-of-line copy goes. None is expanded at its uses, because
 * each calls the inline constructor of the base class. The destructors are implicit, except
 * SpringCommand's and AnnounceAttackCommand's.
 *
 * The names of the parameters and members are inferred from the constructors and the receivers. The
 * priority is 4 in most calls (0 and 2 also occur). */

/* The command with the id 1. Its constructor (0x801DBE84) passes 1 and the priority to the base
 * constructor and copies the vector to 0x14. The vector is taken by const reference (inferred):
 * two of the 14 callers build it into an argument temporary after the allocation (0x8018CEFC and
 * 0x80294B94), as a reference bound to a by-value expression would. The Coaster gadget scales the
 * roll of its ride by the length of the vector and its direction. */
class AccelerateInputCommand : public CharCommand {
  public:
    AccelerateInputCommand(const Vector3 &vector, int priority);
    virtual std::string fn_801D9CB0() const; /* 0x801DBE10 */
    virtual const char *fn_801D9CA8() const; /* 0x801DBE04 */

    /* 0x14 */ Vector3 m_vector;
};
CHECK_SIZEOF(AccelerateInputCommand, 0x20);

/* Moves the character info to a position. The position is taken by const reference (inferred):
 * Player::Control::Bukuu's Update builds it into an argument temporary after the allocation
 * (Vector3::Sum at 0x8009E4D0 in USA (GUPE8P)), as a reference bound to a by-value expression
 * would. */
class SetPositionCommand : public CharCommand {
  public:
    SetPositionCommand(const Vector3 &position, int priority)
        : CharCommand(2, priority), m_position(position) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x801DBD84 */
    virtual std::string fn_801D9CB0() const;                      /* 0x801DBD10 */
    virtual const char *fn_801D9CA8() const;                      /* 0x801DBD04 */

    /* 0x14 */ Vector3 m_position;
};
CHECK_SIZEOF(SetPositionCommand, 0x20);

/* Sets the rotation of the character info (inferred from the name): the constructor at 0x800B81F8
 * passes 3 as the command id and its last argument to the base constructor, copies the vector to
 * 0x14 and stores order at 0x20. The vector is taken by const reference (inferred): the Spring
 * gadget builds it into an argument temporary after the allocation, from ForwardUpToRotationZXY's
 * result. The DashPanel and DashRing gadgets pass the angles that ForwardUpToRotation returns for
 * ROTATE_ORDER_ZXY and that order, which the Spring gadget passes as well. */
class SetAngleCommand : public CharCommand {
  public:
    SetAngleCommand(const Angle3 &angles, RotateOrder order, int priority);
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x801DBBFC */
    virtual std::string fn_801D9CB0() const;                      /* 0x801DBB70 */
    virtual const char *fn_801D9CA8() const;                      /* 0x801DBB64 */

    /* 0x14 */ Angle3 m_angles;
    /* 0x20 */ RotateOrder m_order;
};
CHECK_SIZEOF(SetAngleCommand, 0x24);

/* Clears the velocity of the character info. */
class ClrVelocityCommand : public CharCommand {
  public:
    ClrVelocityCommand(int priority) : CharCommand(4, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x801DBAE4 */
    virtual const char *fn_801D9CA8() const;                      /* 0x801DBAD8 */
};
CHECK_SIZEOF(ClrVelocityCommand, 0x14);

/* Sets the velocity of the character info. The constructor is defined in the class: its only copy
 * (0x800DE6B4) is emitted after TornadoTowing::Launch (Tornado.cpp), the first function in the
 * link to construct one, and the gadgets that come later call that copy. It is not expanded at its
 * uses because its body calls the vector's inline copy constructor. */
class SetVelocityCommand : public CharCommand {
  public:
    SetVelocityCommand(const Vector3 *velocity, int priority)
        : CharCommand(5, priority), m_velocity(*velocity) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x801DBA50 */
    virtual std::string fn_801D9CB0() const;                      /* 0x801DB9DC */
    virtual const char *fn_801D9CA8() const;                      /* 0x801DB9D0 */

    /* 0x14 */ Vector3 m_velocity;
};
CHECK_SIZEOF(SetVelocityCommand, 0x20);

/* Accelerates the character info (the constructor passes 6 as the command id and copies the vector
 * to 0x14). The constructor is defined in the class: its only copy (0x8006E354) is among the
 * out-of-line copies that follow NpcSonicType::RunWithPlayer, the first of its twelve callers in
 * the link. The ElecFan gadget sends the command to push the character info it blows. The vector is
 * taken by const reference (inferred): where ElecFan scales a vector for it, the original builds
 * the scaled vector into an argument temporary after the allocation, as a reference bound to a
 * by-value expression would. */
class AccelerateCommand : public CharCommand {
  public:
    AccelerateCommand(const Vector3 &acceleration, int priority)
        : CharCommand(6, priority), m_acceleration(acceleration) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x801DB948 */
    virtual std::string fn_801D9CB0() const;                      /* 0x801DB8D4 */
    virtual const char *fn_801D9CA8() const;                      /* 0x801DB8C8 */

    /* 0x14 */ Vector3 m_acceleration;
};
CHECK_SIZEOF(AccelerateCommand, 0x20);

/* DamageCommand (class name from the RTTI of its vtable at 0x8053D44C, with CharCommand as its only
 * base); its constructors, its overrides and its vtable are defined in Game/CharCommonCommand.cpp.
 * The constructor at 0x801DB864 passes 7 as the command id and the priority to the base
 * constructor, stores the float at 0x14 and copy-constructs g_zeroVector at 0x18. The float arrives
 * in f1, so the bytes do not show where it stands in the parameter list (order inferred). The
 * WEIGHT gadget sends it with 1.0f and 4 to the characters it catches (meanings inferred from that
 * use and the class name). */
class DamageCommand : public CharCommand {
  public:
    DamageCommand(float arg0, int priority);
    /* The constructor at 0x801DB804 does the same, but copy-constructs vector at 0x18 instead of
     * the zero vector. The GunLift vehicle sends it with 1.0f, (0, 1, 0) and 4. The order of the
     * float and the other parameters and the reference spelling are inferred. */
    DamageCommand(float arg0, const Vector3 &vector, int priority);
    virtual const char *fn_801D9CA8() const; /* 0x801DB7FC */

    /* 0x14 */ float field_0x14;
    /* 0x18 */ Vector3 field_0x18;
};
CHECK_SIZEOF(DamageCommand, 0x24);

/* The command with the id 8. Its constructor only passes 8 and its argument to the base
 * constructor and sets the vtable; the objects are 0x14 bytes. The constructor is defined in the
 * class: its only copy (0x8009EE8C) follows the function of the Player::Controller file that
 * sends it to the player (0x8009EDB0), the first in the link to construct one. The PARK_BALLOON
 * balloons send it, with 4, to their generator's character info when they burst, and the
 * generator counts the commands with this id. */
class DeadCommand : public CharCommand {
  public:
    DeadCommand(int priority) : CharCommand(8, priority) {}
    virtual const char *fn_801D9CA8() const; /* 0x801DB7F4 */
};
CHECK_SIZEOF(DeadCommand, 0x14);

/* SwitchCommand (class name from the RTTI of its vtable at 0x8053D404, with CharCommand as its only
 * base); its overrides and its vtable are defined in Game/CharCommonCommand.cpp. The constructor
 * passes 9 and 4 to the base constructor and stores its argument at 0x14. It is defined in the
 * class: its only copy (0x80257C94) follows SetRailSwitch::OnDamage, its only caller. The RAIL
 * SWITCH gadget allocates one with its "route" parameter and passes it to a character info (a null
 * pointer when the allocation fails); EscapePlaneController::Controller::OnCommand (and the command
 * handlers in BKTankController.cpp and EggBalloonController.cpp) use m_route as an index into their
 * route tables under the conditions given in Game/UnkRailRoute_8054B8E0.h (the member name is
 * inferred from these uses). */
class SwitchCommand : public CharCommand {
  public:
    SwitchCommand(s32 route) : CharCommand(9, 4), m_route(route) {}
    virtual std::string fn_801D9CB0() const; /* 0x801DB780 */
    virtual const char *fn_801D9CA8() const; /* 0x801DB7EC */

    /* 0x14 */ s32 m_route;
};
CHECK_SIZEOF(SwitchCommand, 0x18);

/* The command with the id 10. Its constructor (0x801DB71C) passes 10 and 4 to the base constructor,
 * copies a weak pointer to a character info to 0x14 and a vector to 0x1C. The player's wall hang
 * behaviour (0x80091F58) sends it with a weak pointer that fn_800920CC builds from its player's
 * m_self; the BreakWall gadget breaks when it receives it once cracked and keeps that character
 * info. The vector is not read there. */
class WallJumpCommand : public CharCommand {
  public:
    /* The const references are inferred. */
    WallJumpCommand(const boost::weak_ptr<CharInfo> &arg0, const Vector3 &arg1);
    virtual std::string fn_801D9CB0() const; /* 0x801DB6A8 */
    virtual const char *fn_801D9CA8() const; /* 0x801DB69C */

    /* 0x14 */ boost::weak_ptr<CharInfo> field_0x14;
    /* 0x1C */ Vector3 field_0x1C;
};
CHECK_SIZEOF(WallJumpCommand, 0x28);

/* RideCommand (class name from RTTI, with CharCommand as its only base). Its constructor
 * (0x801DB638) passes id 11 and 4 to the base constructor, copies rider to 0x14 and
 * copy-constructs the vector at 0x1C. The ELEC_BAR gadget's bars keep the character info at 0x14
 * of the last one they receive as their rider (meanings inferred from that use). Passing rider by
 * const reference is inferred. */
class RideCommand : public CharCommand {
  public:
    /* vector must not be null: the constructor passes it to Vector3's copy constructor
     * without a check (0x801DB680). */
    RideCommand(const boost::weak_ptr<CharInfo> &rider, const Vector3 *vector);
    virtual std::string fn_801D9CB0() const; /* 0x801DB5C4 */
    virtual const char *fn_801D9CA8() const; /* 0x801DB5BC */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_rider;
    /* 0x1C */ Vector3 field_0x1C;
};
CHECK_SIZEOF(RideCommand, 0x28);

/* LeaveCommand (class name from RTTI, with CharCommand as its only base): the command with the id
 * 0xC. Its constructor (0x801DB558) passes 0xC and 4 to the base constructor, copies a weak pointer
 * to a character info to 0x14 and a vector to 0x1C. The const references are inferred. */
class LeaveCommand : public CharCommand {
  public:
    LeaveCommand(const boost::weak_ptr<CharInfo> &arg0, const Vector3 &arg1);
    virtual std::string fn_801D9CB0() const; /* 0x801DB4E4 */
    virtual const char *fn_801D9CA8() const; /* 0x801DB4DC */

    /* 0x14 */ boost::weak_ptr<CharInfo> field_0x14;
    /* 0x1C */ Vector3 field_0x1C;
};
CHECK_SIZEOF(LeaveCommand, 0x28);

/* The command with the id 0xD: its constructors (0x801DB41C and 0x801DB480) pass 0xD and 4 to the
 * base constructor and copy a weak pointer to a character info to 0x14; the first copies its
 * second argument to the weak pointer at 0x1C, the second leaves that one empty. The creators
 * allocate 0x24 bytes. The SET_WEAPON gadget's weapon hands itself to that character info (name
 * inferred: the character that uses the target). */
class UseCommand : public CharCommand {
  public:
    /* The second constructor (0x801DB480; the const reference is inferred). The ROCKET gadget's
     * rocket sends it to its base's character info with its own character info as user. */
    UseCommand(const boost::weak_ptr<CharInfo> &user);
    /* The first constructor (0x801DB41C; the const references are inferred). */
    UseCommand(const boost::weak_ptr<CharInfo> &user, const boost::weak_ptr<Target> &target);
    virtual const char *fn_801D9CA8() const; /* 0x801DB414 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_user;
    /* The RING gadget locks it with the lock at 0x80057778, whose shared pointers are Target
     * pointers (it constructs them with Target's shared_ptr constructors), and compares the result
     * with its rings' targets. */
    /* 0x1C */ boost::weak_ptr<Target> field_0x1C;
};
CHECK_SIZEOF(UseCommand, 0x24);

/* ReadyCommand (class name from the RTTI of its vtable at 0x8053D350, with CharCommand as its
 * only base). Its constructor (0x801DB3C0) passes id 0xE and 4 to the base constructor and copies
 * a weak pointer to a character info to 0x14; the objects are 0x1C bytes. The ROCKET gadget's
 * rocket sends it to its base's character info, with its own character info, when its flight
 * ends (a base in its launched state then builds the next rocket; meaning of the name inferred
 * from that use). The const reference is inferred. */
class ReadyCommand : public CharCommand {
  public:
    ReadyCommand(const boost::weak_ptr<CharInfo> &sender);
    virtual const char *fn_801D9CA8() const; /* 0x801DB3B8 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
};
CHECK_SIZEOF(ReadyCommand, 0x1C);

/* CancelCommand (class name from RTTI, with CharCommand as its only base): the command with the id
 * 0xF. Its constructor (0x801DB364) passes 0xF and 4 to the base constructor and copies a weak
 * pointer to a character info to 0x14. The const reference is inferred. */
class CancelCommand : public CharCommand {
  public:
    CancelCommand(const boost::weak_ptr<CharInfo> &arg0);
    virtual const char *fn_801D9CA8() const; /* 0x801DB35C */

    /* 0x14 */ boost::weak_ptr<CharInfo> field_0x14;
};
CHECK_SIZEOF(CancelCommand, 0x1C);

/* RecoverCommand (class name from the RTTI of its vtable at 0x8053D308, with CharCommand as its
 * only base). Its constructor (0x801DB2F8) passes 0x10 and 4 to the base constructor, copies a
 * weak pointer to a character info to 0x14 and stores amount at 0x1C; the HEALING_UNIT gadget's
 * blast allocates 0x20 bytes for it. The parameter names and the const reference are inferred. */
class RecoverCommand : public CharCommand {
  public:
    RecoverCommand(const boost::weak_ptr<CharInfo> &sender, float amount);
    virtual const char *fn_801D9CA8() const; /* 0x801DB2F0 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
    /* 0x1C */ float m_amount;
};
CHECK_SIZEOF(RecoverCommand, 0x20);

/* PickupCommand (class name from the RTTI of its vtable at 0x8053D2E4, with CharCommand as its only
 * base): the command with the id 0x11. Its constructor (0x801DB26C) passes 0x11 and 4 to the base
 * constructor, copies a vector to 0x14, stores a float at 0x20, copies a weak pointer to a
 * character info to 0x24 and a second vector to 0x2C. The HEALING_UNIT gadget's unit keeps the
 * weak pointer as the character that picked it up (role inferred). */
class PickupCommand : public CharCommand {
  public:
    /* The float arrives in f1, so its place among the parameters is inferred, and so are the
     * const references. */
    PickupCommand(const boost::weak_ptr<CharInfo> &picker, const Vector3 &arg1, float arg2,
                  const Vector3 &arg3);
    virtual const char *fn_801D9CA8() const; /* 0x801DB264 */

    /* 0x14 */ Vector3 field_0x14;
    /* 0x20 */ float field_0x20;
    /* 0x24 */ boost::weak_ptr<CharInfo> m_picker;
    /* 0x2C */ Vector3 field_0x2C;
};
CHECK_SIZEOF(PickupCommand, 0x38);

/* CastCommand (class name from the RTTI of its vtable at 0x8053D2C0, with CharCommand as its only
 * base): the command with the id 0x12. Its constructor (0x801DB200) passes 0x12 and 4 to the base
 * constructor and copies a weak pointer to a character info to 0x14 and a vector to 0x1C. */
class CastCommand : public CharCommand {
  public:
    /* The const references are inferred. */
    CastCommand(const boost::weak_ptr<CharInfo> &arg0, const Vector3 &arg1);
    virtual const char *fn_801D9CA8() const; /* 0x801DB1F8 */

    /* 0x14 */ boost::weak_ptr<CharInfo> field_0x14;
    /* 0x1C */ Vector3 field_0x1C;
};
CHECK_SIZEOF(CastCommand, 0x28);

/* ThrowCommand (class name from the RTTI of its vtable at 0x8053D29C, with CharCommand as its only
 * base): the command with the id 0x13. Its constructor (0x801DB194) passes 0x13 and 4 to the base
 * constructor and copies a weak pointer to a character info to 0x14 and a vector to 0x1C. */
class ThrowCommand : public CharCommand {
  public:
    /* The const references are inferred. */
    ThrowCommand(const boost::weak_ptr<CharInfo> &arg0, const Vector3 &arg1);
    virtual const char *fn_801D9CA8() const; /* 0x801DB18C */

    /* 0x14 */ boost::weak_ptr<CharInfo> field_0x14;
    /* 0x1C */ Vector3 field_0x1C;
};
CHECK_SIZEOF(ThrowCommand, 0x28);

/* VacuumCommand (class name from RTTI, with CharCommand as its only base): the command with the id
 * 0x14. Its constructor (0x801DB0D8) passes 0x14 and 4 to the base constructor, copies its first
 * two arguments to the weak pointers at 0x14 and 0x1C, default-constructs the weak pointer at 0x24
 * and stores ammo at 0x2C; the creators allocate 0x30 bytes. The other constructor (0x801DB004,
 * which fn_8034085C calls at 0x80340984) also copies a weak pointer to 0x14, but leaves the weak
 * pointer at 0x1C empty, copies a weak pointer to a character info to 0x24 and stores 1 at 0x2C.
 * The ITEM_BOX gadget and VacuumObject's constructor (0x80238424), which reads the members at 0x1C,
 * 0x24 and 0x2C, take it; the RING gadget locks the weak pointer at 0x14 and collects the first of
 * its rings with bit 1 set whose target equals the locked pointer. */
class VacuumCommand : public CharCommand {
  public:
    /* The constructor at 0x801DB0D8 (the const references are inferred). */
    VacuumCommand(const boost::weak_ptr<Target> &target,
                  const boost::weak_ptr<Weapon::WeaponVacuumBase> &weapon, s32 ammo);
    /* The constructor at 0x801DB004 (the const references are inferred). */
    VacuumCommand(const boost::weak_ptr<Target> &target, const boost::weak_ptr<CharInfo> &arg1);
    virtual const char *fn_801D9CA8() const; /* 0x801DAFFC */

    /* Copied with 0x8005FDB4, which copies UseCommand's field_0x1C. Holds a Target: it is locked
     * with the lock at 0x80057778 (see UseCommand::field_0x1C). Name inferred: the target being
     * vacuumed. */
    /* 0x14 */ boost::weak_ptr<Target> m_target;
    /* The vacuum weapon that sent the command. fn_801DADFC locks it and passes the object to
     * Weapon::WeaponBase::GetOwner (the member name and GetOwner's are inferred). The type: the
     * lock copy at 0x801DAEE0 hands its result to the copy constructor and destructor at
     * 0x801AA958 and 0x801AA998, which are shared_ptr<Weapon::WeaponVacuumBase>'s: the functions
     * at 0x801AA8EC and 0x801AA9E8 copy and destroy with them the result of the
     * dynamic_pointer_cast at 0x801ABD08, whose target type record (0x805E8398) is
     * Weapon::WeaponVacuumBase's. */
    /* 0x1C */ boost::weak_ptr<Weapon::WeaponVacuumBase> m_weapon;
    /* 0x24 */ boost::weak_ptr<CharInfo> field_0x24;
    /* The ammunition that the object costs the weapon: 1, or 0 when it is unlimited (name
     * inferred). */
    /* 0x2C */ s32 m_ammo;
};
CHECK_SIZEOF(VacuumCommand, 0x30);

/* When the command's m_weapon has not expired, locks it and returns what
 * Weapon::WeaponBase::GetOwner returns for the weapon; otherwise a copy of field_0x24 when that has
 * not expired, or an empty weak pointer (behaviour from its body, 0x801DADFC).
 * Requirements (unchecked): command must not be null, since the addresses of its m_weapon and
 * field_0x24 go to the expiry checks without a check (0x801DAE18 and 0x801DAE50). When m_weapon
 * has not expired, the locked pointer must not be null: it is passed to GetOwner without a check
 * (0x801DAE38), which reads the weapon's owner through it. */
extern "C" boost::weak_ptr<CharInfo> fn_801DADFC(const VacuumCommand *command);

/* ControlVehicleCommand (class name from the RTTI of its vtable at 0x8053D254, with CharCommand as
 * its only base); its constructor, its overrides and its vtable are defined in
 * Game/CharCommonCommand.cpp. The constructor (0x801DADB4) passes 0x15 as the command id and its
 * second argument to the base constructor and stores its first argument at 0x14. The GunLift
 * vehicle's command handler switches on that word and acts on the values 1, 2, 3, 4, 6 and 7. */
class ControlVehicleCommand : public CharCommand {
  public:
    ControlVehicleCommand(int control, int priority);
    virtual std::string fn_801D9CB0() const; /* 0x801DAD4C */
    virtual const char *fn_801D9CA8() const; /* 0x801DAD40 */

    /* 0x14 */ int m_control;
};
CHECK_SIZEOF(ControlVehicleCommand, 0x18);

/* AnnounceAttackCommand (class name from RTTI, with CharCommand as its only base): the command
 * with the id 0x16. Its constructor (0x801DACE4) passes 0x16 and its last argument to the base
 * constructor, copies a weak pointer to a character info to 0x14 and stores a word at 0x1C. Its
 * description prints the word and the name of that character info (" %4d from %s"), so the
 * member name is inferred from that format. The const reference is inferred. */
class AnnounceAttackCommand : public CharCommand {
  public:
    AnnounceAttackCommand(const boost::weak_ptr<CharInfo> &sender, int arg1, int priority);
    virtual ~AnnounceAttackCommand();
    virtual std::string fn_801D9CB0() const; /* 0x801DABAC */
    virtual const char *fn_801D9CA8() const; /* 0x801DABA0 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
    /* 0x1C */ int field_0x1C;
};
CHECK_SIZEOF(AnnounceAttackCommand, 0x20);

/* StageCameraPostProcess sends the camera index, enable flag and alpha (field names inferred).
 * Player::Executer uses the index and alpha. EnemyBaseAI uses the index and enable flag.
 * FootingBreak sets or resets opacity according to the flag. FootingRoll tests alpha < 1.0f. */
class SetTransparentCommand : public CharCommand {
  public:
    /* 0x801DAB3C: passes 0x17 and 4 to CharCommand and stores enable, alpha, and cameraIndex. */
    /* Matching workaround: MWCC sees const on cameraIndex at the call site. Without it,
     * StageCameraPostProcess::Update loses the index copy before its final hit loop.
     * The parameter is still passed by value. Revisit if the original declaration is found. */
    SetTransparentCommand(bool enable, float alpha, const int cameraIndex);
    virtual std::string fn_801D9CB0() const; /* 0x801DAAB8 */
    virtual const char *fn_801D9CA8() const; /* 0x801DAAAC */

    /* 0x14 */ u8 m_enable;
    /* 0x18 */ float m_alpha;
    /* 0x1C */ int m_cameraIndex;
};
CHECK_SIZEOF(SetTransparentCommand, 0x20);

/* SetLightCommand (class name from the RTTI of its vtable at 0x8053D1E8, with CharCommand as its
 * only base); its constructor, its overrides and its vtable are defined in
 * Game/CharCommonCommand.cpp. The constructor (0x801DAA60) passes 0x18 and 4 to the base
 * constructor and stores its argument at 0x14; the destructor (0x801DC064) frees 0x18 bytes.
 * Player::Executer's command handler passes that word to SetLight of the player's motion task. The
 * argument type is inferred. */
class SetLightCommand : public CharCommand {
  public:
    SetLightCommand(int arg0);
    virtual const char *fn_801D9CA8() const; /* 0x801DAA54 */

    /* 0x14 */ int field_0x14;
};
CHECK_SIZEOF(SetLightCommand, 0x18);

/* GenerateCommand (class name from RTTI, with CharCommand as its only base): the command with the
 * id 0x19. Its constructor (0x801DA9E4) passes 0x19 and 4 to the base constructor, copies a vector
 * to 0x14 and the three floats of a rotation to 0x20. The reference types are inferred. The
 * rotation is taken by non-const reference: the constructor loads each of its floats only after
 * storing the previous one (USA (GUPE8P) 0x801DAA24-0x801DAA3C), and this compiler orders the loads
 * after the stores only when the source of the copy is not const (with a const reference it loads
 * the second float before the first store). The only known caller (0x8027C984) passes two locals
 * that it has just filled in. */
class GenerateCommand : public CharCommand {
  public:
    GenerateCommand(const Vector3 &arg0, Angle3 &arg1);
    virtual const char *fn_801D9CA8() const; /* 0x801DA9D8 */

    /* 0x14 */ Vector3 field_0x14;
    /* 0x20 */ Angle3 field_0x20;
};
CHECK_SIZEOF(GenerateCommand, 0x2C);

/* BindCommand (class name from the RTTI of its vtable at 0x8053D1A0, with CharCommand as its only
 * base); its constructor, its overrides and its vtable are defined in Game/CharCommonCommand.cpp.
 * The constructor (0x801DA984) passes id 0x1A and 4 to the base constructor and copies a weak
 * pointer to a character info to 0x14; the CAGE gadget allocates 0x1C bytes and passes its own
 * character info. The const reference and the member name are inferred. */
class BindCommand : public CharCommand {
  public:
    BindCommand(const boost::weak_ptr<CharInfo> &sender);
    virtual const char *fn_801D9CA8() const; /* 0x801DA97C */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
};
CHECK_SIZEOF(BindCommand, 0x1C);

/* ReleaseCommand (class name from the RTTI of its vtable at 0x8053D17C, with CharCommand as its
 * only base); its constructor, its overrides and its vtable are defined in
 * Game/CharCommonCommand.cpp. The constructor (0x801DA928) passes id 0x1B and 4 to the base
 * constructor and copies a weak pointer to a character info to 0x14; the CAGE gadget allocates 0x1C
 * bytes and passes its own character info. The const reference and the member name are inferred. */
class ReleaseCommand : public CharCommand {
  public:
    ReleaseCommand(const boost::weak_ptr<CharInfo> &sender);
    virtual const char *fn_801D9CA8() const; /* 0x801DA920 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
};
CHECK_SIZEOF(ReleaseCommand, 0x1C);

/* ScoreCommand (class name from the RTTI of its vtable at 0x8053D158, with CharCommand as its only
 * base); its constructor, its overrides and its vtable are defined in Game/CharCommonCommand.cpp.
 * The constructor (0x801DA8B4) passes 28 (0x1C) and 4 to the base constructor and stores its five
 * arguments at 0x14 to 0x24 in order. AddScore (Game/ScoreData.h) sends it with the numbers of a
 * row of common/ScoreData.bin, and Player::Executer adds them to the player's three scores and two
 * gauges; the names of the members are inferred from that. The TurnOver gadget's command handler
 * passes a copy of each ScoreCommand it receives to the character info of the user it recorded from
 * a UseCommand (while that user is recorded and still exists). The argument types are inferred from
 * those 32-bit copies. */
class ScoreCommand : public CharCommand {
  public:
    ScoreCommand(int darkScore, int normalScore, int heroScore, int darkGauge, int heroGauge);
    virtual const char *fn_801D9CA8() const; /* 0x801DA8AC */

    /* 0x14 */ int m_darkScore;
    /* 0x18 */ int m_normalScore;
    /* 0x1C */ int m_heroScore;
    /* 0x20 */ int m_darkGauge;
    /* 0x24 */ int m_heroGauge;
};
CHECK_SIZEOF(ScoreCommand, 0x28);

/* The command with the id 0x1D. Its constructor (0x801DA868) takes no arguments and passes 0x1D and
 * 4 to the base constructor. The LongSpring and Spring gadgets send it first to a character they
 * launch. */
class SpringCommand : public CharCommand {
  public:
    SpringCommand();
    virtual ~SpringCommand();
    virtual const char *fn_801D9CA8() const; /* 0x801DA804 */
};
CHECK_SIZEOF(SpringCommand, 0x14);

#endif
