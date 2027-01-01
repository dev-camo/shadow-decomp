#ifndef GAME_PLAYER_NPC_NPCFLYTYPE_H
#define GAME_PLAYER_NPC_NPCFLYTYPE_H

#include "boost/shared_ptr.hpp"

namespace Player {
namespace Control {
class Factory;
} // namespace Control
namespace Behavior {
class Factory;
} // namespace Behavior
namespace Npc {
class Npc;

namespace FlyType {
/* The "FlyType" factories that the flying NPC files create (names inferred; the class names come
 * from the RTTI of the vtables that the functions store). The result types are inferred from the
 * callers. The FlyType executer is declared in NpcFlyTypeExecuter.h. */
/* Returns a new Player::Npc::FlyType::FlyTypeControlFactory for npc. */
boost::shared_ptr<Control::Factory> CreateControlFactory(const boost::shared_ptr<Npc> &npc);
/* Returns a new Player::Npc::FlyType::FlyTypeBehaviorFactory for npc. */
boost::shared_ptr<Behavior::Factory> CreateBehaviorFactory(const boost::shared_ptr<Npc> &npc);
} // namespace FlyType

} // namespace Npc
} // namespace Player

#endif
