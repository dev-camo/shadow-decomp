#ifndef GAME_PLAYERACTINGINPUT_H
#define GAME_PLAYERACTINGINPUT_H

#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"

class Task;
namespace Player {
class PlayerBase;
}

extern "C" {
/* Sets bit 0 of task->m_flags when task is an @unnamed@PlayerActingInput_cpp@::AccelerateInput
 * (dynamic_cast; behaviour from its body). */
void fn_80077360(Task *task);

/* Allocates and returns a new @unnamed@PlayerActingInput_cpp@::AccelerateInput child task under
 * parent for player, sending AccelerateInputCommand(direction, 4) each frame for up to duration
 * seconds (or until fn_800B7AD0 changes state). */
Task *fn_800773A4(Task *parent, const boost::weak_ptr<Player::PlayerBase> &player,
                  const Fn8040Vector3 &direction, float duration);
}

#endif
