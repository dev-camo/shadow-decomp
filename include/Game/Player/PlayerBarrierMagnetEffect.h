#ifndef GAME_PLAYER_PLAYERBARRIERMAGNETEFFECT_H
#define GAME_PLAYER_PLAYERBARRIERMAGNETEFFECT_H

#include "boost/shared_ptr.hpp"

class Task;
namespace Player {
class PlayerBase;

/* Factory for MagnetEffect (name and namespace inferred; USA (GUPE8P) 0x8034064C). Allocates and
 * attaches a new MagnetEffect task under parent; caller owns the task via the Task tree (returns
 * null on allocation failure). Requires player and player->m_frameTime to be non-null before the
 * task is updated. */
Task *CreateBarrierMagnetEffect(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Player

#endif
