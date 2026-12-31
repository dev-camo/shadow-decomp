#ifndef GAME_EFFECT_EFFECTKAGE_H
#define GAME_EFFECT_EFFECTKAGE_H

#include <dolphin/types.h>

struct Vector3;
struct GroundRecord;

/* Entry points of EffectKage.cpp (file name from the RTTI string of its anonymous-namespace
 * KageTask, which draws the queued shadows). Function names are inferred from their bodies, and
 * parameter types are inferred from the callers. In the North American Xbox release, the three
 * AddShadow functions pass their arguments on the stack with caller cleanup (cdecl at 0xBF7A0,
 * 0xBF600 and 0xBF4C0; cdecl does not distinguish free functions from static member functions),
 * and FinishShadowTask (0xBEEA0) and CreateShadowTask (0xBF200) take no arguments and use no
 * incoming this pointer. */

/* When ground has found the ground (isFound is set), forwards ground->position and
 * ground->normal with the supplied size to AddShadow(position, normal, size). Requires ground
 * non-null. */
void AddShadow(GroundRecord *ground, float size);
/* Queues a shadow at position raised 0.02 metres along normal, tilted from +y to normal (expected
 * to be a unit vector; tilting is skipped when Dot((0, 1, 0), normal) >= 0.9995 or NaN), and
 * scaled by size on x and z and 0 on y; does nothing while no shadow task is registered. */
void AddShadow(const Vector3 &position, const Vector3 &normal, float size);
/* Queues a shadow at position raised 0.02 metres along up, oriented by up (expected to be a unit
 * vector not parallel to direction) and direction, and scaled by size on x, 0 on y and
 * size * ratio on z (EnemyDispCommon passes two of its floats); does nothing while no shadow task
 * is registered. */
void AddShadow(const Vector3 &position, const Vector3 &up, const Vector3 &direction, float ratio,
               float size);
/* Marks the registered shadow task finished (sets bit 0 of its halfword at 0x4) and unregisters
 * it, if one is registered; the task object itself stays alive until the task tree deletes it on
 * an unpaused update. */
void FinishShadowTask();
/* Creates and registers the shadow task if none is registered. */
void CreateShadowTask();

#endif
