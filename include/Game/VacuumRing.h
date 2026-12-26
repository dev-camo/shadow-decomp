#ifndef GAME_VACUUMRING_H
#define GAME_VACUUMRING_H

#include "Game/fn_8040_vector_types.h"

class CharCommand;

/* Creates a Ring (Game/VacuumRing.cpp) for command at position and rotation and the task that
 * keeps it; arg3 sets the ring's field_0x14 (function and header names inferred). The RING gadget
 * calls it when a command with the id 0x14 collects a ring, with the ring's position and rotation
 * and 1; ScatteringRing::OnCommand does so with a copy of the rotation and the ring's field_0x34
 * (0 or 1).
 *
 * arg3 is bool because it reaches the bool member unconverted; the command must be a
 * VacuumCommand (the definition downcasts it without a check). */
void CreateVacuumRing(CharCommand *command, const Vector3 *position, const UnkRotation3 *rotation,
                      bool arg3);

#endif
