#ifndef GAME_PLAYERCONTROLCOMMANDS_H
#define GAME_PLAYERCONTROLCOMMANDS_H

#include "Game/CharCommand.h"
#include "Game/UnkHandle_800ABCE8.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class Target;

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

} // namespace Player

#endif
