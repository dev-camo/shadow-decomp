#ifndef GAME_PLAYER_PLAYERCONTROL_H
#define GAME_PLAYER_PLAYERCONTROL_H

#include "Game/Player/PlayerBase.h"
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

/* Player::Control::InitializeArgs (class name from RTTI): what Controller::ChangeControl is given
 * to change the player's control, 8 bytes. InitializeArgsApproach adds what Approach needs. The
 * constructor and the destructor are defined in the class (inferred): the callers store the vtable
 * and the id themselves, and the destructor's only copy (0x8006D318 in USA (GUPE8P)) is in the
 * first file in the link that makes one. */
class InitializeArgs {
  public:
    InitializeArgs(Type::Id id) : m_id(id) {}
    virtual ~InitializeArgs() {}

    /* 0x4 */ Type::Id m_id; /* the control to change to (name inferred) */
};
CHECK_SIZEOF(InitializeArgs, 0x8);

/* Player::Control::ControlBase (class name from RTTI): the base of the player's controls, 0x14
 * bytes: Approach, Bukuu and UserInput in Player::Control and six classes of the NPCs and Boss
 * Sonic. A control decides what the player does and sends it the commands for that. The player's
 * Controller runs one of them at a time:
 * - Initialize starts the control, given the id of the one before it (Type::UserInput when there
 *   was none) and the arguments of the change. Only Approach's reads a parameter (the arguments).
 * - Update runs one frame.
 * - Finalize ends the control, given the id of the next one.
 * - fn_8006D14C is empty. Nothing overrides or calls it, so its purpose, its parameters and its
 *   result are unknown (declared with none).
 *
 * The names are inferred; those of the functions are the ones of Player::Behavior::Behavior. The
 * constructor is in PlayerControl.cpp. The destructor (0x8006D1A8 in USA (GUPE8P)) and fn_8006D14C
 * are defined in the class (inferred): their only copies are among the code of
 * NpcControlNoControl.cpp, the first file in the link that uses the class. */
class ControlBase {
  public:
    /* Stores the player, the name of the control ("Approach", for example) and its id. */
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

/* Player::Control::Factory (class name from RTTI): makes the player's controls. Create returns a
 * new control for an id, or a null pointer when the player has none for it (name inferred). The
 * destructor is defined in the class: its only copy (0x800AEFEC in USA (GUPE8P)) is among the code
 * of PlayerShadowControl.cpp, the first file in the link that needs it. */
class Factory {
  public:
    virtual ~Factory() {}
    virtual boost::shared_ptr<ControlBase> Create(Type::Id id) = 0;
};
CHECK_SIZEOF(Factory, 0x4);

} // namespace Control
} // namespace Player

#endif
