#ifndef GAME_ENEMY_ENEMYVACUUMBULLET_H
#define GAME_ENEMY_ENEMYVACUUMBULLET_H

#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

class CharInfo;
class EnemyRender;

/* Creates a TEnemyVacuumBullet (EnemyVacuumBullet.cpp, file name from the RTTI of its local class
 * @unnamed@EnemyVacuumBullet_cpp@::TEnemyVacuumBullet), a ThrowObject that carries a vacuumed
 * enemy's model from position with velocity, turned by angles (behaviour from its body; function
 * and parameter names inferred; 5-argument cdecl free function in the North American Xbox release
 * at 0xCE9C0, caller 0xCEAB3 cleans 0x14 bytes). */
void CreateEnemyVacuumBullet(const boost::weak_ptr<CharInfo> &owner,
                             const boost::shared_ptr<EnemyRender> &model, const Vector3 &position,
                             const Vector3 &velocity, const Angle3 *angles);

#endif
