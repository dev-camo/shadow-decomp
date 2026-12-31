#ifndef GAME_WEAPON_WEAPONEFFECT_H
#define GAME_WEAPON_WEAPONEFFECT_H

#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectLauncherIndex.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"

/* The effects of the weapons and their bullets, which run in the time of the weapon's owner. The
 * names are inferred. */
namespace Weapon {

/* Prepare and release what the functions below need; both do nothing. The hooks of WeaponDataStart
 * and WeaponDataEnd call them beside InitializeTable and FinalizeTable (Weapon.h). */
void InitializeEffects();
void FinalizeEffects();

/* The time scale for the effects of owner: that of its CharInfo::m_frameTime, which must not be
 * null, or of g_gameState.frameTime.play when owner no longer exists. An effect reads the scale
 * through this pointer at every update and does not keep the owner alive, so it must not outlive a
 * frame time that goes with its owner. */
const float *GetTimeScaleSource(const boost::weak_ptr<CharInfo> &owner);

/* Each of the next functions creates effect id with the time scale of owner (GetTimeScaleSource)
 * and returns it. The pointer is empty when no effect was created. The effects are the common ones
 * (EFFECT_LAUNCHER_COMMON) unless launcher is given. */

/* At a copy of matrix (LaunchEffectAtMatrix). */
boost::weak_ptr<Effect::System::EffectElement> PlayEffect(const Matrix34 *matrix, int id,
                                                          const boost::weak_ptr<CharInfo> &owner);
/* At position, turned by direction (LaunchEffectAtDirection). */
boost::weak_ptr<Effect::System::EffectElement> PlayEffect(const Vector3 &position,
                                                          const Vector3 &direction, int id,
                                                          const boost::weak_ptr<CharInfo> &owner);
/* The same with another launcher. position must not be null. */
boost::weak_ptr<Effect::System::EffectElement> PlayEffect(EffectLauncherIndex launcher,
                                                          const Vector3 *position,
                                                          const Vector3 *direction, int id,
                                                          const boost::weak_ptr<CharInfo> &owner);
/* The effect follows matrix (LaunchEffectFollowingMatrix), which must stay valid as long as the
 * effect exists. */
boost::weak_ptr<Effect::System::EffectElement>
PlayEffectFollowing(const Matrix34 *matrix, int id, const boost::weak_ptr<CharInfo> &owner);
/* The effect has no place yet (LaunchEffect); the caller gives it one. */
boost::weak_ptr<Effect::System::EffectElement> CreateEffect(int id,
                                                            const boost::weak_ptr<CharInfo> &owner);

} // namespace Weapon

#endif
