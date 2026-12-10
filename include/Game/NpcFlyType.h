#ifndef GAME_NPCFLYTYPE_H
#define GAME_NPCFLYTYPE_H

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
} // namespace Npc
} // namespace Player

/* The "FlyType" factories that the NPC files create (placeholder function names; the class names
 * come from the RTTI of the vtables that the functions they call store). The result types are
 * inferred from the callers. The FlyType executer is declared in Game/FlyTypeExecuter.h. */
extern "C" {
/* Returns a new Player::Npc::FlyType::FlyTypeControlFactory for npc. */
boost::shared_ptr<Player::Control::Factory>
fn_8029642C(const boost::shared_ptr<Player::Npc::Npc> &npc);
/* Returns a new Player::Npc::FlyType::FlyTypeBehaviorFactory for npc. */
boost::shared_ptr<Player::Behavior::Factory>
fn_80296A90(const boost::shared_ptr<Player::Npc::Npc> &npc);
}

#endif
