#ifndef GAME_EFFECT_EFFECTLAUNCHER_H
#define GAME_EFFECT_EFFECTLAUNCHER_H

/* The effects that the game creates from a table of four launchers (EffectLauncher.cpp). Each
 * launcher has one effect file (see EffectLauncherIndex). No function checks index. The names of
 * the functions are inferred. */
#include "Game/Math/ToRwV3d.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectLauncherIndex.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* Matching workaround: an unused inline function that stands for an unknown one, like UnkToRwSphere
 * in ToRwV3d.h (which explains how such a function shows in .rodata). Its name, its parameters
 * and what it does are made up; the size of the aggregate it initializes is known. 13 of the 25
 * files with UnkToRwSphere's template have 0xC more zero bytes that no code reads (Vine.cpp at
 * USA (GUPE8P) 0x804C166C, Japan (GUPJ8P) 0x804C1D04 and PAL (GUPP8P) 0x804C273C), always behind
 * the 0x1C bytes of ToRwV3d.h, which this header therefore includes. That they belong to this
 * header is inferred from what the files do. Seven of the 13 call the functions below, call those
 * of the gadgets that create an effect (PlayStageEffect, SetEffectCrash3D_R) or keep smart pointers
 * to effects; none of the 39 other files that keep their whole .rodata does. In the E3 2005
 * prototype (G9SJ8P) it is 16 of 30 files and none of 29. Revisit if the function or its header is
 * found. */
inline RwV3d UnkToRwV3d(const Vector3 *vector) {
    RwV3d result = {vector->x, vector->y, vector->z};
    return result;
}

namespace Effect {
namespace PJS {
class Launcher;
} // namespace PJS
} // namespace Effect

/* Creates launcher index with Effect::PJS::Launcher::Create if the table does not have it yet, and
 * counts one more user. For EFFECT_LAUNCHER_BOSS it does nothing in stages that are not boss stages
 * (0x1C-0x2C). */
void LoadEffectLauncher(EffectLauncherIndex index);
/* Counts one user less. The last one takes the launcher out of the table. */
void ReleaseEffectLauncher(EffectLauncherIndex index);
/* The launcher, or an empty pointer when nobody uses it. */
boost::shared_ptr<Effect::PJS::Launcher> GetEffectLauncher(EffectLauncherIndex index);
/* Whether the launcher is there and has its file (Effect::PJS::Launcher::IsLoaded). */
bool IsEffectLauncherLoaded(EffectLauncherIndex index);

/* Each of the next functions creates effect id with launcher index, by the method of
 * Effect::PJS::Launcher that its comment names, and returns it. The pointer is empty when no
 * effect was created. timeScale may be null. */

/* Launcher::LaunchFollowingMatrix: the effect follows matrix. */
boost::weak_ptr<Effect::System::EffectElement>
LaunchEffectFollowingMatrix(EffectLauncherIndex index, const Matrix34 *matrix, int id,
                            const float *timeScale);
/* Launcher::LaunchFollowingTransform: the effect follows translation and rotation. */
boost::weak_ptr<Effect::System::EffectElement>
LaunchEffectFollowingTransform(EffectLauncherIndex index, const Vector3 *translation,
                               const Vector3 *rotation, int id, const float *timeScale);
/* Launcher::Launch: the effect has no place yet. */
boost::weak_ptr<Effect::System::EffectElement> LaunchEffect(EffectLauncherIndex index, int id,
                                                            const float *timeScale);
/* Launcher::LaunchAtMatrix: at a copy of matrix. */
boost::weak_ptr<Effect::System::EffectElement> LaunchEffectAtMatrix(EffectLauncherIndex index,
                                                                    const Matrix34 *matrix, int id,
                                                                    const float *timeScale);
/* Launcher::LaunchAtRotation: at position, turned by the x and y angles of rotation (its z is not
 * used). */
boost::weak_ptr<Effect::System::EffectElement>
LaunchEffectAtRotation(EffectLauncherIndex index, const Vector3 *position, const Angle3 *rotation,
                       int id, const float *timeScale);
/* Launcher::LaunchAtDirection: at position, turned by the angles of the opposite of direction.
 * position is a reference (inferred): TEnemyVacuumBullet::OnHit (USA (GUPE8P) 0x8028CD6C) passes
 * the vector that ThrowObject::GetPosition returns by value straight to the call, without a
 * copy. */
boost::weak_ptr<Effect::System::EffectElement>
LaunchEffectAtDirection(EffectLauncherIndex index, const Vector3 &position,
                        const Vector3 *direction, int id, const float *timeScale);

#endif
