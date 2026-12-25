#ifndef GAME_NPCKNUCKLES_H
#define GAME_NPCKNUCKLES_H

#include "boost/weak_ptr.hpp"

class CharInfo;

namespace Player {
namespace Npc {
namespace Knuckles {

/* Creates the Knuckles non-player character, registers it and returns its character info
 * (name inferred; fn_80076218 calls it for CHARACTER_KNUCKLES). The allocation is unchecked:
 * when it fails, the creation reads through a null pointer before the result could be tested. */
boost::weak_ptr<CharInfo> Spawn();

} // namespace Knuckles
} // namespace Npc
} // namespace Player

#endif
