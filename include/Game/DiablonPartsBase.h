#ifndef GAME_DIABLONPARTSBASE_H
#define GAME_DIABLONPARTSBASE_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {

class Diablon;
struct UnkDiablonCtrl_802D9E4C;

namespace Parts {

/* Boss::Diablon::Parts::Action (class name from RTTI, with no bases): the message that 0x802D5F24
 * passes to the OnAction of every part below the part it is given. Derived classes such as
 * Parts::ActionMove (constructor 0x802D571C, kind 1) store their kind in m_type (name inferred).
 * The destructor is at 0x802D4944. */
class Action {
  public:
    explicit Action(s32 type) : m_type(type) {}
    virtual ~Action() {}

    /* 0x4 */ s32 m_type;
};
CHECK_SIZEOF(Boss::Diablon::Parts::Action, 0x8);

/* Boss::Diablon::Parts::ActionMove (class name from RTTI, with Action as its only base): action
 * message with kind 1 carrying a move/turn direction (0/1 in Behavior::Move, 2/3 in
 * Behavior::Idle; member name inferred). Constructor is 0x802D571C, destructor is 0x802D56C0. */
class ActionMove : public Action {
  public:
    explicit ActionMove(s32 direction) : Action(1), m_direction(direction) {}
    virtual ~ActionMove() {}

    /* 0x8 */ s32 m_direction;
};
CHECK_SIZEOF(Boss::Diablon::Parts::ActionMove, 0xC);

/* Boss::Diablon::Parts::ActionDamage (class name from RTTI, with Action as its only base): action
 * message with kind 11 carrying the damage of a hit, which Parts::Body sends when its damage
 * collider is hit and subtracts from the diablon's field_0xCC when it receives the action (member
 * name inferred). Constructor is 0x802D6414, destructor is 0x802D63B8. */
class ActionDamage : public Action {
  public:
    explicit ActionDamage(s32 damage) : Action(11), m_damage(damage) {}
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
 * field_0x20 is nonzero after updating its subtree). Callbacks invoked during UpdateChildren or
 * OnActionChildren must preserve the child and sibling links and nodes the walk will still visit.
 * Method and member names are inferred, and so are the parameters' pointer, reference and const
 * spellings. */
class PartsBase {
  public:
    PartsBase(PartsBase *parent, const char *name, const boost::shared_ptr<Diablon> &diablon);
    virtual ~PartsBase();
    virtual void Update(float dt);
    virtual void OnAction(const Action &action);
    void UpdateChildren(float dt);
    void OnActionChildren(const Action &action);

    /* 0x04 */ boost::shared_ptr<Diablon> m_diablon;
    /* 0x0C */ const char *m_name; /* the derived class's name, for example "Bomb" */
    /* 0x10 */ PartsBase *m_parent;
    /* 0x14 */ PartsBase *m_child; /* the first child */
    /* 0x18 */ PartsBase *m_next;  /* the next sibling */
    /* 0x1C */ u32 field_0x1C;     /* cleared by the constructor */
    /* Cleared by the constructor; Parts::Bomb stores 1 here in its last state. */
    /* 0x20 */ u8 field_0x20;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the destructor deletes the children and unlinks the part from its parent, so a
     * memberwise copy would share the children and leave a part that its parent does not list.
     * Declared and not defined. */
    PartsBase(const PartsBase &);
    PartsBase &operator=(const PartsBase &);
};
CHECK_SIZEOF(Boss::Diablon::Parts::PartsBase, 0x24);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
