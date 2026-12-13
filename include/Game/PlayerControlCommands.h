#ifndef GAME_PLAYERCONTROLCOMMANDS_H
#define GAME_PLAYERCONTROLCOMMANDS_H

#include "Game/CharCommand.h"
#include "Game/UnkHandle_800ABCE8.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class PickupCharInfo;
class Target;

namespace Vehicle {
class TVehicleBase;
}

/* Commands that the player's controls (Player::Control) and its controller (Player::Controller)
 * send to their own player; the commands that gadgets send are in Game/PlayerCommands.h. Class
 * names are from RTTI, with Player::PlayerCommand as their base. As in that header, each class
 * declares the overrides that its original vtable holds, under CharCommand's placeholder names,
 * and the destructors and vtables are defined elsewhere (except CancelUseWeaponCommand's, see
 * there). The constructors are defined in their classes: the original has
 * one copy of each after the first function in the link that constructs the command, and none is
 * expanded at its uses, because each calls the inline constructor of its base class. The
 * addresses below are those of USA (GUPE8P). */

namespace Player {

/* Player::TurnOverCommand (class name from the RTTI of its vtable at 0x8052112C); the destructor
 * (0x8009D1FC) and the vtable are elsewhere. The constructor passes 0x11F and arg1 to the base
 * constructor and copies the weak pointer to 0x14. It is defined in the class: its only copy
 * (0x8009E0C4) follows Player::Control::Approach's Update, its only caller, which passes its own
 * weak pointer member and 2. When fn_8009CC30 gives a player for the receiver, the handler
 * (0x8009AF40) passes a Player::Behavior::InitializeArgsTurnOver that it builds from the weak
 * pointer to fn_800A7F14 of the player's object at 0x22C and sets bit 1 of the command's flags.
 * The member's name is inferred. */
class TurnOverCommand : public PlayerCommand {
  public:
    TurnOverCommand(const boost::weak_ptr<Target> &target, int arg1)
        : PlayerCommand(0x11F, arg1), m_target(target) {}
    virtual ~TurnOverCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009AF40 */

    /* 0x14 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(TurnOverCommand, 0x1C);

/* Player::PickupObjectCommand (class name from the RTTI of its vtable at 0x80521184); the
 * destructor (0x8009D2D4) and the vtable are elsewhere. The constructor passes 0x11D and arg1 to
 * the base constructor and copies the weak pointer to 0x14. It is defined in the class: its only
 * copy (0x8009E114) follows TurnOverCommand's after Player::Control::Approach's Update, its only
 * caller. Its handler (0x8009B200) does what TurnOverCommand's does with a
 * Player::Behavior::InitializeArgsPickupObject. The member's name is inferred. */
class PickupObjectCommand : public PlayerCommand {
  public:
    PickupObjectCommand(const boost::weak_ptr<Target> &target, int arg1)
        : PlayerCommand(0x11D, arg1), m_target(target) {}
    virtual ~PickupObjectCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B200 */

    /* 0x14 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(PickupObjectCommand, 0x1C);

/* Player::GrindCommand (class name from the RTTI of its vtable at 0x805213C0); the destructor
 * (0x8009D7EC) and the vtable are elsewhere. The constructor passes 0x10D and arg1 to the base
 * constructor and copies the handle to 0x14. Its only copy (0x8009F7E4) follows
 * CancelUseWeaponCommand's, after the update of the Player::Controller file's state, its only
 * caller, which sends it with the state's handle and 2 when fn_8009F29C returns true and
 * fn_800ABB48 returns 2 or 3 for that handle. The member's name is inferred. */
class GrindCommand : public PlayerCommand {
  public:
    GrindCommand(const UnkHandle_800ABCE8 &handle, int arg1)
        : PlayerCommand(0x10D, arg1), m_handle(handle) {}
    virtual ~GrindCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C38C */

    /* 0x14 */ UnkHandle_800ABCE8 m_handle;
};
CHECK_SIZEOF(GrindCommand, 0x1C);

/* Player::SetLoopPathCommand (class name from the RTTI of its vtable at 0x805213EC); the
 * destructor (0x8009D858) and the vtable are elsewhere. The constructor passes 0x10C and arg1 to
 * the base constructor and copies the handle to 0x14. Its only copy (0x8009F834) follows
 * GrindCommand's, after the same update, its only caller, which sends it with the state's handle
 * and 2 when fn_8009F29C returns true and fn_800ABB48 returns 1 for that handle. The member's
 * name is inferred. */
class SetLoopPathCommand : public PlayerCommand {
  public:
    SetLoopPathCommand(const UnkHandle_800ABCE8 &handle, int arg1)
        : PlayerCommand(0x10C, arg1), m_handle(handle) {}
    virtual ~SetLoopPathCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C4EC */

    /* 0x14 */ UnkHandle_800ABCE8 m_handle;
};
CHECK_SIZEOF(SetLoopPathCommand, 0x1C);

/* Player::CancelUseWeaponCommand (class name from the RTTI of its vtable at 0x805216FC). The
 * constructor passes 0x116 and arg1 to the base constructor; it stores nothing else. Its only copy
 * (0x8009F7A0) directly follows the update of the Player::Controller file's state, its only
 * caller, which sends it with 2. The destructor is the implicit one: its copy (0x8009F9A0) and the
 * vtable are in the Player::Controller file. The vtable keeps CharCommand's fn_801D9CFC and
 * fn_801D9CB0 and PlayerCommand's fn_801D9CA8. */
class CancelUseWeaponCommand : public PlayerCommand {
  public:
    CancelUseWeaponCommand(int arg1) : PlayerCommand(0x116, arg1) {}
};
CHECK_SIZEOF(CancelUseWeaponCommand, 0x14);

/* Player::StartAttackCommand (id 0x102; class name from RTTI of vtable 0x8052154C in USA
 * (GUPE8P)). The destructor (0x8009DB58) and handler (0x8009C9F0) are defined elsewhere; the
 * inline constructor's kept copy is at 0x8006ED90. */
class StartAttackCommand : public PlayerCommand {
  public:
    StartAttackCommand(int arg1) : PlayerCommand(0x102, arg1) {}
    virtual ~StartAttackCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C9F0 */
};
CHECK_SIZEOF(StartAttackCommand, 0x14);

/* Player::EndAttackCommand (id 0x103; class name from RTTI of vtable 0x80521520). The destructor
 * (0x8009DAFC) and handler (0x8009C9E0) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A21A4. */
class EndAttackCommand : public PlayerCommand {
  public:
    EndAttackCommand(int arg1) : PlayerCommand(0x103, arg1) {}
    virtual ~EndAttackCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C9E0 */
};
CHECK_SIZEOF(EndAttackCommand, 0x14);

/* Player::EndJumpCommand (id 0x105; class name from RTTI of vtable 0x8051FD28). The inline
 * constructor's kept copy is at 0x8006FED8 and the implicit destructor's copy is at 0x80070404. */
class EndJumpCommand : public PlayerCommand {
  public:
    EndJumpCommand(int arg1) : PlayerCommand(0x105, arg1) {}
};
CHECK_SIZEOF(EndJumpCommand, 0x14);

/* Player::EndActionCommand (id 0x107; class name from RTTI of vtable 0x8052149C). The destructor
 * (0x8009D9E8) and handler (0x8009C7BC) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A2160. */
class EndActionCommand : public PlayerCommand {
  public:
    EndActionCommand(int arg1) : PlayerCommand(0x107, arg1) {}
    virtual ~EndActionCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C7BC */
};
CHECK_SIZEOF(EndActionCommand, 0x14);

/* Player::JumpDashCommand (id 0x108; class name from RTTI of vtable 0x805217B8). Its inline
 * constructor (0x800A10C0), implicit destructor (0x800A24C8), and vtable are in
 * PlayerControlUserInput.cpp. */
class JumpDashCommand : public PlayerCommand {
  public:
    JumpDashCommand(int arg1) : PlayerCommand(0x108, arg1) {}
};
CHECK_SIZEOF(JumpDashCommand, 0x14);

/* Player::SlidingCommand (id 0x109; class name from RTTI of vtable 0x80521470). The destructor
 * (0x8009D98C) and handler (0x8009C714) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A1148. */
class SlidingCommand : public PlayerCommand {
  public:
    SlidingCommand(int arg1) : PlayerCommand(0x109, arg1) {}
    virtual ~SlidingCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C714 */
};
CHECK_SIZEOF(SlidingCommand, 0x14);

/* Player::HomingAttackCommand (id 0x10A; class name from RTTI of vtable 0x80521444). The
 * destructor (0x8009D920) and handler (0x8009C59C) are defined elsewhere; the inline
 * constructor's kept copy is at 0x8006FE88. Member name inferred. */
class HomingAttackCommand : public PlayerCommand {
  public:
    HomingAttackCommand(const boost::weak_ptr<Target> &target, int arg1)
        : PlayerCommand(0x10A, arg1), m_target(target) {}
    virtual ~HomingAttackCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C59C */

    /* 0x14 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(HomingAttackCommand, 0x1C);

/* Player::SpinDashCommand (id 0x10E; class name from RTTI of vtable 0x80521394). The destructor
 * (0x8009D790) and handler (0x8009C2E4) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A1104. */
class SpinDashCommand : public PlayerCommand {
  public:
    SpinDashCommand(int arg1) : PlayerCommand(0x10E, arg1) {}
    virtual ~SpinDashCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C2E4 */
};
CHECK_SIZEOF(SpinDashCommand, 0x14);

/* Player::DarkSpinCommand (id 0x10F; class name from RTTI of vtable 0x80521368). The destructor
 * (0x8009D724) and handler (0x8009C184) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A11D0. Member name inferred. */
class DarkSpinCommand : public PlayerCommand {
  public:
    DarkSpinCommand(const UnkHandle_800ABCE8 &handle, int arg1)
        : PlayerCommand(0x10F, arg1), m_handle(handle) {}
    virtual ~DarkSpinCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C184 */

    /* 0x14 */ UnkHandle_800ABCE8 m_handle;
};
CHECK_SIZEOF(DarkSpinCommand, 0x1C);

/* Player::LightDashCommand (id 0x110; class name from RTTI of vtable 0x8052133C). The destructor
 * (0x8009D6C8) and handler (0x8009C0DC) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A118C. */
class LightDashCommand : public PlayerCommand {
  public:
    LightDashCommand(int arg1) : PlayerCommand(0x110, arg1) {}
    virtual ~LightDashCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009C0DC */
};
CHECK_SIZEOF(LightDashCommand, 0x14);

/* Player::ChaosBlastCommand (id 0x113; class name from RTTI of vtable 0x805212B8). The destructor
 * (0x8009D588) and handler (0x8009BCD8) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A12F8. */
class ChaosBlastCommand : public PlayerCommand {
  public:
    ChaosBlastCommand(int arg1) : PlayerCommand(0x113, arg1) {}
    virtual ~ChaosBlastCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009BCD8 */
};
CHECK_SIZEOF(ChaosBlastCommand, 0x14);

/* Player::ChaosControlCommand (id 0x114; class name from RTTI of vtable 0x8052128C). The
 * destructor (0x8009D52C) and handler (0x8009BC30) are defined elsewhere; the inline
 * constructor's kept copy is at 0x800A12B4. */
class ChaosControlCommand : public PlayerCommand {
  public:
    ChaosControlCommand(int arg1) : PlayerCommand(0x114, arg1) {}
    virtual ~ChaosControlCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009BC30 */
};
CHECK_SIZEOF(ChaosControlCommand, 0x14);

/* Player::StartUseWeaponCommand (id 0x115; class name from RTTI of vtable 0x80521760). Its inline
 * constructor (0x800A1380), implicit destructor (0x800A2410), and vtable are in
 * PlayerControlUserInput.cpp. */
class StartUseWeaponCommand : public PlayerCommand {
  public:
    StartUseWeaponCommand(int arg1) : PlayerCommand(0x115, arg1) {}
};
CHECK_SIZEOF(StartUseWeaponCommand, 0x14);

/* Player::EndUseWeaponCommand (id 0x117; class name from RTTI of vtable 0x8052178C). Its inline
 * constructor (0x800A133C), implicit destructor (0x800A246C), and vtable are in
 * PlayerControlUserInput.cpp. */
class EndUseWeaponCommand : public PlayerCommand {
  public:
    EndUseWeaponCommand(int arg1) : PlayerCommand(0x117, arg1) {}
};
CHECK_SIZEOF(EndUseWeaponCommand, 0x14);

/* Player::PickupWeaponCommand (id 0x118; class name from RTTI of vtable 0x80521260). The
 * destructor (0x8009D4C0) and handler (0x8009B9CC) are defined elsewhere; the inline
 * constructor's kept copy is at 0x800A0F78. Member name inferred. */
class PickupWeaponCommand : public PlayerCommand {
  public:
    PickupWeaponCommand(const boost::weak_ptr<CharInfo> &weapon, int arg1)
        : PlayerCommand(0x118, arg1), m_weapon(weapon) {}
    virtual ~PickupWeaponCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B9CC */

    /* 0x14 */ boost::weak_ptr<CharInfo> m_weapon;
};
CHECK_SIZEOF(PickupWeaponCommand, 0x1C);

/* Player::CastWeaponCommand (id 0x119; class name from RTTI of vtable 0x80521234). The destructor
 * (0x8009D464) and handler (0x8009B810) are defined elsewhere; the inline constructor's kept copy
 * is at 0x800A1270. */
class CastWeaponCommand : public PlayerCommand {
  public:
    CastWeaponCommand(int arg1) : PlayerCommand(0x119, arg1) {}
    virtual ~CastWeaponCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B810 */
};
CHECK_SIZEOF(CastWeaponCommand, 0x14);

/* Player::ApproachControlCommand (id 0x11C; class name from RTTI of vtable 0x805211B0). The
 * destructor (0x8009D340) and handler (0x8009B360) are defined elsewhere; the inline
 * constructor's kept copy is at 0x800A1064. Member names inferred. */
class ApproachControlCommand : public PlayerCommand {
  public:
    ApproachControlCommand(int mode, const boost::weak_ptr<Target> &target, int arg2)
        : PlayerCommand(0x11C, arg2), m_mode(mode), m_target(target) {}
    virtual ~ApproachControlCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B360 */

    /* 0x14 */ int m_mode;
    /* 0x18 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(ApproachControlCommand, 0x20);

/* Player::ThrowCommand (id 0x11E; class name from RTTI of vtable 0x80521158; distinct from global
 * ThrowCommand id 0x13 in Game/PlayerCommands.h). The destructor (0x8009D268) and handler
 * (0x8009B0A0) are defined elsewhere; the inline constructor's kept copy is at 0x800A1220. Member
 * name inferred. */
class ThrowCommand : public PlayerCommand {
  public:
    ThrowCommand(const boost::weak_ptr<PickupCharInfo> &pickup, int arg1)
        : PlayerCommand(0x11E, arg1), m_pickup(pickup) {}
    virtual ~ThrowCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009B0A0 */

    /* 0x14 */ boost::weak_ptr<PickupCharInfo> m_pickup;
};
CHECK_SIZEOF(ThrowCommand, 0x1C);

/* Player::GetOnVehicleCommand (id 0x123; class name from RTTI of vtable 0x805210A8). Its
 * constructor (0x8009AC80), destructor (0x8009AC14), and handler (0x8009AA74) are defined
 * elsewhere. Member name inferred. */
class GetOnVehicleCommand : public PlayerCommand {
  public:
    GetOnVehicleCommand(const boost::weak_ptr<Vehicle::TVehicleBase> &vehicle, int arg1);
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
    StartParallelMoveCommand(int arg1) : PlayerCommand(0x124, arg1) {}
    virtual ~StartParallelMoveCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A9F4 */
};
CHECK_SIZEOF(StartParallelMoveCommand, 0x14);

/* Player::EndParallelMoveCommand (id 0x125; class name from RTTI of vtable 0x80521050). The
 * destructor (0x8009D08C) and handler (0x8009A974) are defined elsewhere; the inline
 * constructor's kept copy is at 0x800A21E8. */
class EndParallelMoveCommand : public PlayerCommand {
  public:
    EndParallelMoveCommand(int arg1) : PlayerCommand(0x125, arg1) {}
    virtual ~EndParallelMoveCommand();
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver); /* 0x8009A974 */
};
CHECK_SIZEOF(EndParallelMoveCommand, 0x14);

} // namespace Player

#endif
