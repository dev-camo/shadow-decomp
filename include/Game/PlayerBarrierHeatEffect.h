#ifndef GAME_PLAYERBARRIERHEATEFFECT_H
#define GAME_PLAYERBARRIERHEATEFFECT_H

#include "boost/shared_ptr.hpp"

class Task;
namespace Player {
class PlayerBase;

/* Factory for HeatEffect (name and namespace inferred; USA (GUPE8P) 0x8033FBA0). Allocates and
 * attaches a new HeatEffect task to parent via Task(parent); caller owns the task via the Task
 * tree (returns null on outer task allocation failure). When allocation succeeds, requires player,
 * player->field_0x254, and WorldSingleton::Instance() to be non-null, requires probe creation via
 * fn_800C7EA8 to succeed (the constructor dereferences the returned probe immediately), and
 * requires player->field_0x248 to be non-null whenever m_attack.lock() succeeds. */
Task *CreateBarrierHeatEffect(Task *parent, const boost::shared_ptr<PlayerBase> &player);
} // namespace Player

#endif
