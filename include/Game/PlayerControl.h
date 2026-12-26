#ifndef GAME_PLAYERCONTROL_H
#define GAME_PLAYERCONTROL_H

#include "Game/PlayerBase.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Control {

/* The ids of the controls (see Player::Behavior::Type; the enumerators are inferred from the
 * classes). */
namespace Type {
enum Id {
    UserInput = 0,
    Approach,
    Npc,       /* the NPC decides for itself: NpcSonicType, NpcFlyType and Boss Sonic's ControlAI */
    NoControl, /* NpcNoControl */
    Restart, /* back to the player or the start: NpcRestartFollow and Boss Sonic's ControlRestart */
    Bukuu
};
} // namespace Type

/* Player::Control::InitializeArgs (class name from RTTI): what the player's controller is given to
 * change its control, 8 bytes. Its vtable (0x8051FC94 in USA (GUPE8P)) holds only the destructor.
 * The constructor and the destructor are defined in the class (inferred): the callers store the
 * vtable and the id themselves, and the destructor's only copy (0x8006D318) is in the first file in
 * the link that makes one. m_id is the id of the control to change to (name inferred): the
 * controller's ChangeControl passes it to slot 1 of its factory, which returns the new control, and
 * to Finalize of the control it replaces. InitializeArgsApproach's constructor passes 1, the id
 * that Player::Control::Approach gives its base, and Approach passes 0 when it is done. */
class InitializeArgs {
  public:
    InitializeArgs(Type::Id id) : m_id(id) {}
    virtual ~InitializeArgs() {}

    /* 0x4 */ Type::Id m_id;
};
CHECK_SIZEOF(InitializeArgs, 0x8);

/* Player::Control::ControlBase (class name from RTTI, no bases): the base of the player's controls
 * (Approach, Bukuu and UserInput in Player::Control and six other classes whose constructors call
 * this one), 0x14 bytes. The constructor (0x8009DCC0) is in PlayerControl.cpp. The destructor and
 * fn_8006D14C are defined in the class (inferred): their only copies, 0x8006D1A8 and 0x8006D14C,
 * and the vtable (0x8051FC40) are among the code and data of the NpcNoControl class (in an unnamed
 * namespace; its functions start at 0x8006D150), the first class in the link to use ControlBase.
 * The member names are inferred.
 *
 * The vtable leaves slots 1 to 3 pure. Initialize's name is inferred from the class of its argument
 * (see Player::Behavior::Behavior); slot 2 is named after Player::Control::Approach's
 * implementation. The controller's ChangeControl calls slot 2 of the control it replaces with the
 * id of the new arguments, and then Initialize of the new control with the m_id of the replaced
 * control (0 when there was none) and the arguments; the parameter types are inferred from those
 * two calls, and of the nine implementations of each only Approach's Initialize reads a parameter
 * (the arguments). Update's name is inferred: ControllerImpl::Update (0x8009F5D8) in the
 * controller's file calls it for the current control with the float that the player's pointer at
 * 0x60 refers to, and Approach adds that float to a time. No override of fn_8006D14C and no call to
 * it were found, so its parameters and result are unknown (declared with none). */
class ControlBase {
  public:
    /* Copies the shared pointer to 0x4 and stores the name and the id at 0xC and 0x10. Approach
     * passes its name, "Approach", and 1. */
    ControlBase(const boost::shared_ptr<PlayerBase> &player, const char *name, Type::Id id);
    virtual ~ControlBase() {}
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args) = 0;
    virtual void Finalize(Type::Id nextId) = 0;
    virtual void Update(float dt) = 0;
    virtual void fn_8006D14C() {}

    /* 0x04 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x0C */ const char *m_name;
    /* 0x10 */ Type::Id m_id;
};
CHECK_SIZEOF(ControlBase, 0x14);

/* Player::Control::Factory (class name from RTTI, no bases): what makes the player's controls. Its
 * vtable (0x80521DEC in USA (GUPE8P)) holds the destructor (0x800AEFEC) and one pure slot, named
 * after Player::Shadow::ShadowControl's implementation (0x800AECC8). The controller's
 * ControllerImpl::ChangeControl calls that slot with the id of the arguments it is given and makes
 * the result its current control, so the slot returns the new control for an id (parameter and
 * result types inferred from that call). The destructor is defined inline here; every subclass file
 * emits a weak copy, and the linked copy (0x800AEFEC) and the vtable come from
 * Game/PlayerShadowControl.cpp. */
class Factory {
  public:
    virtual ~Factory() {}
    virtual boost::shared_ptr<ControlBase> Create(Type::Id id) = 0;
};
CHECK_SIZEOF(Factory, 0x4);

} // namespace Control
} // namespace Player

#endif
