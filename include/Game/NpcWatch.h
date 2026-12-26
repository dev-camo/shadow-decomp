#ifndef GAME_NPCWATCH_H
#define GAME_NPCWATCH_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
namespace Npc {
class Npc;
} // namespace Npc
} // namespace Player

extern "C" {
/* Creates an "NpcWatch::Watch" task (class name from the RTTI of the vtable that its constructor,
 * NpcWatch::Watch::Watch, stores; 0x30 bytes) for npc under parent and returns it, or null when the
 * allocation fails (placeholder name; behaviour from its body). The NPC files store the result in
 * the NPC's m_watchTask and pass it to CreatePlayerWaitTask as the parent of the wait task. */
Task *fn_80075E30(Task *parent, const boost::shared_ptr<Player::Npc::Npc> &npc);
}

#endif
