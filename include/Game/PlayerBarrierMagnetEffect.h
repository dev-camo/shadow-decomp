#ifndef GAME_PLAYERBARRIERMAGNETEFFECT_H
#define GAME_PLAYERBARRIERMAGNETEFFECT_H

#include "boost/shared_ptr.hpp"

class Task;
namespace Player {
class PlayerBase;
}

extern "C" {
/* Factory for MagnetEffect (USA (GUPE8P) 0x8034064C). Allocates and attaches a new MagnetEffect
 * task under parent; caller owns the task via the Task tree (returns null on allocation failure).
 * Requires player and player->field_0x60 to be non-null before the task is updated. */
Task *fn_8034064C(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
}

#endif
