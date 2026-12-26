#ifndef GAME_ADJUSTANGLE_H
#define GAME_ADJUSTANGLE_H

#include "Game/SharedConstants.h"

/* The turn from the angle current to the angle target, brought back into the range -pi to pi by
 * adding or subtracting 2 pi once (name inferred). The PS2 release (SLUS-21261) keeps a copy
 * (0x328570), which the code it expands from AdjustAngle calls. */
inline float AngleDifference(float target, float current) {
    float difference = target - current;
    if (difference < -lbl_805FAD38) {
        difference += 2.0f * lbl_805FAD38;
    } else if (difference > lbl_805FAD38) {
        difference -= 2.0f * lbl_805FAD38;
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
 * code that it expands from fn_8029E488 and fn_8029EB5C. This DOL has it behind its first caller,
 * UpDownReel::OnCommand. In BkChaos.cpp the 2.0f of a copy that the linker removed stands behind
 * the literals of BkChaos::StretchChaosArm, the first caller there (USA (GUPE8P) 0x805F896C). */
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

    if (result < -lbl_805FAD38) {
        result += 2.0f * lbl_805FAD38;
    } else if (result > lbl_805FAD38) {
        result -= 2.0f * lbl_805FAD38;
    }
    return result;
}

#endif
