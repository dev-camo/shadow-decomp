#ifndef GAME_MATH_ADJUSTANGLE_H
#define GAME_MATH_ADJUSTANGLE_H

#include "Game/Math/SharedConstants.h"

/* The turn from the angle current to the angle target, brought back into the range -pi to pi by
 * adding or subtracting 2 pi once (name inferred). The PS2 release (SLUS-21261) keeps a copy
 * (0x328570), which the code it expands from AdjustAngle calls. */
inline float AngleDifference(float target, float current) {
    float difference = target - current;
    if (difference < -g_pi) {
        difference += 2.0f * g_pi;
    } else if (difference > g_pi) {
        difference -= 2.0f * g_pi;
    }
    return difference;
}

/* Turns the angle current towards target by at most step. When the difference is within step,
 * returns target itself, not wrapped. Otherwise returns current moved by step towards target and
 * brought back into the range -pi to pi once. The name is that of a function in an unstripped PS2
 * binary of Sonic Heroes that does the same with integer angles and takes current before target.
 *
 * An inline function: the PS2 release expands it where a function calls it directly (the vine's
 * UpdateModelMatrix at 0x328120 does so twice) and keeps a copy (0x555220) for the calls in the
 * two turns in EnemyCharInfo (TurnToPosition and TurnYawToPosition). The GameCube linker keeps
 * the copy after UpDownReel::OnCommand, its first caller. In BkChaos.cpp a discarded copy leaves
 * the 2.0f literal after those of BkChaos::StretchChaosArm, its first caller in that file
 * (USA (GUPE8P) 0x805F896C).
 */
inline float AdjustAngle(float target, float current, float step) {
    float difference = AngleDifference(target, current);
    if (difference <= step && difference >= -step) {
        return target;
    }

    float result;
    if (difference < 0.0f) {
        result = current - step;
    } else {
        result = current + step;
    }

    if (result < -g_pi) {
        result += 2.0f * g_pi;
    } else if (result > g_pi) {
        result -= 2.0f * g_pi;
    }
    return result;
}

#endif
