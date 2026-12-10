#ifndef GAME_NPCSONICTYPE_H
#define GAME_NPCSONICTYPE_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
class Executer;
namespace Control {
class Factory;
} // namespace Control
namespace Behavior {
class Factory;
} // namespace Behavior
namespace Npc {
class Npc;
} // namespace Npc
} // namespace Player

/* The "SonicType" parts that the NPC files create (placeholder function names; the class names
 * come from the RTTI of the vtables that the functions they call store). The result types are
 * inferred from the callers. */
extern "C" {
/* Creates a Player::Npc::SonicType::SonicTypeExecuter task for npc under parent and returns it,
 * or null when the allocation fails. */
Player::Executer *fn_80072030(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &npc);
/* Returns a new Player::Npc::SonicType::SonicTypeControlFactory for npc. */
boost::shared_ptr<Player::Control::Factory>
fn_802970D8(const boost::shared_ptr<Player::Npc::Npc> &npc);
/* Returns a new Player::Npc::SonicType::SonicTypeBehaviorFactory for npc. */
boost::shared_ptr<Player::Behavior::Factory>
fn_80295DE4(const boost::shared_ptr<Player::Npc::Npc> &npc);
}

#endif
