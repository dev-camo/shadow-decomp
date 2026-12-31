/* These functions follow the last template copies in EnemyDispCommon.cpp and precede
 * EnemyManager.cpp. The file name is inferred from that order and the calls below. */
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Geometry.h"

using Effect::System::EffectElement;

boost::weak_ptr<EffectElement> LaunchEnemyEffectAtDirection(const Vector3 &position,
                                                            const Vector3 *direction, int id) {
    return LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, position, direction, id,
                                   &g_gameState.frameTime.character.scale);
}

boost::weak_ptr<EffectElement> LaunchEnemyEffectAtPosition(const Vector3 &position, int id) {
    return LaunchEnemyEffectAtDirection(position, &g_zeroVector, id);
}

boost::weak_ptr<EffectElement> LaunchEnemyEffectAtMatrix(const Matrix34 *matrix, int id) {
    return LaunchEffectAtMatrix(EFFECT_LAUNCHER_COMMON, matrix, id,
                                &g_gameState.frameTime.character.scale);
}

boost::weak_ptr<EffectElement>
LaunchEnemyEffectFollowingTransform(const Vector3 *position, const Vector3 *rotation, int id) {
    return LaunchEffectFollowingTransform(EFFECT_LAUNCHER_COMMON, position, rotation, id,
                                          &g_gameState.frameTime.character.scale);
}

boost::weak_ptr<EffectElement> LaunchEnemyEffectFollowingMatrix(const Matrix34 *matrix, int id) {
    return LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, matrix, id,
                                       &g_gameState.frameTime.character.scale);
}
