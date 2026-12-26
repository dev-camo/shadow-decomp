#ifndef GAME_PLAYERCOMMANDS_H
#define GAME_PLAYERCOMMANDS_H

#include "Game/CharCommand.h"
#include "Game/EnemyGroup.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerPath.h"
#include "Game/UnkModelCommand_804CD558.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class Target;
namespace Weapon {
class WeaponVacuumBase;
}

/* Commands that gadgets send to character infos (class names from RTTI, with CharCommand,
 * Player::PlayerCommand or Player::Npc::NpcCommand as their only base); WallJumpCommand is sent by
 * the player and received by gadgets. Each class declares the overrides of CharCommand's three
 * virtual functions that its original vtable holds, under CharCommand's placeholder names and with
 * the USA address of the override in a comment. The 29 classes with CharCommand as their base other
 * than Player::Npc::NpcCommand, from SpringCommand to AccelerateInputCommand, have their overrides,
 * their vtables and their constructors in Game/fn_801DA804.cpp, except SetAngleCommand's
 * constructor (0x800B81F8, elsewhere) and the constructors defined in their classes here: those of
 * SetPositionCommand, SetVelocityCommand, ClrVelocityCommand, AccelerateCommand, SwitchCommand and
 * DeadCommand. Their destructors are implicit, except SpringCommand's and AnnounceAttackCommand's.
 * The overrides of the other classes are defined elsewhere, and so are their constructors and
 * destructors, together with the vtables, except the constructors that are defined in their classes
 * here (see the classes): in Player, those of IgnoreInputCommand(int, float), TouchHangCommand,
 * AddWeaponCommand, GetItemCommand, CancelBehaviorCommand, StartExternalControlCommand (both),
 * SetMotionCommand, HomingJumpCommand, TouchLineCommand, InvincibleCommand and
 * EndExternalControlCommand. The original has one copy of each of those, after the first function
 * in the link that constructs the command, where an inline function's out-of-line copy goes; for
 * SetPositionCommand, ClrVelocityCommand, SetMotionCommand, the second StartExternalControlCommand
 * constructor and EndExternalControlCommand that is Player::Control::Bukuu's file, whose functions
 * are their lowest callers (the copies are at 0x8009E51C-0x8009E978 in USA (GUPE8P)).
 * EndExternalControlCommand's destructor is the implicit one (see the class). None is expanded at
 * its uses, because each calls the inline constructor of its base class (Game/CharCommand.h). The
 * argument meanings are inferred from the stores in the constructors. SetPositionCommand,
 * SetVelocityCommand and LaunchCommand pass their last argument to the base constructor as its
 * second argument, and ClrVelocityCommand its only argument; IgnoreInputCommand passes 0. Most
 * callers pass 4 there (0 and 2 also occur). */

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

/* Clears the velocity of the character info. */
class ClrVelocityCommand : public CharCommand {
  public:
    ClrVelocityCommand(int priority) : CharCommand(4, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x801DBAE4 */
    virtual const char *fn_801D9CA8() const;                      /* 0x801DBAD8 */
};
CHECK_SIZEOF(ClrVelocityCommand, 0x14);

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

/* The command with the id 0x17. Its constructor (0x801DAB3C) passes 0x17 and 4 to the base
 * constructor and stores a byte, a float and a word. The member names are inferred from the
 * FootingBreak gadget, which passes the float to its model's SetOpacity when the byte is set and
 * calls ResetOpacity otherwise; the word is not used there. The FootingRoll gadget makes the same
 * choice by testing whether the float is below 1 and reads neither the byte nor the word. */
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
    /* 0x1C */ int field_0x1C;
};
CHECK_SIZEOF(SetTransparentCommand, 0x20);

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

/* Sets the rotation of the character info (inferred from the name): the constructor at
 * 0x800B81F8 passes 3 as the command id and its last argument to the base constructor, copies the
 * vector to 0x14 and stores order at 0x20. The vector is taken by const reference (inferred): the
 * Spring gadget builds it into an argument temporary after the allocation, from fn_8040F364's
 * result. The DashPanel and DashRing gadgets pass the angles that fn_8040F5F4 returns for order 2,
 * and 2, and the Spring gadget passes 2 as well. */
class SetAngleCommand : public CharCommand {
  public:
    SetAngleCommand(const UnkRotation3 &angles, int order, int priority);
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x801DBBFC */
    virtual std::string fn_801D9CB0() const;                      /* 0x801DBB70 */
    virtual const char *fn_801D9CA8() const;                      /* 0x801DBB64 */

    /* 0x14 */ UnkRotation3 m_angles;
    /* 0x20 */ int m_order;
};
CHECK_SIZEOF(SetAngleCommand, 0x24);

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

/* VacuumCommand (class name from RTTI, with CharCommand as its only base): the command with the id
 * 0x14. Its constructor (0x801DB0D8) passes 0x14 and 4 to the base constructor, copies its first
 * two arguments to the weak pointers at 0x14 and 0x1C, default-constructs the weak pointer at 0x24
 * and stores its third argument at 0x2C; the creators allocate 0x30 bytes. The other constructor
 * (0x801DB004, which fn_8034085C calls at 0x80340984) also copies a weak pointer to 0x14, but
 * leaves the weak pointer at 0x1C empty, copies a weak pointer to a character info to 0x24 and
 * stores 1 at 0x2C. The ITEM_BOX gadget and VacuumObject's constructor (0x80238424), which reads
 * the members at 0x1C, 0x24 and 0x2C, take it; the RING gadget locks the weak pointer at 0x14 and
 * collects the first of its rings with bit 1 set whose target equals the locked pointer. */
class VacuumCommand : public CharCommand {
  public:
    /* The constructor at 0x801DB0D8 (the const references are inferred). */
    VacuumCommand(const boost::weak_ptr<Target> &target,
                  const boost::weak_ptr<Weapon::WeaponVacuumBase> &weapon, s32 arg2);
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
    /* 0x2C */ s32 field_0x2C;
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

namespace Player {

/* Makes the player ignore input for a time (the first member holds the time; the gadgets that
 * send it pass a time in seconds). The constructor that takes the time sets the word at 0x18 to 0
 * and stores its integer at 0x1C; it is defined in the class: its only copy (0x800DE704) follows
 * TornadoTowing::Launch (Tornado.cpp), the first of its nine callers in the link. */
class IgnoreInputCommand : public PlayerCommand {
  public:
    IgnoreInputCommand(int arg0, float seconds)
        : PlayerCommand(0x127, 0), m_seconds(seconds), field_0x18(0), m_arg0(arg0) {}
    /* The second constructor (USA (GUPE8P) 0x800774C4, kept copy in PlayerActingInput.cpp) stores
     * field18Value into field_0x18 (0x18) and arg0Value into m_arg0 (0x1C), leaving m_seconds
     * unset (callers pass 1 to 3 and 0 or 1; meanings unknown; m_seconds is only used when
     * field_0x18 == 0). */
    IgnoreInputCommand(int field18Value, int arg0Value)
        : PlayerCommand(0x127, 0), field_0x18(field18Value), m_arg0(arg0Value) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A77C */

    /* 0x14 */ float m_seconds;
    /* 0x18 */ u32 field_0x18;
    /* 0x1C */ int m_arg0;
};
CHECK_SIZEOF(IgnoreInputCommand, 0x20);

/* Launches the player (the first argument is stored at 0x14; its meaning is unknown). */
class LaunchCommand : public PlayerCommand {
  public:
    LaunchCommand(int arg0, int priority);
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009ADD8 */

    /* 0x14 */ int m_arg0;
};
CHECK_SIZEOF(LaunchCommand, 0x18);

/* The constructor at 0x8009AD8C passes 0x122 as the command id and stores arg0 at 0x14, widened
 * to a word. The ElecFan gadget sends it with true when it starts to blow a character info and
 * with false when it lets go of it (meaning inferred from that use). */
class StreamCommand : public PlayerCommand {
  public:
    StreamCommand(bool arg0, int priority);
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009ACD8 */

    /* 0x14 */ int m_arg0;
};
CHECK_SIZEOF(StreamCommand, 0x18);

/* The command with the id 0x112 (class name from the RTTI of its vtable). A gadget on which the
 * player can hang sends it when the player touches it, and some send it again in each update: the
 * player hangs on target, with its hands at *position and with the rotation *angles (see
 * Behavior::SomethingHang, from which the names of the members and flags are inferred). Both belong
 * to the gadget and must exist as long as the player hangs on it (unchecked).
 *
 * The constructor is defined in the class: its only copy (0x80115B70) is emitted after the ROCKET
 * gadget's collision callback, the last function in that file to construct one; the Coaster and
 * UD_REEL gadgets, which come later in the link, call that copy. Passing target by value is
 * inferred: the constructor only copies it and the caller destroys the temporary, which a const
 * reference would also produce. */
class TouchHangCommand : public PlayerCommand {
  public:
    enum HangFlag {
        HANG_CAN_JUMP = 0x1,
        HANG_CAN_USE_WEAPON = 0x2,
        HANG_NO_LET_GO = 0x4 /* the action button does not let the player go */
    };

    TouchHangCommand(boost::weak_ptr<CharInfo> target, const Vector3 *position,
                     const UnkRotation3 *angles, int hangFlags, int priority)
        : PlayerCommand(0x112, priority), m_target(target), m_position(position), m_angles(angles),
          m_hangFlags(hangFlags) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009BD80 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_target;
    /* 0x1C */ const Vector3 *m_position;
    /* 0x20 */ const UnkRotation3 *m_angles;
    /* 0x24 */ int m_hangFlags; /* HangFlag */
};
CHECK_SIZEOF(TouchHangCommand, 0x28);

/* The command that the SET_WEAPON gadget sends to the character that takes its weapon (id 0x11A).
 * The constructor passes 0x11A and the priority to the base constructor and stores the weapon kind
 * and arg1 (the weapon item's word at 0xC, meaning unknown). It is defined in the class: its only
 * copy (0x8011F478) follows Arms::OnCommand in the SET_WEAPON gadget's file, its only caller. The
 * destructor and the vtable are elsewhere. */
class AddWeaponCommand : public PlayerCommand {
  public:
    AddWeaponCommand(int weaponKind, int arg1, int priority)
        : PlayerCommand(0x11A, priority), m_weaponKind(weaponKind), field_0x18(arg1) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B70C */

    /* 0x14 */ int m_weaponKind;
    /* 0x18 */ int field_0x18;
};
CHECK_SIZEOF(AddWeaponCommand, 0x1C);

/* Gives an item to the player (id 0x11B; class name from RTTI; member names m_item and m_count
 * inferred from callers and fn_8009B4CC, which switches on m_item for values 0 to 9 when the
 * resolved player entry exists). The constructor passes 0x11B and the priority to the base
 * constructor, stores item and count at 0x14 and 0x18, and stores arg2 as a byte at 0x1C
 * (field_0x1C meaning unknown; parameter types inferred from fn_8015F6EC and the callers at
 * 0x80277764 and 0x80322DA4 in USA (GUPE8P)). It is defined in the class: its kept copy
 * (0x8015F760) follows fn_8015F6EC in fn_8015F5D8.cpp; the destructor (0x8009D3AC) and the vtable
 * are elsewhere. */
class GetItemCommand : public PlayerCommand {
  public:
    GetItemCommand(int item, int count, int arg2, int priority)
        : PlayerCommand(0x11B, priority), m_item(item), m_count(count), field_0x1C(arg2) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B4CC */

    /* 0x14 */ int m_item;
    /* 0x18 */ int m_count;
    /* 0x1C */ u8 field_0x1C;
};
CHECK_SIZEOF(GetItemCommand, 0x20);

/* The constructor at 0x80099BFC passes 0x134 as the command id and 4 to the base constructor,
 * stores the float at 0x14 and copy-constructs the vector at 0x18. The vector is passed
 * by address (the bytes do not show whether as a pointer or a reference; a pointer is declared).
 * The DashPanel and JumpBoard gadgets send it with a direction scaled by a value of their level
 * and their "nocontrol time (sec)" parameter (meanings inferred from that use). */
class ActingAccelerateCommand : public PlayerCommand {
  public:
    ActingAccelerateCommand(const Vector3 *vector, float seconds);
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x80099B18 */

    /* 0x14 */ float m_seconds;
    /* 0x18 */ Vector3 m_vector;
};
CHECK_SIZEOF(ActingAccelerateCommand, 0x24);

/* The constructor at 0x8009A1E0 passes 0x12E as the command id and its argument to the base
 * constructor; it stores nothing else. */
class PressGroundCommand : public PlayerCommand {
  public:
    PressGroundCommand(int priority);
    virtual ~PressGroundCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A11C */
};
CHECK_SIZEOF(PressGroundCommand, 0x14);

/* The command with the id 0x101. Its destructor (0x8009DBB4) and vtable are defined elsewhere; the
 * constructor passes 0x101 and its argument to the base constructor and is defined in the class:
 * its only copy (0x80100030) follows the DashPanel gadget's hit callback, the first of its three
 * callers in the link. The Spring gadget sends it with 4 to the character it launches. */
class CancelBehaviorCommand : public PlayerCommand {
  public:
    CancelBehaviorCommand(int priority) : PlayerCommand(0x101, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009CB90 */
};
CHECK_SIZEOF(CancelBehaviorCommand, 0x14);

/* The command with the id 0x12B (class name from the RTTI of its vtable at 0x80520F74); the
 * destructor and the vtable are elsewhere. The first constructor below passes 0x12B and the
 * priority to the base constructor, copies target to 0x14 and stores the two vector pointers and
 * arg3. It is defined in the class: its only copy (0x8014D730) sits among the functions that the
 * NOBI_KUSA gadget's file instantiates where its hit callback first uses them. That gadget sends it
 * with the point and the angles it carries the character at (meaning inferred from that use).
 * Passing target by value is inferred, as for TouchHangCommand. The second constructor (0x8009E8D8,
 * also defined in the class) passes 0x12B and the priority to the base constructor,
 * default-constructs the weak pointer at 0x14, zeroes the words at 0x1C and 0x20 and stores arg0 at
 * 0x24. The ELEC_LIGHT gadget sends it with 0 and 2 to the character info it catches and
 * Player::EndExternalControlCommand when it lets it go (meanings inferred from the names). */
class StartExternalControlCommand : public PlayerCommand {
  public:
    StartExternalControlCommand(boost::weak_ptr<CharInfo> target, const Vector3 *position,
                                const UnkRotation3 *angles, int arg3, int priority)
        : PlayerCommand(0x12B, priority), m_target(target), m_position(position), m_angles(angles),
          field_0x24(arg3) {}
    StartExternalControlCommand(int arg0, int priority)
        : PlayerCommand(0x12B, priority), m_position(0), m_angles(0), field_0x24(arg0) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A414 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_target;
    /* 0x1C */ const Vector3 *m_position;
    /* 0x20 */ const UnkRotation3 *m_angles;
    /* 0x24 */ int field_0x24;
};
CHECK_SIZEOF(StartExternalControlCommand, 0x28);

/* The command with the id 0x129 (class name from the RTTI of its vtable at 0x80520FCC). It passes a
 * state and its blend time to the player's PlayerMotion::SetMotion. The PS2 release (SLUS-21261)
 * reads the state as one byte (0x3A04C0). The constructor is defined in the class; its copy is at
 * 0x8009E880. The gadgets NOBI_KUSA and ELEC_LIGHT send it, and the control Bukuu does. The place
 * of blendFrames among the parameters is inferred (it arrives in f1). */
class SetMotionCommand : public PlayerCommand {
  public:
    SetMotionCommand(PlayerMotion::State state, float blendFrames, int priority)
        : PlayerCommand(0x129, priority), m_state(state), m_blendFrames(blendFrames) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A6EC */

    /* 0x14 */ PlayerMotion::State m_state;
    /* 0x18 */ float m_blendFrames;
};
CHECK_SIZEOF(SetMotionCommand, 0x1C);

/* The command with the id 0x12A (class name from the RTTI of its vtable at 0x80520FA0); the
 * destructor, the overrides (0x8009A65C and 0x8009A5E4) and the vtable are elsewhere. The
 * constructor (defined in the class; its copy is at 0x801BC8A0 in USA (GUPE8P), after the function
 * at 0x801BC484 that constructs it six times) passes 0x12A and the priority to the base
 * constructor. The command passes its motion to the player's PlayerMotion::SetExternalMotion.
 * VehicleModel sends it to its owner's character when its own motion changes. The motion is taken
 * by reference (inferred): the model passes the address of its local copy (USA 0x8022FAD0). */
class SetExternalMotionCommand : public PlayerCommand {
  public:
    SetExternalMotionCommand(const UnkModelCommand_804CD558 &motion, float blendFrames,
                             int priority)
        : PlayerCommand(0x12A, priority), m_motion(motion), m_blendFrames(blendFrames) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A65C */
    virtual std::string fn_801D9CB0() const;                      /* 0x8009A5E4 */

    /* 0x14 */ UnkModelCommand_804CD558 m_motion;
    /* 0x20 */ float m_blendFrames;
};
CHECK_SIZEOF(SetExternalMotionCommand, 0x24);

/* The command with the id 0x12D (class name from the RTTI of its vtable at 0x80520F48); the
 * destructor and the vtable are elsewhere. The constructor at 0x8009A368 passes 0x12D and the
 * priority to the base constructor and stores the direction with the length 1
 * (Vector3::Normalized), or (0, 1, 0) when the squared length of direction is below 0.0001. The
 * code that sets the stage's gravity direction (0x80293928) sends it with 4 to the character infos
 * it finds. The direction is taken by address; the bytes do not show whether as a pointer or a
 * reference. */
class SetGravityCommand : public PlayerCommand {
  public:
    SetGravityCommand(const Vector3 *direction, int priority);
    virtual ~SetGravityCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A298 */
    virtual std::string fn_801D9CB0() const;                      /* 0x8009A224 */

    /* 0x14 */ Vector3 m_direction;
};
CHECK_SIZEOF(SetGravityCommand, 0x20);

namespace Npc {

/* Player::Npc::NpcCommand (class name from RTTI, with CharCommand as its only base). Its
 * constructor (0x800734E4) passes both arguments on to CharCommand's and sets its vtable. It
 * passes id on without the clrlwi that an int parameter compiles to (Player::PlayerCommand's
 * constructor at 0x8006EE30 has one), so id is u16 like CharCommand's; the type of priority is
 * inferred. */
class NpcCommand : public CharCommand {
  public:
    NpcCommand(u16 id, int priority);
    virtual ~NpcCommand();
};
CHECK_SIZEOF(NpcCommand, 0x14);

/* Player::Npc::EnemyDeadByPlayerCommand (class name from RTTI, with Player::Npc::NpcCommand as its
 * base): tells an NPC that the player has destroyed an enemy. The NPC says something about every
 * third one (CallMessageEnemyDeadByPlayer). count is the number of destroyed enemies of the group
 * so far; the command's own description calls the two numbers "Group" and "Count". */
class EnemyDeadByPlayerCommand : public NpcCommand {
  public:
    EnemyDeadByPlayerCommand(EnemyGroup group, int count);
    virtual ~EnemyDeadByPlayerCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x80072EE4 */
    virtual std::string fn_801D9CB0() const;                      /* 0x80072E68 */
    virtual const char *fn_801D9CA8() const;                      /* 0x80072ED8 */
    /* 0x14 */ EnemyGroup m_group;
    /* 0x18 */ int m_count;
};
CHECK_SIZEOF(EnemyDeadByPlayerCommand, 0x1C);

/* Player::Npc::HideCommand (class name from RTTI, with Player::Npc::NpcCommand as its base): lets
 * an active NPC disappear, and it is not active any more. NpcManager::ShowNpcs sends it when
 * another mission is selected. */
class HideCommand : public NpcCommand {
  public:
    HideCommand();
    virtual ~HideCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x80073320 */
    virtual const char *fn_801D9CA8() const;                      /* 0x80073318 */
};
CHECK_SIZEOF(HideCommand, 0x14);

/* Player::Npc::ShowCommand (class name from RTTI, with Player::Npc::NpcCommand as its base): lets
 * an NPC appear. What it does depends on the reason (names inferred from the senders):
 * - REASON_PLACED (the gadgets that place an NPC): the NPC gets the control Npc and appears where
 *   it is.
 * - REASON_MISSION_SELECTED (NpcManager::ShowNpcs): when the NPC has met a player before and is not
 *   active, it becomes active. The control Restart places it beside the player that it follows, and
 *   CallMessageShowNpc requests a message.
 * - REASON_CONTINUED (NpcManager::Continue): the same without the message, and also when the NPC is
 *   active already. */
class ShowCommand : public NpcCommand {
  public:
    enum Reason { REASON_PLACED, REASON_MISSION_SELECTED, REASON_CONTINUED };

    ShowCommand(Reason reason, int priority);
    virtual ~ShowCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x80073050 */
    virtual const char *fn_801D9CA8() const;                      /* 0x80073048 */

    /* 0x14 */ Reason m_reason;
};
CHECK_SIZEOF(ShowCommand, 0x18);

} // namespace Npc

/* The constructor (defined in the class; its copy is at 0x8009E614) passes 0x12C as the command id
 * and its argument to the base constructor; it stores nothing else. The destructor is the
 * implicit one: its copy (0x8009EA44) and the vtable (0x80521668) are in Player::Control::Bukuu's
 * file, the first in the link that constructs one. */
class EndExternalControlCommand : public PlayerCommand {
  public:
    EndExternalControlCommand(int priority) : PlayerCommand(0x12C, priority) {}
};
CHECK_SIZEOF(EndExternalControlCommand, 0x14);

/* The constructor at 0x8010DFD0 passes 0x10B as the command id and the priority to the base
 * constructor and copy-constructs the vector at 0x14. The vector is taken by const reference
 * (inferred): the ELEC_LIGHT gadget builds it into an argument temporary after the allocation. The
 * constructor is defined in the class: its only copy is emitted after fn_8010DE60 of the item box's
 * file, the first function in the link to construct one, and the ELEC_LIGHT gadget calls that copy.
 * It is not expanded at its uses because its body calls the vector's inline copy constructor. */
class HomingJumpCommand : public PlayerCommand {
  public:
    HomingJumpCommand(const Vector3 &vector, int priority)
        : PlayerCommand(0x10B, priority), m_vector(vector) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C4FC */

    /* 0x14 */ Vector3 m_vector;
};
CHECK_SIZEOF(HomingJumpCommand, 0x20);

} // namespace Player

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

namespace Player {

/* The command that the ELEC_BAR gadget's bars and the CATCHSTICK gadget send to a player whose
 * movement comes near their line (meaning inferred from those uses). The constructor passes 0x111
 * as the command id and the priority to the base constructor and copies the two weak pointers to
 * 0x14 and 0x1C. It is defined in the class: its only copy (0x800F618C) follows the CATCHSTICK
 * gadget's hit callback, the first of its two callers in the link. Passing the weak pointers by
 * value follows the bars' call, which constructs a temporary for each. */
class TouchLineCommand : public PlayerCommand {
  public:
    TouchLineCommand(boost::weak_ptr<CharInfo> charInfo,
                     boost::weak_ptr<Sonicteam::System::Geometry::Line> line, int priority)
        : PlayerCommand(0x111, priority), m_charInfo(charInfo), m_line(line) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009BF04 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_charInfo;
    /* 0x1C */ boost::weak_ptr<Sonicteam::System::Geometry::Line> m_line;
};
CHECK_SIZEOF(TouchLineCommand, 0x24);

/* Player::SetLookAtPositionCommand (class name from the RTTI of its vtable at USA (GUPE8P)
 * 0x80520E98, with Player::PlayerCommand as its base). Its constructor (0x80099D4C) passes 0x133
 * and 4 to the base constructor, copies position to 0x14 and stores arg1 at 0x20; it is not
 * defined in the class, as the constructor sits with the destructor (0x80099CF0) and the handler
 * (0x80099C60) instead of after a caller. Vehicle::AirSaucer sends it to its rider with a point
 * 300 units ahead and 0.05 (0x801B08C4). The member names other than the class's are inferred;
 * the const reference follows AirSaucer's call, which passes a named vector. */
class SetLookAtPositionCommand : public PlayerCommand {
  public:
    SetLookAtPositionCommand(const Vector3 &position, float arg1);
    virtual ~SetLookAtPositionCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x80099C60 */

    /* 0x14 */ Vector3 m_position;
    /* 0x20 */ float field_0x20;
};
CHECK_SIZEOF(SetLookAtPositionCommand, 0x24);

/* The constructor at 0x80079484 passes 0x106 as the command id and its argument to the base
 * constructor; it stores nothing else. The ELEC_BAR gadget's bars send it with 4 to their rider
 * when they hide. */
class StartActionCommand : public PlayerCommand {
  public:
    StartActionCommand(int priority) : PlayerCommand(0x106, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C7CC */
};
CHECK_SIZEOF(StartActionCommand, 0x14);

/* The command with the id 0x126 (class name from the RTTI of its vtable at 0x80521024); the
 * destructor and the vtable are elsewhere. The constructor passes 0x126 and the priority to the
 * base constructor and stores the bool at 0x14. It is defined in the class: its only copy
 * (0x800DE768) follows TornadoTowing::Launch (Tornado.cpp), the first of its three callers. The
 * Tornado gadget's towing task sends it with true when it takes a character and with false when it
 * lets it go (meaning inferred from that use and the class name). */
class InvincibleCommand : public PlayerCommand {
  public:
    InvincibleCommand(bool enable, int priority)
        : PlayerCommand(0x126, priority), m_enable(enable) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A8F8 */

    /* 0x14 */ bool m_enable;
};
CHECK_SIZEOF(InvincibleCommand, 0x18);

/* Player::StartJumpCommand (class name from the RTTI of its vtable at 0x805214F4). The constructor
 * at 0x8009C994 passes 0x104 as the command id and its argument to the base constructor and clears
 * the vector at 0x14 with Vector3::Clear. The GunLift vehicle sends it with 4 to the character info
 * at 0x80 of the vehicle. */
class StartJumpCommand : public PlayerCommand {
  public:
    /* The constructor at 0x8009C900 passes the same id and argument to the base constructor and
     * stores direction scaled to length 1 (Vector3::Normalized) at 0x14, or clears that vector when
     * the squared length of direction is below 0.0001 (behaviour from its body; the parameter name
     * and the reference spelling are inferred). Among its callers, the BatteryBlackKiller vehicle
     * sends it with 4. */
    StartJumpCommand(const Vector3 &direction, int priority);
    StartJumpCommand(int priority);
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C850 */
    virtual std::string fn_801D9CB0() const;                      /* 0x8009C7DC */

    /* 0x14 */ Vector3 field_0x14;
};
CHECK_SIZEOF(StartJumpCommand, 0x20);

/* Remaining Player::*Command subclasses defined in Game/PlayerCommand.cpp (class names from RTTI,
 * sizes from their deleting destructors in USA (GUPE8P) 0x80099658..0x8009DCC0). */

/* Player::ToSuperCommand (class name from RTTI on vtable 0x80520EF0): id 0x12F, constructor at
 * 0x8009A0CC. */
class ToSuperCommand : public PlayerCommand {
  public:
    ToSuperCommand(bool enable);
    virtual ~ToSuperCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x80099F1C */

    /* 0x14 */ int m_enable;
};
CHECK_SIZEOF(ToSuperCommand, 0x18);

/* Player::ElectricCircuitCommand (class name from RTTI on vtable 0x80520EC4): id 0x131, inline
 * constructor (sent by ElecCircuitEntrance). */
class ElectricCircuitCommand : public PlayerCommand {
  public:
    ElectricCircuitCommand(const Path &path, int priority, bool blendRotation)
        : PlayerCommand(0x131, priority), m_path(path), m_blendRotation(blendRotation) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x80099DB0 */

    /* 0x14 */ Path m_path;
    /* 0x1C */ bool m_blendRotation;
};
CHECK_SIZEOF(ElectricCircuitCommand, 0x20);

/* Player::CancelActingCommand (class name from RTTI on vtable 0x80520E40): id 0x135, constructor at
 * 0x80099AD4. */
class CancelActingCommand : public PlayerCommand {
  public:
    CancelActingCommand(int priority);
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x80099A50 */
};
CHECK_SIZEOF(CancelActingCommand, 0x14);

/* Player::ResetCameraCommand (class name from RTTI on vtable 0x80520E14): id 0x136, inline
 * constructor. */
class ResetCameraCommand : public PlayerCommand {
  public:
    ResetCameraCommand(int priority) : PlayerCommand(0x136, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x80099898 */
};
CHECK_SIZEOF(ResetCameraCommand, 0x14);

/* Player::ResetCommand (class name from RTTI on vtable 0x80520C70): id 0x137, constructor at
 * 0x80099854. */
class ResetCommand : public PlayerCommand {
  public:
    ResetCommand();
    virtual ~ResetCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x80099658 */
};
CHECK_SIZEOF(ResetCommand, 0x14);

} // namespace Player

/* SwitchCommand (class name from the RTTI of its vtable at 0x8053D404, with CharCommand as its only
 * base); its overrides and its vtable are defined in Game/fn_801DA804.cpp. The constructor passes 9
 * and 4 to the base constructor and stores its argument at 0x14. It is defined in the class: its
 * only copy (0x80257C94) follows SetRailSwitch::OnAttack, its only caller. The RAIL SWITCH gadget
 * allocates one with its "route" parameter and passes it to a character info (a null pointer when
 * the allocation fails); the command handler fn_8025E9C0 uses the word at 0x14 as an index into the
 * table at 0x8054B8E0 under the conditions given in Game/UnkRailRoute_8054B8E0.h (the member name
 * is inferred from these uses). */
class SwitchCommand : public CharCommand {
  public:
    SwitchCommand(s32 route) : CharCommand(9, 4), m_route(route) {}
    virtual std::string fn_801D9CB0() const; /* 0x801DB780 */
    virtual const char *fn_801D9CA8() const; /* 0x801DB7EC */

    /* 0x14 */ s32 m_route;
};
CHECK_SIZEOF(SwitchCommand, 0x18);

/* ControlVehicleCommand (class name from the RTTI of its vtable at 0x8053D254, with CharCommand as
 * its only base); its constructor, its overrides and its vtable are defined in
 * Game/fn_801DA804.cpp. The constructor (0x801DADB4) passes 0x15 as the command id and its second
 * argument to the base constructor and stores its first argument at 0x14. The GunLift vehicle's
 * command handler switches on that word and acts on the values 1, 2, 3, 4, 6 and 7. */
class ControlVehicleCommand : public CharCommand {
  public:
    ControlVehicleCommand(int control, int priority);
    virtual std::string fn_801D9CB0() const; /* 0x801DAD4C */
    virtual const char *fn_801D9CA8() const; /* 0x801DAD40 */

    /* 0x14 */ int m_control;
};
CHECK_SIZEOF(ControlVehicleCommand, 0x18);

/* DamageCommand (class name from the RTTI of its vtable at 0x8053D44C, with CharCommand as its only
 * base); its constructors, its overrides and its vtable are defined in Game/fn_801DA804.cpp. The
 * constructor at 0x801DB864 passes 7 as the command id and the priority to the base constructor,
 * stores the float at 0x14 and copy-constructs the zero vector lbl_805E07A0 at 0x18. The float
 * arrives in f1, so the bytes do not show where it stands in the parameter list (order inferred).
 * The WEIGHT gadget sends it with 1.0f and 4 to the characters it catches (meanings inferred from
 * that use and the class name). */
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

/* ScoreCommand (class name from the RTTI of its vtable at 0x8053D158, with CharCommand as its only
 * base); its constructor, its overrides and its vtable are defined in Game/fn_801DA804.cpp. The
 * constructor (0x801DA8B4) passes 28 (0x1C) and 4 to the base constructor and stores its five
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

/* SetLightCommand (class name from the RTTI of its vtable at 0x8053D1E8, with CharCommand as its
 * only base); its constructor, its overrides and its vtable are defined in Game/fn_801DA804.cpp.
 * The constructor (0x801DAA60) passes 0x18 and 4 to the base constructor and stores its argument at
 * 0x14; the destructor (0x801DC064) frees 0x18 bytes. Player::Executer's command handler passes
 * that word to SetLight of the player's motion task. The argument type is inferred. */
class SetLightCommand : public CharCommand {
  public:
    SetLightCommand(int arg0);
    virtual const char *fn_801D9CA8() const; /* 0x801DAA54 */

    /* 0x14 */ int field_0x14;
};
CHECK_SIZEOF(SetLightCommand, 0x18);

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

/* BindCommand (class name from the RTTI of its vtable at 0x8053D1A0, with CharCommand as its only
 * base); its constructor, its overrides and its vtable are defined in Game/fn_801DA804.cpp. The
 * constructor (0x801DA984) passes id 0x1A and 4 to the base constructor and copies a weak pointer
 * to a character info to 0x14; the CAGE gadget allocates 0x1C bytes and passes its own character
 * info. The const reference and the member name are inferred. */
class BindCommand : public CharCommand {
  public:
    BindCommand(const boost::weak_ptr<CharInfo> &sender);
    virtual const char *fn_801D9CA8() const; /* 0x801DA97C */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
};
CHECK_SIZEOF(BindCommand, 0x1C);

/* ReleaseCommand (class name from the RTTI of its vtable at 0x8053D17C, with CharCommand as its
 * only base); its constructor, its overrides and its vtable are defined in Game/fn_801DA804.cpp.
 * The constructor (0x801DA928) passes id 0x1B and 4 to the base constructor and copies a weak
 * pointer to a character info to 0x14; the CAGE gadget allocates 0x1C bytes and passes its own
 * character info. The const reference and the member name are inferred. */
class ReleaseCommand : public CharCommand {
  public:
    ReleaseCommand(const boost::weak_ptr<CharInfo> &sender);
    virtual const char *fn_801D9CA8() const; /* 0x801DA920 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_sender;
};
CHECK_SIZEOF(ReleaseCommand, 0x1C);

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
    GenerateCommand(const Vector3 &arg0, UnkRotation3 &arg1);
    virtual const char *fn_801D9CA8() const; /* 0x801DA9D8 */

    /* 0x14 */ Vector3 field_0x14;
    /* 0x20 */ UnkRotation3 field_0x20;
};
CHECK_SIZEOF(GenerateCommand, 0x2C);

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

#endif
