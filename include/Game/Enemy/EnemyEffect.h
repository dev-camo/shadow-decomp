#ifndef GAME_ENEMY_ENEMYEFFECT_H
#define GAME_ENEMY_ENEMYEFFECT_H

#include "boost/weak_ptr.hpp"

struct Matrix34;
struct Vector3;

namespace Effect {
namespace System {
class EffectElement;
} // namespace System
} // namespace Effect

/* Enemy and boss effects use the common launcher and the character time scale. The returned weak
 * pointer can be empty. Names and parameter types are inferred. */

/* These effects keep their source pointers. The worm's breath follows a model frame.
 * BkWingLargeAirCutter supplies its position and angles for its trail. */
boost::weak_ptr<Effect::System::EffectElement>
LaunchEnemyEffectFollowingMatrix(const Matrix34 *matrix, int id);
boost::weak_ptr<Effect::System::EffectElement>
LaunchEnemyEffectFollowingTransform(const Vector3 *position, const Vector3 *rotation, int id);

/* LaunchEnemyEffectAtMatrix copies the matrix when the effect starts. */
boost::weak_ptr<Effect::System::EffectElement> LaunchEnemyEffectAtMatrix(const Matrix34 *matrix,
                                                                         int id);
/* LaunchEnemyEffectAtDirection turns the effect to face the opposite of direction.
 * LaunchEnemyEffectAtPosition passes the zero vector for direction. */
boost::weak_ptr<Effect::System::EffectElement>
LaunchEnemyEffectAtDirection(const Vector3 &position, const Vector3 *direction, int id);
boost::weak_ptr<Effect::System::EffectElement> LaunchEnemyEffectAtPosition(const Vector3 &position,
                                                                           int id);

#endif
