#ifndef GAME_PLAYER_NPC_NPCBEEFEATHER_H
#define GAME_PLAYER_NPC_NPCBEEFEATHER_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <vector>

namespace Player {
namespace Npc {

class Npc;

namespace Bee {

/* The 0x10-byte implementation object owned by Feather (0x8032D4C0 constructs it; type name
 * inferred). */
class FeatherImpl;

/* Player::Npc::Bee::Feather (class name and Task base from RTTI): the task that carries a model for
 * Bee; the Bee motion task creates it under itself. It has the shape of Player::Npc::Tails::Tail
 * (NpcTailsTail.cpp) without the parameters for the model and without Tail::SetMotion. Method names
 * are inferred from their bodies and WeaponModel calls. Update, Hide and Show forward to the object
 * at 0x28 without checking it: the constructor stores a null pointer there when that object's
 * allocation fails, so they require a successful allocation (CollectClumps is empty and does not
 * use it). */
class Feather : public Task {
  public:
    /* Stores the task name "Feather" and creates the object at 0x28 for owner, which loads the
     * model (0x8032D2BC). Requirements of that object: see FeatherImpl in NpcBeeFeather.cpp. */
    Feather(Task *parent, const boost::shared_ptr<Npc> &owner);
    virtual ~Feather();
    /* Places the model at the owner's motion node matrix and advances it by dt. */
    virtual void Update(float dt);

    /* Hide or show the model, if there is one (names inferred). The Hide and Show of the motion
     * call them. */
    void Hide();
    void Show();
    /* Does nothing. The Bee motion passes its list of objects here, as it passes it to the hand
     * task; the parameter type and name follow that call (name inferred). */
    void CollectClumps(std::vector<void *> &objects);

    /* 0x28 */ boost::scoped_ptr<FeatherImpl> m_impl;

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
