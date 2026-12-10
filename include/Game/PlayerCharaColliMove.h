#ifndef GAME_PLAYERCHARACOLLIMOVE_H
#define GAME_PLAYERCHARACOLLIMOVE_H

#include "boost/shared_ptr.hpp"

class Task;

namespace Player {
class PlayerBase;
} // namespace Player

extern "C" {
/* Creates a Player::CharaColliMove task (class name from the RTTI of the vtable its constructor,
 * fn_80094B18, stores) for player under parent (placeholder name; behaviour from its body). The
 * result is not kept. */
void fn_80094088(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
}

#endif
