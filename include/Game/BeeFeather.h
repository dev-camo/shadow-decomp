#ifndef GAME_BEEFEATHER_H
#define GAME_BEEFEATHER_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <vector>

namespace Player {
namespace Npc {

class Npc;

namespace Bee {

/* The 0x10-byte implementation object owned by Feather (0x8032D4C0 constructs it; type name
 * unknown). */
class UnkFeatherImpl_8032D4C0;

/* Player::Npc::Bee::Feather (class name and Task base from RTTI): the task that carries a model
 * for Bee; the Bee motion task creates it under itself. It has the shape of
 * Player::Npc::Tails::Tail (Game/TailsTail.cpp) without the parameters for the model and without
 * Tail's fn_8032CD90. Method names other than Update are placeholders keeping the USA (GUPE8P)
 * addresses. Update, fn_8032D15C and fn_8032D18C forward to the object at 0x28 without checking
 * it: the constructor stores a null pointer there when that object's allocation fails, so they
 * require a successful allocation (fn_8032D1BC is empty and does not use it). */
class Feather : public Task {
  public:
    /* Stores the task name "Feather" and creates the object at 0x28 for owner, which loads the
     * model (0x8032D2BC). Requirements of that object: see UnkFeatherImpl_8032D4C0 in
     * BeeFeather.cpp. */
    Feather(Task *parent, const boost::shared_ptr<Npc> &owner);
    virtual ~Feather();
    /* Places the model at the owner's motion node matrix and advances it by dt. */
    virtual void Update(float dt);

    /* Called by the Bee motion's UnkSlot14 and UnkSlot13; they pass the model, when it was
     * created, to fn_80063154 and fn_80063130 (behaviour not traced further). */
    void fn_8032D15C();
    void fn_8032D18C();
    /* Does nothing. The Bee motion passes its list of objects here, as it passes it to the hand
     * task; the parameter type follows that call. */
    void fn_8032D1BC(std::vector<void *> &objects);

    /* 0x28 */ boost::scoped_ptr<UnkFeatherImpl_8032D4C0> m_impl;

  private:
    /* Copying is disabled: Task's tree links and boost::scoped_ptr cannot be copied. Declared and
     * not defined. */
    Feather(const Feather &);
    Feather &operator=(const Feather &);
};
CHECK_SIZEOF(Feather, 0x30);

} // namespace Bee
} // namespace Npc
} // namespace Player

#endif
