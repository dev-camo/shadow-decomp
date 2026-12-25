#ifndef GAME_TAILSTAIL_H
#define GAME_TAILSTAIL_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <vector>

struct Unk801A35ACParameters;

namespace Player {
namespace Npc {

class Npc;

namespace Tails {

/* The 0x10-byte implementation object owned by Tail (0x8032D0FC constructs it; type name
 * inferred). */
class TailImpl;

/* Player::Npc::Tails::Tail (class name and Task base from RTTI): the task that carries the model
 * of Tails' tails; the Tails motion task creates it under itself. Method names are inferred from
 * their bodies and WeaponModel calls. Update, Hide, Show and SetMotion forward to the object at
 * 0x28 without checking it: the constructor stores a null pointer there when that object's
 * allocation fails, so they require a successful allocation (CollectClumps is empty and does not
 * use it). */
class Tail : public Task {
  public:
    /* Stores the task name "Tail" and creates the object at 0x28 for owner, which loads the model
     * with parameters (0x8032CED8). Requirements of that object: see TailImpl in TailsTail.cpp. */
    Tail(Task *parent, const boost::shared_ptr<Npc> &owner,
         const Unk801A35ACParameters *parameters);
    virtual ~Tail();
    /* Places the model at the owner's motion node matrix and advances it by dt. */
    virtual void Update(float dt);

    /* Called by the Tails motion's UnkSlot14 and UnkSlot13; they hide and show the model
     * (WeaponModel::fn_80063154 and fn_80063130) when it was created (names inferred). */
    void Hide();
    void Show();
    /* When the model was created, requests motion (fn_80063258) and enables looping
     * (fn_8006327C). The Tails motion passes a word of its motion-state table here (name
     * inferred). */
    void SetMotion(int motion);
    /* Does nothing. The Tails motion passes its list of objects here, as other motion files pass
     * theirs to the hand task; the parameter type and name follow that call (name inferred). */
    void CollectClumps(std::vector<void *> &objects);

    /* 0x28 */ boost::scoped_ptr<TailImpl> m_impl;

  private:
    /* Copying is disabled: Task's tree links and boost::scoped_ptr cannot be copied. Declared and
     * not defined. */
    Tail(const Tail &);
    Tail &operator=(const Tail &);
};
CHECK_SIZEOF(Tail, 0x30);

} // namespace Tails
} // namespace Npc
} // namespace Player

#endif
