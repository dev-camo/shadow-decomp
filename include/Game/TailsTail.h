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
 * unknown). */
class UnkTailImpl_8032D0FC;

/* Player::Npc::Tails::Tail (class name and Task base from RTTI): the task that carries the model
 * of Tails' tails; the Tails motion task creates it under itself. Method names other than Update
 * are placeholders keeping the USA (GUPE8P) addresses. Update, fn_8032CD30, fn_8032CD60 and
 * fn_8032CD90 forward to the object at 0x28 without checking it: the constructor stores a null
 * pointer there when that object's allocation fails, so they require a successful allocation
 * (fn_8032CDD8 is empty and does not use it). */
class Tail : public Task {
  public:
    /* Stores the task name "Tail" and creates the object at 0x28 for owner, which loads the model
     * with parameters (0x8032CED8). Requirements of that object: see UnkTailImpl_8032D0FC in
     * TailsTail.cpp. */
    Tail(Task *parent, const boost::shared_ptr<Npc> &owner,
         const Unk801A35ACParameters *parameters);
    virtual ~Tail();
    /* Places the model at the owner's motion node matrix and advances it by dt. */
    virtual void Update(float dt);

    /* Called by the Tails motion's UnkSlot14 and UnkSlot13; they pass the model, when it was
     * created, to fn_80063154 and fn_80063130 (behaviour not traced further). */
    void fn_8032CD30();
    void fn_8032CD60();
    /* When the model was created, passes it and arg to fn_80063258, then calls fn_8006327C on it.
     * The Tails motion passes a word of its motion-state table here (meaning unknown). */
    void fn_8032CD90(int arg);
    /* Does nothing. The Tails motion passes its list of objects here, as other motion files pass
     * theirs to the hand task; the parameter type follows that call. */
    void fn_8032CDD8(std::vector<void *> &objects);

    /* 0x28 */ boost::scoped_ptr<UnkTailImpl_8032D0FC> m_impl;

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
