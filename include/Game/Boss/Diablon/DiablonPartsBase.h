#ifndef GAME_BOSS_DIABLON_DIABLONPARTSBASE_H
#define GAME_BOSS_DIABLON_DIABLONPARTSBASE_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {

class Diablon;
class Executer;

namespace Parts {

/* Boss::Diablon::Parts::Action (class name from RTTI, with no bases): the message that 0x802D5F24
 * passes to the OnAction of every part below the part it is given. Derived classes such as
 * Parts::ActionMove (constructor 0x802D571C, TYPE_MOVE) store their kind in m_type (name
 * inferred). The destructor is at 0x802D4944. */
class Action {
  public:
    /* Action kinds sent through Executer::SendAction to PartsBase::OnAction (names inferred from
     * the behaviors that send them and the parts that handle them). An enum type: one signed byte
     * in the PS2 release (SLUS-21261: sb at 0x5BC634, signed lb at 0x62B980 in Beam::OnAction),
     * four bytes on GameCube; TYPE_NONE is an inferred negative sentinel giving the enum a signed
     * underlying type. */
    enum Type {
        TYPE_NONE = -1,
        TYPE_IDLE = 0,
        TYPE_MOVE = 1,
        TYPE_WIPE_START = 2,
        TYPE_WIPE_ATTACK = 3,
        TYPE_WIPE_END = 4,
        TYPE_BEAM_START = 5,
        TYPE_BEAM_AIM = 6,
        TYPE_BEAM_END = 7,
        TYPE_BOMB_START = 8,
        TYPE_BOMB_EXPLODE = 9,
        TYPE_BOMB_END = 10,
        TYPE_DAMAGE = 11,
        TYPE_DEFEAT_START = 12,
        TYPE_CONSUME_BEAM_CHARGE = 13,
        TYPE_CONSUME_BOMB_CHARGE = 14,
        TYPE_EVENT_INTRO = 15,
        TYPE_EVENT_TO_UNDER = 16,
        TYPE_EVENT_DEFEAT = 17
    };

    explicit Action(Type type) : m_type(type) {}
    virtual ~Action() {}

    /* 0x4 */ Type m_type;
};
CHECK_SIZEOF(Boss::Diablon::Parts::Action, 0x8);

/* Boss::Diablon::Parts::ActionMove (class name from RTTI, with Action as its only base): action
 * message with TYPE_MOVE carrying a move/turn direction (DIRECTION_APPROACH/RETREAT in
 * Behavior::Move, DIRECTION_TURN_RIGHT/LEFT in Behavior::Idle; member name inferred). Constructor
 * is 0x802D571C, destructor is 0x802D56C0. */
class ActionMove : public Action {
  public:
    /* Move/turn directions carried by ActionMove (names inferred from Behavior::Move and
     * Behavior::Idle). An enum type: one byte in the PS2 release (SLUS-21261: sb at 0x5BC3A0 and
     * 0x5BC3F4), four bytes on GameCube. */
    enum Direction {
        DIRECTION_APPROACH = 0,
        DIRECTION_RETREAT = 1,
        DIRECTION_TURN_RIGHT = 2,
        DIRECTION_TURN_LEFT = 3
    };

    explicit ActionMove(Direction direction) : Action(TYPE_MOVE), m_direction(direction) {}
    virtual ~ActionMove() {}

    /* 0x8 */ Direction m_direction;
};
CHECK_SIZEOF(Boss::Diablon::Parts::ActionMove, 0xC);

/* Boss::Diablon::Parts::ActionDamage (class name from RTTI, with Action as its only base): action
 * message with TYPE_DAMAGE carrying the damage of a hit, which Parts::Body sends when its damage
 * collider is hit and subtracts from the diablon's m_hp when it receives the action (member
 * name inferred). Constructor is 0x802D6414, destructor is 0x802D63B8. */
class ActionDamage : public Action {
  public:
    explicit ActionDamage(s32 damage) : Action(TYPE_DAMAGE), m_damage(damage) {}
    virtual ~ActionDamage() {}

    /* 0x8 */ s32 m_damage;
};
CHECK_SIZEOF(Boss::Diablon::Parts::ActionDamage, 0xC);

/* Boss::Diablon::Parts::PartsBase (class name from RTTI, with no bases): a part of the boss in a
 * tree of parts. The constructor (0x802D6180) appends the new part (detached, with m_next == 0) to
 * the end of parent's child list when parent is not null. The destructor (0x802D60B4) deletes the
 * children, each of which unlinks itself on destruction, then unlinks the part from m_parent when
 * m_parent is not null; a non-null m_parent must still list this part in its child chain, as the
 * unlink loop walks past null if that invariant is violated. Update (0x802D5F1C) and OnAction
 * (0x802D5F20) do nothing here; UpdateChildren (0x802D5FB0) and OnActionChildren (0x802D5F24) call
 * them recursively for every part below the receiver (with UpdateChildren deleting any child whose
 * m_finished is nonzero after updating its subtree). Callbacks invoked during UpdateChildren or
 * OnActionChildren must preserve the child and sibling links and nodes the walk will still visit.
 * Method and member names are inferred, and so are the parameters' pointer, reference and const
 * spellings. */
class PartsBase {
  public:
    /* Enumeration stored in field_0x1C (four bytes on GameCube; one byte at 0x1C in the PS2
     * release (SLUS-21261): cleared with sb at 0x5BCC24, set to 1 in Parts::Body, placing
     * m_finished at 0x1D and derived members at 0x20). */
    enum Field0x1C { FIELD_0X1C_0 = 0, FIELD_0X1C_1 = 1 };

    PartsBase(PartsBase *parent, const char *name, const boost::shared_ptr<Diablon> &diablon);
    virtual ~PartsBase();
    virtual void Update(float dt);
    virtual void OnAction(const Action &action);
    void UpdateChildren(float dt);
    void OnActionChildren(const Action &action);

    /* 0x04 */ boost::shared_ptr<Diablon> m_diablon;
    /* 0x0C */ const char *m_name; /* the derived class's name, for example "Bomb" */
    /* 0x10 */ PartsBase *m_parent;
    /* 0x14 */ PartsBase *m_child;   /* the first child */
    /* 0x18 */ PartsBase *m_next;    /* the next sibling */
    /* 0x1C */ Field0x1C field_0x1C; /* cleared by the constructor */
    /* Cleared by the constructor; set to 1 by Parts::Beam and Parts::Bomb in STATE_FINISHED so
     * UpdateChildren deletes the child. */
    /* 0x20 */ u8 m_finished;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the destructor deletes the children and unlinks the part from its parent, so a
     * memberwise copy would share the children and leave a part that its parent does not list.
     * Declared and not defined. */
    PartsBase(const PartsBase &);
    PartsBase &operator=(const PartsBase &);
};
CHECK_SIZEOF_GC(Boss::Diablon::Parts::PartsBase, 0x24);
CHECK_SIZEOF_PS2(Boss::Diablon::Parts::PartsBase, 0x20);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
