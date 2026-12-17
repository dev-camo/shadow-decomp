#ifndef GAME_ENEMYVACUUMBULLET_H
#define GAME_ENEMYVACUUMBULLET_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

class CharInfo;
class Unk802CD448;

/* The function of EnemyVacuumBullet.cpp (file name from the RTTI of its local class
 * @unnamed@EnemyVacuumBullet_cpp@::TEnemyVacuumBullet) that EnemyVacuumObject.cpp calls when it
 * throws a vacuumed enemy back out: it creates a TEnemyVacuumBullet, a ThrowObject that carries
 * the enemy's model from position with velocity, turned by angles (behaviour from its body;
 * parameter names inferred). */
extern "C" void fn_8028CD0C(const boost::weak_ptr<CharInfo> &owner,
                            const boost::shared_ptr<Unk802CD448> &model,
                            const Fn8040Vector3 &position, const Fn8040Vector3 &velocity,
                            const UnkRotation3 *angles);

#endif
