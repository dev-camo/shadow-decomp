#ifndef GAME_FN_8005E418_H
#define GAME_FN_8005E418_H

#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"

/* Creates effect id at matrix through fn_801D2B74 and returns it. The new effect copies the matrix,
 * but keeps the float pointer that fn_8005E4B8 derives from owner as its time-scale source
 * (Effect::PJS::Launcher::LaunchAtMatrix stores it at 0x803056BC, USA), and the effect manager
 * copies that float into the effect's time scale when it updates the effect
 * (0x80425360-0x80425370); the manager skips its effect updates while its byte at 0x25 is set
 * (0x80425328-0x8042534C). The pointer is 4 bytes into the object that the word at 0x60 of the
 * owner's character info points to, or that of g_gameState.frameTime.playTimeScale when the owner
 * has expired. fn_8005E4B8 releases its lock on the character info before it returns, so nothing
 * here keeps that object alive: its float must stay valid for as long as the effect is updated
 * (behaviour inferred from the bodies; the GunBattery and BKBattery descriptions call it). */
extern "C" {
/* Resource setup/teardown hooks for WeaponDataStart/WeaponDataEnd (USA 0x8005E26C-0x8005E300). */
void fn_8005E26C(void);
void fn_8005E2A0(void);
void fn_8005E2FC(void);
void fn_8005E300(void);
/* The effect helpers' own setup and teardown, which fn_8005E300 and fn_8005E26C call; both do
 * nothing (USA 0x8005E528, 0x8005E524). */
void fn_8005E528(void);
void fn_8005E524(void);
/* Creates effect id at position/direction through fn_801D2AFC with arg0 (fn_8005E374) or 0
 * (fn_8005E32C) and fn_8005E4B8(owner) as the time-scale source (USA 0x8005E32C, 0x8005E374).
 * fn_801D2AFC indexes the four-entry s_launchers array directly with arg0 without a range check,
 * so fn_8005E374 requires arg0 in 0..3 (fn_8005E32C fixes it to 0). position and direction are
 * forwarded to fn_801D2AFC (which forwards to Effect::PJS::Launcher::LaunchAtDirection, copying
 * position and the angles of direction during the call without retaining either pointer); the
 * returned effect keeps the float pointer from fn_8005E4B8 with the same lifetime requirement as
 * fn_8005E418. */
boost::weak_ptr<Effect::System::EffectElement> fn_8005E32C(const Vector3 &position,
                                                           const Vector3 &direction, int id,
                                                           const boost::weak_ptr<CharInfo> &owner);
boost::weak_ptr<Effect::System::EffectElement> fn_8005E374(int arg0, const Vector3 *position,
                                                           const Vector3 *direction, int id,
                                                           const boost::weak_ptr<CharInfo> &owner);
boost::weak_ptr<Effect::System::EffectElement> fn_8005E418(const Matrix34 *matrix, int id,
                                                           const boost::weak_ptr<CharInfo> &owner);
/* As fn_8005E418, calling fn_801D2C28 instead of fn_801D2B74 (USA 0x8005E468). */
boost::weak_ptr<Effect::System::EffectElement> fn_8005E468(const Matrix34 *matrix, int id,
                                                           const boost::weak_ptr<CharInfo> &owner);
/* Creates effect id through fn_801D2BB0 and returns it: as fn_8005E418 without a matrix (0x8005E3D0
 * passes the result address, 0, id and fn_8005E4B8's pointer for owner; behaviour from its body).
 * BulletSatelliteLaser::SatelliteLaser sets the position of the returned effect itself. */
boost::weak_ptr<Effect::System::EffectElement> fn_8005E3D0(int id,
                                                           const boost::weak_ptr<CharInfo> &owner);
/* The time-scale source of the effects created for owner (see above): when owner has not expired,
 * returns owner.lock()->field_0x60 + 1, requiring field_0x60 to be non-null and point to storage
 * with a readable float 4 bytes past the base (the ordinary CharInfo constructor points field_0x60
 * at g_gameState.frameTime.characterFrameTime, so this resolves to
 * g_gameState.frameTime.characterTimeScale); when owner has expired, returns
 * &g_gameState.frameTime.playTimeScale instead (behaviour from its body). */
const float *fn_8005E4B8(const boost::weak_ptr<CharInfo> &owner);
}

#endif
