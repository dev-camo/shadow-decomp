#ifndef GAME_PLAYERCOMMAND_H
#define GAME_PLAYERCOMMAND_H

#include "Game/CharCommand.h"
#include "Game/ExternalMotion.h"
#include "Game/ItemKind.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerPath.h"
#include "Game/WeaponKind.h"
#include "Game/Geometry.h"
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

/* The commands for players (class names from RTTI, with Player::PlayerCommand as their base), in
 * the order of their numbers. Gadgets and vehicles send some of them; the others come from the
 * player's own controls (Player::Control) and controller (Player::Controller).
 *
 * Each class declares the overrides of CharCommand's virtual functions that its original vtable
 * holds, with the address of the override in USA (GUPE8P) in a comment. The overrides, the vtables
 * and the constructors are in Game/PlayerCommand.cpp, except the constructors that are defined in
 * their classes here. The original has one copy of each of those, after the first function in the
 * link that constructs the command, where an inline function's out-of-line copy goes. None is
 * expanded at its uses, because each calls the inline constructor of the base class. A class
 * without an override has its vtable and the copy of its implicit destructor in the first file of
 * the link that constructs the command. */
namespace Player {

class PlayerBase;

/* Player::PlayerCommand (class name from RTTI): a command with an id, which sets its vtable. The
 * constructor and the destructor are defined in the class, as CharCommand's are: the original's
 * only copies (0x8006EE30 and 0x8006EDD4, the destructor's first) follow the command constructor
 * at 0x8006ED90, the first function in the link that calls the constructor. id is an int here: the
 * constructor narrows it for CharCommand's (a clrlwi). */
class PlayerCommand : public CharCommand {
  public:
    PlayerCommand(int id, int priority) : CharCommand(id, priority) {}
    virtual ~PlayerCommand() {}
    virtual const char *fn_801D9CA8() const; /* 0x8009CCE4 */

  protected:
    /* Locks receiver and dynamic-casts it to Player::PlayerBase (USA (GUPE8P) 0x8009CC30). */
    boost::shared_ptr<PlayerBase> fn_8009CC30(const boost::weak_ptr<CharInfo> &receiver);
};
CHECK_SIZEOF(PlayerCommand, 0x14);

/* The command with the id 0x101. Its destructor (0x8009DBB4) and vtable are defined elsewhere; the
 * constructor passes 0x101 and its argument to the base constructor and is defined in the class:
 * its only copy (0x80100030) follows the DashPanel gadget's LaunchChar, the first of its three
 * callers in the link. The Spring gadget sends it with 4 to the character it launches. */
class CancelBehaviorCommand : public PlayerCommand {
  public:
    CancelBehaviorCommand(int priority) : PlayerCommand(0x101, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009CB90 */
};
CHECK_SIZEOF(CancelBehaviorCommand, 0x14);

/* Player::StartAttackCommand (id 0x102; class name from RTTI of vtable 0x8052154C in USA
 * (GUPE8P)). The destructor (0x8009DB58) and handler (0x8009C9F0) are defined elsewhere; the
 * inline constructor's kept copy is at 0x8006ED90. */
class StartAttackCommand : public PlayerCommand {
  public:
    StartAttackCommand(int priority) : PlayerCommand(0x102, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C9F0 */
};
CHECK_SIZEOF(StartAttackCommand, 0x14);

/* Player::EndAttackCommand (id 0x103; class name from RTTI of vtable 0x80521520). The destructor
 * (0x8009DAFC) and handler (0x8009C9E0) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A21A4. */
class EndAttackCommand : public PlayerCommand {
  public:
    EndAttackCommand(int priority) : PlayerCommand(0x103, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C9E0 */
};
CHECK_SIZEOF(EndAttackCommand, 0x14);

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

/* Player::EndJumpCommand (id 0x105; class name from RTTI of vtable 0x8051FD28). The inline
 * constructor's kept copy is at 0x8006FED8 and the implicit destructor's copy is at 0x80070404. */
class EndJumpCommand : public PlayerCommand {
  public:
    EndJumpCommand(int priority) : PlayerCommand(0x105, priority) {}
};
CHECK_SIZEOF(EndJumpCommand, 0x14);

/* The constructor at 0x80079484 passes 0x106 as the command id and its argument to the base
 * constructor; it stores nothing else. The ELEC_BAR gadget's bars send it with 4 to their rider
 * when they hide. */
class StartActionCommand : public PlayerCommand {
  public:
    StartActionCommand(int priority) : PlayerCommand(0x106, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C7CC */
};
CHECK_SIZEOF(StartActionCommand, 0x14);

/* Player::EndActionCommand (id 0x107; class name from RTTI of vtable 0x8052149C). The destructor
 * (0x8009D9E8) and handler (0x8009C7BC) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A2160. */
class EndActionCommand : public PlayerCommand {
  public:
    EndActionCommand(int priority) : PlayerCommand(0x107, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C7BC */
};
CHECK_SIZEOF(EndActionCommand, 0x14);

/* Player::JumpDashCommand (id 0x108; class name from RTTI of vtable 0x805217B8). Its inline
 * constructor (0x800A10C0), implicit destructor (0x800A24C8), and vtable are in
 * PlayerControlUserInput.cpp. */
class JumpDashCommand : public PlayerCommand {
  public:
    JumpDashCommand(int priority) : PlayerCommand(0x108, priority) {}
};
CHECK_SIZEOF(JumpDashCommand, 0x14);

/* Player::SlidingCommand (id 0x109; class name from RTTI of vtable 0x80521470). The destructor
 * (0x8009D98C) and handler (0x8009C714) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A1148. */
class SlidingCommand : public PlayerCommand {
  public:
    SlidingCommand(int priority) : PlayerCommand(0x109, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C714 */
};
CHECK_SIZEOF(SlidingCommand, 0x14);

/* Player::HomingAttackCommand (id 0x10A; class name from RTTI of vtable 0x80521444). The
 * destructor (0x8009D920) and handler (0x8009C59C) are defined elsewhere; the inline
 * constructor's kept copy is at 0x8006FE88. Member name inferred. */
class HomingAttackCommand : public PlayerCommand {
  public:
    HomingAttackCommand(const boost::weak_ptr<Target> &target, int priority)
        : PlayerCommand(0x10A, priority), m_target(target) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C59C */

    /* 0x14 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(HomingAttackCommand, 0x1C);

/* The constructor at 0x8010DFD0 passes 0x10B as the command id and the priority to the base
 * constructor and copy-constructs the vector at 0x14. The vector is taken by const reference
 * (inferred): the ELEC_LIGHT gadget builds it into an argument temporary after the allocation. The
 * constructor is defined in the class: its only copy is emitted after GiveItem of the item box's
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

/* Player::SetLoopPathCommand (class name from the RTTI of its vtable at 0x805213EC): gives
 * Player::Behavior::Ground the path of the loop that the player touches; no other behaviour uses
 * it. The controller sends it (Path::KIND_LOOP). The constructor is defined in the class: its only
 * copy (0x8009F834) is in Game/PlayerController.cpp, the only file that uses it. The destructor
 * (0x8009D858) and the vtable are elsewhere. The member's name is inferred. */
class SetLoopPathCommand : public PlayerCommand {
  public:
    SetLoopPathCommand(const Path &path, int priority)
        : PlayerCommand(0x10C, priority), m_path(path) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C4EC */

    /* 0x14 */ Path m_path;
};
CHECK_SIZEOF(SetLoopPathCommand, 0x1C);

/* Player::GrindCommand (class name from the RTTI of its vtable at 0x805213C0): lets the player
 * grind on the rail of the path. The controller sends it when the player touches a rail
 * (Path::KIND_GRIND or KIND_GRIND_DAMAGE). The constructor is defined in the class: its only copy
 * (0x8009F7E4) is in Game/PlayerController.cpp, the only file that uses it. The destructor
 * (0x8009D7EC) and the vtable are elsewhere. The member's name is inferred. */
class GrindCommand : public PlayerCommand {
  public:
    GrindCommand(const Path &path, int priority) : PlayerCommand(0x10D, priority), m_path(path) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C38C */

    /* 0x14 */ Path m_path;
};
CHECK_SIZEOF(GrindCommand, 0x1C);

/* Player::SpinDashCommand (id 0x10E; class name from RTTI of vtable 0x80521394). The destructor
 * (0x8009D790) and handler (0x8009C2E4) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A1104. */
class SpinDashCommand : public PlayerCommand {
  public:
    SpinDashCommand(int priority) : PlayerCommand(0x10E, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C2E4 */
};
CHECK_SIZEOF(SpinDashCommand, 0x14);

/* Player::DarkSpinCommand (id 0x10F; class name from RTTI of vtable 0x80521368). The destructor
 * (0x8009D724) and handler (0x8009C184) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A11D0. Member name inferred. */
class DarkSpinCommand : public PlayerCommand {
  public:
    DarkSpinCommand(const Path &path, int priority)
        : PlayerCommand(0x10F, priority), m_path(path) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C184 */

    /* 0x14 */ Path m_path;
};
CHECK_SIZEOF(DarkSpinCommand, 0x1C);

/* Player::LightDashCommand (id 0x110; class name from RTTI of vtable 0x8052133C). The destructor
 * (0x8009D6C8) and handler (0x8009C0DC) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A118C. */
class LightDashCommand : public PlayerCommand {
  public:
    LightDashCommand(int priority) : PlayerCommand(0x110, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C0DC */
};
CHECK_SIZEOF(LightDashCommand, 0x14);

/* The command that the ELEC_BAR gadget's bars and the CATCHSTICK gadget send to a player whose
 * movement comes near their line (meaning inferred from those uses). The constructor passes 0x111
 * as the command id and the priority to the base constructor and copies the two weak pointers to
 * 0x14 and 0x1C. It is defined in the class: its only copy (0x800F618C) follows the CATCHSTICK
 * gadget's SendTouchLine, the first of its two callers in the link. Passing the weak pointers by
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
                     const Angle3 *angles, int hangFlags, int priority)
        : PlayerCommand(0x112, priority), m_target(target), m_position(position), m_angles(angles),
          m_hangFlags(hangFlags) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009BD80 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_target;
    /* 0x1C */ const Vector3 *m_position;
    /* 0x20 */ const Angle3 *m_angles;
    /* 0x24 */ int m_hangFlags; /* HangFlag */
};
CHECK_SIZEOF(TouchHangCommand, 0x28);

/* Player::ChaosBlastCommand (id 0x113; class name from RTTI of vtable 0x805212B8). The destructor
 * (0x8009D588) and handler (0x8009BCD8) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A12F8. */
class ChaosBlastCommand : public PlayerCommand {
  public:
    ChaosBlastCommand(int priority) : PlayerCommand(0x113, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009BCD8 */
};
CHECK_SIZEOF(ChaosBlastCommand, 0x14);

/* Player::ChaosControlCommand (id 0x114; class name from RTTI of vtable 0x8052128C). The
 * destructor (0x8009D52C) and handler (0x8009BC30) are defined elsewhere; the inline
 * constructor's kept copy is at 0x800A12B4. */
class ChaosControlCommand : public PlayerCommand {
  public:
    ChaosControlCommand(int priority) : PlayerCommand(0x114, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009BC30 */
};
CHECK_SIZEOF(ChaosControlCommand, 0x14);

/* Player::StartUseWeaponCommand (id 0x115; class name from RTTI of vtable 0x80521760). Its inline
 * constructor (0x800A1380), implicit destructor (0x800A2410), and vtable are in
 * PlayerControlUserInput.cpp. */
class StartUseWeaponCommand : public PlayerCommand {
  public:
    StartUseWeaponCommand(int priority) : PlayerCommand(0x115, priority) {}
};
CHECK_SIZEOF(StartUseWeaponCommand, 0x14);

/* Player::CancelUseWeaponCommand (class name from the RTTI of its vtable at 0x805216FC). The
 * constructor passes 0x116 and the priority to the base constructor; it stores nothing else. Its
 * only copy (0x8009F7A0) directly follows the update of the Player::Controller file's state, its
 * only caller, which sends it with 2. The destructor is the implicit one: its copy (0x8009F9A0) and
 * the vtable are in the Player::Controller file. The vtable keeps CharCommand's fn_801D9CFC and
 * fn_801D9CB0 and PlayerCommand's fn_801D9CA8. */
class CancelUseWeaponCommand : public PlayerCommand {
  public:
    CancelUseWeaponCommand(int priority) : PlayerCommand(0x116, priority) {}
};
CHECK_SIZEOF(CancelUseWeaponCommand, 0x14);

/* Player::EndUseWeaponCommand (id 0x117; class name from RTTI of vtable 0x8052178C). Its inline
 * constructor (0x800A133C), implicit destructor (0x800A246C), and vtable are in
 * PlayerControlUserInput.cpp. */
class EndUseWeaponCommand : public PlayerCommand {
  public:
    EndUseWeaponCommand(int priority) : PlayerCommand(0x117, priority) {}
};
CHECK_SIZEOF(EndUseWeaponCommand, 0x14);

/* Player::PickupWeaponCommand (id 0x118; class name from RTTI of vtable 0x80521260). The
 * destructor (0x8009D4C0) and handler (0x8009B9CC) are defined elsewhere; the inline
 * constructor's kept copy is at 0x800A0F78. Member name inferred. */
class PickupWeaponCommand : public PlayerCommand {
  public:
    PickupWeaponCommand(const boost::weak_ptr<CharInfo> &weapon, int priority)
        : PlayerCommand(0x118, priority), m_weapon(weapon) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B9CC */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_weapon;
};
CHECK_SIZEOF(PickupWeaponCommand, 0x1C);

/* Player::CastWeaponCommand (id 0x119; class name from RTTI of vtable 0x80521234). The destructor
 * (0x8009D464) and handler (0x8009B810) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A1270. */
class CastWeaponCommand : public PlayerCommand {
  public:
    CastWeaponCommand(int priority) : PlayerCommand(0x119, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B810 */
};
CHECK_SIZEOF(CastWeaponCommand, 0x14);

/* The command that the SET_WEAPON gadget sends to the character that takes its weapon (id 0x11A).
 * It is defined in the class: the constructor's only copy (0x8011F478) follows Arms::OnCommand in
 * the SET_WEAPON gadget's file, its only caller. The destructor and the vtable are elsewhere. */
class AddWeaponCommand : public PlayerCommand {
  public:
    AddWeaponCommand(Weapon::Kind::Id weaponKind, int ammo, int priority)
        : PlayerCommand(0x11A, priority), m_weaponKind(weaponKind), m_ammo(ammo) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B70C */

    /* 0x14 */ Weapon::Kind::Id m_weaponKind;
    /* 0x18 */ int m_ammo; /* negative: the kind's default amount */
};
CHECK_SIZEOF(AddWeaponCommand, 0x1C);

/* Gives an item to the player (id 0x11B; class name from RTTI, member names inferred from
 * fn_801D9CFC). The constructor is defined in the class: its kept copy (0x8015F760) follows
 * SendGetItemCommand in GadgetList.cpp; the destructor (0x8009D3AC) and the vtable are
 * elsewhere. */
class GetItemCommand : public PlayerCommand {
  public:
    GetItemCommand(ItemKind item, int count, bool showIcon, int priority)
        : PlayerCommand(0x11B, priority), m_item(item), m_count(count), m_showIcon(showIcon) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B4CC */

    /* 0x14 */ ItemKind m_item;
    /* The number of rings, or what the gauge gains; the other kinds do not use it. */
    /* 0x18 */ int m_count;
    /* Whether the icon of the item appears on the screen. */
    /* 0x1C */ bool m_showIcon;
};
CHECK_SIZEOF(GetItemCommand, 0x20);

/* Player::ApproachControlCommand (id 0x11C; class name from RTTI of vtable 0x805211B0). The
 * destructor (0x8009D340) and handler (0x8009B360) are defined elsewhere; the inline
 * constructor's kept copy is at 0x800A1064. Member names inferred. */
class ApproachControlCommand : public PlayerCommand {
  public:
    ApproachControlCommand(int mode, const boost::weak_ptr<Target> &target, int priority)
        : PlayerCommand(0x11C, priority), m_mode(mode), m_target(target) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B360 */

    /* 0x14 */ int m_mode;
    /* 0x18 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(ApproachControlCommand, 0x20);

/* Player::PickupObjectCommand (class name from the RTTI of its vtable at 0x80521184); the
 * destructor (0x8009D2D4) and the vtable are elsewhere. The constructor passes 0x11D and the
 * priority to the base constructor and copies the weak pointer to 0x14. It is defined in the class:
 * its only copy (0x8009E114) follows TurnOverCommand's after Player::Control::Approach's Update,
 * its only caller. Its handler (0x8009B200) does what TurnOverCommand's does with a
 * Player::Behavior::InitializeArgsPickupObject. The member's name is inferred. */
class PickupObjectCommand : public PlayerCommand {
  public:
    PickupObjectCommand(const boost::weak_ptr<Target> &target, int priority)
        : PlayerCommand(0x11D, priority), m_target(target) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B200 */

    /* 0x14 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(PickupObjectCommand, 0x1C);

/* Player::ThrowCommand (id 0x11E; class name from RTTI of vtable 0x80521158; distinct from global
 * ThrowCommand id 0x13 in Game/CharCommonCommand.h). The destructor (0x8009D268) and handler
 * (0x8009B0A0) are defined elsewhere; the inline constructor's kept copy is at 0x800A1220. Member
 * name inferred. */
class ThrowCommand : public PlayerCommand {
  public:
    ThrowCommand(const boost::weak_ptr<PickupCharInfo> &pickup, int priority)
        : PlayerCommand(0x11E, priority), m_pickup(pickup) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B0A0 */

    /* 0x14 */ boost::weak_ptr<PickupCharInfo> m_pickup;
};
CHECK_SIZEOF(ThrowCommand, 0x1C);

/* Player::TurnOverCommand (class name from the RTTI of its vtable at 0x8052112C); the destructor
 * (0x8009D1FC) and the vtable are elsewhere. The constructor passes 0x11F and the priority to the
 * base constructor and copies the weak pointer to 0x14. It is defined in the class: its only copy
 * (0x8009E0C4) follows Player::Control::Approach's Update, its only caller, which passes its own
 * weak pointer member and 2. When fn_8009CC30 gives a player for the receiver, the handler
 * (0x8009AF40) passes a Player::Behavior::InitializeArgsTurnOver that it builds from the weak
 * pointer to Executer::ChangeBehavior of the player's executer and marks the command as received.
 * The member's name is inferred. */
class TurnOverCommand : public PlayerCommand {
  public:
    TurnOverCommand(const boost::weak_ptr<Target> &target, int priority)
        : PlayerCommand(0x11F, priority), m_target(target) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009AF40 */

    /* 0x14 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(TurnOverCommand, 0x1C);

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

/* Player::GetOnVehicleCommand (id 0x123; class name from RTTI of vtable 0x805210A8). Its
 * constructor (0x8009AC80), destructor (0x8009AC14), and handler (0x8009AA74) are defined
 * elsewhere. Member name inferred. */
class GetOnVehicleCommand : public PlayerCommand {
  public:
    GetOnVehicleCommand(const boost::weak_ptr<Vehicle::TVehicleBase> &vehicle, int priority);
    virtual ~GetOnVehicleCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009AA74 */

    /* 0x14 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
};
CHECK_SIZEOF(GetOnVehicleCommand, 0x1C);

/* Player::StartParallelMoveCommand (id 0x124; class name from RTTI of vtable 0x8052107C). The
 * destructor (0x8009D0E8) and handler (0x8009A9F4) are defined elsewhere; the inline
 * constructor's kept copy is at 0x800A222C. */
class StartParallelMoveCommand : public PlayerCommand {
  public:
    StartParallelMoveCommand(int priority) : PlayerCommand(0x124, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A9F4 */
};
CHECK_SIZEOF(StartParallelMoveCommand, 0x14);

/* Player::EndParallelMoveCommand (id 0x125; class name from RTTI of vtable 0x80521050). The
 * destructor (0x8009D08C) and handler (0x8009A974) are defined elsewhere; the inline
 * constructor's kept copy is at 0x800A21E8. */
class EndParallelMoveCommand : public PlayerCommand {
  public:
    EndParallelMoveCommand(int priority) : PlayerCommand(0x125, priority) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A974 */
};
CHECK_SIZEOF(EndParallelMoveCommand, 0x14);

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
    SetExternalMotionCommand(const ExternalMotion &motion, float blendFrames, int priority)
        : PlayerCommand(0x12A, priority), m_motion(motion), m_blendFrames(blendFrames) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A65C */
    virtual std::string fn_801D9CB0() const;                      /* 0x8009A5E4 */

    /* 0x14 */ ExternalMotion m_motion;
    /* 0x20 */ float m_blendFrames;
};
CHECK_SIZEOF(SetExternalMotionCommand, 0x24);

/* The command with the id 0x12B (class name from the RTTI of its vtable at 0x80520F74); the
 * destructor and the vtable are elsewhere. The first constructor below passes 0x12B and the
 * priority to the base constructor, copies target to 0x14 and stores the two vector pointers and
 * arg3. It is defined in the class: its only copy (0x8014D730) sits among the functions that the
 * NOBI_KUSA gadget's file instantiates where its CatchOrLaunchChar first uses them. That gadget
 * sends it with the point and the angles it carries the character at (meaning inferred from that
 * use). Passing target by value is inferred, as for TouchHangCommand. The second constructor
 * (0x8009E8D8, also defined in the class) passes 0x12B and the priority to the base constructor,
 * default-constructs the weak pointer at 0x14, zeroes the words at 0x1C and 0x20 and stores arg0 at
 * 0x24. The ELEC_LIGHT gadget sends it with 0 and 2 to the character info it catches and
 * Player::EndExternalControlCommand when it lets it go (meanings inferred from the names). */
class StartExternalControlCommand : public PlayerCommand {
  public:
    StartExternalControlCommand(boost::weak_ptr<CharInfo> target, const Vector3 *position,
                                const Angle3 *angles, int arg3, int priority)
        : PlayerCommand(0x12B, priority), m_target(target), m_position(position), m_angles(angles),
          field_0x24(arg3) {}
    StartExternalControlCommand(int arg0, int priority)
        : PlayerCommand(0x12B, priority), m_position(0), m_angles(0), field_0x24(arg0) {}
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A414 */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_target;
    /* 0x1C */ const Vector3 *m_position;
    /* 0x20 */ const Angle3 *m_angles;
    /* 0x24 */ int field_0x24;
};
CHECK_SIZEOF(StartExternalControlCommand, 0x28);

/* The constructor (defined in the class; its copy is at 0x8009E614) passes 0x12C as the command id
 * and its argument to the base constructor; it stores nothing else. The destructor is the
 * implicit one: its copy (0x8009EA44) and the vtable (0x80521668) are in Player::Control::Bukuu's
 * file, the first in the link that constructs one. */
class EndExternalControlCommand : public PlayerCommand {
  public:
    EndExternalControlCommand(int priority) : PlayerCommand(0x12C, priority) {}
};
CHECK_SIZEOF(EndExternalControlCommand, 0x14);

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

/* The constructor at 0x8009A1E0 passes 0x12E as the command id and its argument to the base
 * constructor; it stores nothing else. */
class PressGroundCommand : public PlayerCommand {
  public:
    PressGroundCommand(int priority);
    virtual ~PressGroundCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A11C */
};
CHECK_SIZEOF(PressGroundCommand, 0x14);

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

/* Player::SetLookAtPositionCommand (class name from RTTI), command 0x133: lets the receiver's head
 * look at position for a time (PlayerTargetBase::SetLookAtPosition). While there is input,
 * Vehicle::AirSaucer and Vehicle::Walker send it to their rider with 0.05 seconds and the position
 * 30 m away in the direction of the input. The constructor is not defined in the class: it sits
 * with the destructor (USA (GUPE8P) 0x80099CF0) and the handler (0x80099C60) and not after a
 * caller. The names of the members are inferred; the const reference follows AirSaucer's call,
 * which passes a named vector. */
class SetLookAtPositionCommand : public PlayerCommand {
  public:
    SetLookAtPositionCommand(const Vector3 &position, float seconds);
    virtual ~SetLookAtPositionCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x80099C60 */

    /* 0x14 */ Vector3 m_position;
    /* 0x20 */ float m_seconds;
};
CHECK_SIZEOF(SetLookAtPositionCommand, 0x24);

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

#endif
