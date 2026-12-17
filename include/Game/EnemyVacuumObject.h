#ifndef GAME_ENEMYVACUUMOBJECT_H
#define GAME_ENEMYVACUUMOBJECT_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"

class Unk802CD448;
class VacuumCommand;

/* The function of EnemyVacuumObject.cpp (file name from the RTTI of its local class
 * @unnamed@EnemyVacuumObject_cpp@::CEnemyVacuumObject) that the enemies call when a VacuumCommand
 * pulls them in: it passes its arguments on to fn_8028D520, which creates a CEnemyVacuumObject
 * from the command, the model and flag, passes it position and rotation and starts a
 * VacuumObjectTask for it (behaviour from the bodies; name and parameter spellings inferred). */
extern "C" void fn_8028CFC4(VacuumCommand *command, const boost::shared_ptr<Unk802CD448> &model,
                            const Fn8040Vector3 *position, const UnkRotation3 *rotation, bool flag);

/* Returns -18, the rate per second at which EnemyVacuumBullet.cpp turns a thrown model's x angle
 * (behaviour from its body, which loads one constant; the angle is then wrapped by fn_8040E99C,
 * whose radian range is itself inferred). Name unknown. */
extern "C" float fn_8028CFBC();

#endif
