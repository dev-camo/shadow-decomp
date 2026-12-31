#ifndef GAME_PLAYER_NPC_NPCSONICTYPE_H
#define GAME_PLAYER_NPC_NPCSONICTYPE_H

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

namespace SonicType {
/* Returns a new Player::Npc::SonicType::SonicTypeControlFactory for npc (name inferred; class
 * name from RTTI). */
boost::shared_ptr<Control::Factory> CreateControlFactory(const boost::shared_ptr<Npc> &npc);
/* Returns a new Player::Npc::SonicType::SonicTypeBehaviorFactory for npc (name inferred; class
 * name from RTTI). */
boost::shared_ptr<Behavior::Factory> CreateBehaviorFactory(const boost::shared_ptr<Npc> &npc);
/* Creates a Player::Npc::SonicType::SonicTypeExecuter for npc under parent and returns it (name and
 * result type inferred). */
Executer *CreateExecuter(Task *parent, const boost::shared_ptr<Npc> &npc);
} // namespace SonicType

} // namespace Npc
} // namespace Player

#endif
