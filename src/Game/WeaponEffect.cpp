/* The weapons' effect helpers and the two hooks that WeaponDataStart and WeaponDataEnd call for
 * them. File name inferred from the alphabetical link order of the North American Xbox release (see
 * Game/Weapon.cpp), where the file stands between WeaponData.cpp and WeaponEggBazooka.cpp
 * (0x265AC0). The hooks fn_8005E300 and fn_8005E26C call the empty fn_8005E528 and fn_8005E524 (USA
 * (GUPE8P) 0x8005E314 and 0x8005E28C), so these belong to another file: the compiler expands an
 * empty function of the same file. That the effect helpers go with the two and not with the callers
 * is inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/WeaponEffect.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/EffectLauncher.h"
#include "Game/GameState.h"

void fn_8005E528(void) {}

void fn_8005E524(void) {}

const float *fn_8005E4B8(const boost::weak_ptr<CharInfo> &owner) {
    const float *result;
    if (!owner.expired()) {
        result = &owner.lock()->GetFrameTime()->scale;
    } else {
        result = &g_gameState.frameTime.play.scale;
    }
    return result;
}

boost::weak_ptr<Effect::System::EffectElement> fn_8005E468(const Matrix34 *matrix, int id,
                                                           const boost::weak_ptr<CharInfo> &owner) {
    return LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, matrix, id, fn_8005E4B8(owner));
}

boost::weak_ptr<Effect::System::EffectElement> fn_8005E418(const Matrix34 *matrix, int id,
                                                           const boost::weak_ptr<CharInfo> &owner) {
    return LaunchEffectAtMatrix(EFFECT_LAUNCHER_COMMON, matrix, id, fn_8005E4B8(owner));
}

boost::weak_ptr<Effect::System::EffectElement> fn_8005E3D0(int id,
                                                           const boost::weak_ptr<CharInfo> &owner) {
    return LaunchEffect(EFFECT_LAUNCHER_COMMON, id, fn_8005E4B8(owner));
}

boost::weak_ptr<Effect::System::EffectElement> fn_8005E374(EffectLauncherIndex launcher,
                                                           const Vector3 *position,
                                                           const Vector3 *direction, int id,
                                                           const boost::weak_ptr<CharInfo> &owner) {
    /* position must be non-null (unchecked, inferred precondition): LaunchEffectAtDirection takes
     * it by reference. */
    return LaunchEffectAtDirection(launcher, *position, direction, id, fn_8005E4B8(owner));
}

boost::weak_ptr<Effect::System::EffectElement> fn_8005E32C(const Vector3 &position,
                                                           const Vector3 &direction, int id,
                                                           const boost::weak_ptr<CharInfo> &owner) {
    return fn_8005E374(EFFECT_LAUNCHER_COMMON, &position, &direction, id, owner);
}
