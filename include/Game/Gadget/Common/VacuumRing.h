#ifndef GAME_GADGET_COMMON_VACUUMRING_H
#define GAME_GADGET_COMMON_VACUUMRING_H

#include "Game/Math/Geometry.h"

class CharCommand;

/* Creates a Ring (VacuumRing.cpp) for command at position and rotation and the task that keeps
 * it; givesScore says whether the collector gets points as well (function and header names
 * inferred). The RING gadget calls it when a VacuumCommand collects a ring, with the ring's
 * position and rotation and 1; ScatteringRing::OnCommand does so with a copy of the rotation and
 * the ring's givesScore.
 *
 * givesScore is bool because it reaches the bool member unconverted; the command must be a
 * VacuumCommand (the definition downcasts it without a check). */
void CreateVacuumRing(CharCommand *command, const Vector3 *position, const Angle3 *rotation,
                      bool givesScore);

#endif
