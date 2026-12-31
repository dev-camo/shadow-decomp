#ifndef GAME_PLAYER_PLAYERCONTROLAPPROACH_H
#define GAME_PLAYER_PLAYERCONTROLAPPROACH_H

#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerControl.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class Target;

namespace Player {
namespace Control {

/* Player::Control::InitializeArgsApproach (class name from RTTI): the arguments for Approach, 0x14
 * bytes. The constructor is defined in the class: its only copy (0x8009B470 in USA (GUPE8P)) is in
 * PlayerCommand.cpp, whose ApproachControlCommand is the only user. The destructor is the
 * implicit one; its copy (0x8009B400) and the vtable (0x80520D4C) are in that file as well. The
 * const reference and the member names are inferred (see Approach's members). */
class InitializeArgsApproach : public InitializeArgs {
  public:
    InitializeArgsApproach(ApproachControlCommand::Action action,
                           const boost::weak_ptr<Target> &target)
        : InitializeArgs(Type::Approach), m_action(action), m_target(target) {}

    /* 0x08 */ ApproachControlCommand::Action m_action;
    /* 0x0C */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(InitializeArgsApproach, 0x14);

/* Player::Control::Approach (class name from RTTI): the control that takes the player to a target
 * and then sends the player a command for it (see Update), 0x2C bytes. The names of the members are
 * inferred from that. */
class Approach : public ControlBase {
  public:
    Approach(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Approach();
    /* Takes the action and the target from args, which must be an InitializeArgsApproach (a
     * reference cast). When the target still exists, stores the target's character info in
     * m_targetInfo and as the touch filter of the player's m_charaColli. Clears m_time. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Clears the touch filter of the player's m_charaColli. */
    virtual void Finalize(Type::Id nextId);
    virtual void Update(float dt);

    /* Allocates an Approach for the player and constructs it only when the allocation succeeds;
     * returns the result, which is null when it fails (name inferred). The result type is that
     * of the base: the code at 0x800AED14-0x800AED80 passes this function's result and those of
     * the functions at 0x8009F9FC and 0x8009E324, which create the UserInput and Bukuu controls,
     * to the same shared pointer constructor (0x800AEDC8). */
    static ControlBase *Create(const boost::shared_ptr<PlayerBase> &player);

    /* "Approach", which the constructor passes to the base (name inferred). */
    static const char *s_name;

    /* What Update sends once the player has reached the target. */
    /* 0x14 */ ApproachControlCommand::Action m_action;
    /* 0x18 */ boost::weak_ptr<Target> m_target;
    /* 0x20 */ boost::weak_ptr<CharInfo> m_targetInfo;
    /* The sum of Update's arguments since Initialize, counting only the updates that get past the
     * checks of the target, its character info and the status bit OnGround (the others end the
     * control before the addition). */
    /* 0x28 */ float m_time;
};
CHECK_SIZEOF(Approach, 0x2C);

} // namespace Control
} // namespace Player

#endif
