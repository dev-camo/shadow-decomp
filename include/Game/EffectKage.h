#ifndef GAME_EFFECTKAGE_H
#define GAME_EFFECTKAGE_H

#include <dolphin/types.h>

struct Fn8040Vector3;
struct UnkPlayerRecord_800A2FC8;

/* Entry points of Game/EffectKage.cpp (file name from the RTTI string of its anonymous-namespace
 * KageTask, which draws the queued shadows). The function names are placeholders; the
 * descriptions come from their bodies and the parameter types are inferred from the callers. */
extern "C" {
/* When the byte at 0x24 of object is set, passes object (its position is at 0x0), the vector at
 * 0xC and value to fn_80356400. */
void fn_803563D0(UnkPlayerRecord_800A2FC8 *object, float value);
/* Queues a shadow at position facing direction, of the given size; does nothing while the task
 * at lbl_805F0E44 (USA) does not exist. */
void fn_80356400(const Fn8040Vector3 &position, const Fn8040Vector3 &direction, float size);
/* Queues a shadow at position, oriented by up and direction, size wide and size * ratio long
 * (EnemyDispCommon passes two of its floats); does nothing while the task does not exist. */
void fn_80356544(const Fn8040Vector3 &position, const Fn8040Vector3 &up,
                 const Fn8040Vector3 &direction, float ratio, float size);
/* Marks the shadow task for removal (sets bit 0 of its halfword at 0x4) and forgets it, if one
 * exists. */
void fn_803566B0(void);
/* Creates the shadow task if it does not exist yet. */
void fn_803566D4(void);
}

#endif
