/* The effects of the weapons and the two functions that the hooks of WeaponDataStart and
 * WeaponDataEnd call for them. File name inferred from the alphabetical link order of the North
 * American Xbox release (see Weapon.cpp), where the file stands between WeaponData.cpp and
 * WeaponEggBazooka.cpp (0x265AC0). InitializeWeaponDataStart and FinalizeWeaponDataEnd call the
 * empty InitializeEffects and FinalizeEffects (USA (GUPE8P) 0x8005E314 and 0x8005E28C), so these
 * belong to another file: the compiler expands an empty function of the same file. That the
 * functions for the effects go with the two and not with their callers is inferred. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/GameState/GameState.h"

namespace Weapon {

void InitializeEffects() {}

void FinalizeEffects() {}

const float *GetTimeScaleSource(const boost::weak_ptr<CharInfo> &owner) {
    const float *result;
    if (!owner.expired()) {
        result = &owner.lock()->GetFrameTime()->scale;
    } else {
        result = &g_gameState.frameTime.play.scale;
    }
    return result;
}

boost::weak_ptr<Effect::System::EffectElement>
PlayEffectFollowing(const Matrix34 *matrix, int id, const boost::weak_ptr<CharInfo> &owner) {
    return LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, matrix, id,
                                       GetTimeScaleSource(owner));
}

boost::weak_ptr<Effect::System::EffectElement> PlayEffect(const Matrix34 *matrix, int id,
                                                          const boost::weak_ptr<CharInfo> &owner) {
    return LaunchEffectAtMatrix(EFFECT_LAUNCHER_COMMON, matrix, id, GetTimeScaleSource(owner));
}

boost::weak_ptr<Effect::System::EffectElement>
CreateEffect(int id, const boost::weak_ptr<CharInfo> &owner) {
    return LaunchEffect(EFFECT_LAUNCHER_COMMON, id, GetTimeScaleSource(owner));
}

boost::weak_ptr<Effect::System::EffectElement> PlayEffect(EffectLauncherIndex launcher,
                                                          const Vector3 *position,
                                                          const Vector3 *direction, int id,
                                                          const boost::weak_ptr<CharInfo> &owner) {
    return LaunchEffectAtDirection(launcher, *position, direction, id, GetTimeScaleSource(owner));
}

boost::weak_ptr<Effect::System::EffectElement> PlayEffect(const Vector3 &position,
                                                          const Vector3 &direction, int id,
                                                          const boost::weak_ptr<CharInfo> &owner) {
    return PlayEffect(EFFECT_LAUNCHER_COMMON, &position, &direction, id, owner);
}

} // namespace Weapon
