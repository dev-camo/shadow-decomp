/* The effect launchers declared in EnemyDispCommon.h (behaviour from their bodies); original
 * filename unknown. They follow EnemyDispCommon's file in the DOL, after the template copies that
 * end that file, so they belong to a file of their own. Each creates one of the common effects with
 * the time scale g_gameState.frameTime.character.scale. */
#include "Game/EffectElement.h"
#include "Game/EffectLauncher.h"
#include "Game/EnemyDispCommon.h"
#include "Game/GameState.h"
#include "Game/fn_8040_vector_types.h"

boost::weak_ptr<Effect::System::EffectElement> fn_801A1F54(const Vector3 *position,
                                                           const Vector3 *vector, int id) {
    return LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, *position, vector, id,
                                   &g_gameState.frameTime.character.scale);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801A1F1C(const Vector3 *position, int id) {
    return fn_801A1F54(position, &g_zeroVector, id);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801A1ED8(const Matrix34 *matrix, int id) {
    return LaunchEffectAtMatrix(EFFECT_LAUNCHER_COMMON, matrix, id,
                                &g_gameState.frameTime.character.scale);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801A1E8C(const Vector3 *position,
                                                           const Vector3 *vector, int id) {
    return LaunchEffectFollowingTransform(EFFECT_LAUNCHER_COMMON, position, vector, id,
                                          &g_gameState.frameTime.character.scale);
}

boost::weak_ptr<Effect::System::EffectElement> fn_801A1E48(const Matrix34 *matrix, int id) {
    return LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, matrix, id,
                                       &g_gameState.frameTime.character.scale);
}
