#ifndef GAME_FN_8000AD08_NEAR_EQUAL_H
#define GAME_FN_8000AD08_NEAR_EQUAL_H

#include "Game/fn_8040_vector_types.h"

/* Whether the squared length of v is below 0.0001 (name inferred).
 * Matching workaround: an inline helper inferred from fn_8000AD08's copy (USA 0x8000AD08), which
 * calls the out-of-line operator- copy (0x8000AD64) and computes the squared length in place
 * after it. This compiler keeps the operator out of line only for an argument of an inline call
 * that is the whole result; written in place, the operator is expanded into a Vector3::Difference
 * call. The same helper is in StageCameraManager.cpp and PlayerBehaviorIdle.cpp. Revisit when the
 * original vector helper is identified. */
inline bool IsNearZero(const Vector3 &v) {
    return v.x * v.x + v.y * v.y + v.z * v.z < 0.0001f;
}

/* The same test for a 2D vector (name inferred). The camera screen code (USA 0x80271B58) squares
 * both components before it adds them, as a call with a reference parameter does; the sum
 * written in place is compiled into a fused multiply-add. */
inline bool IsNearZero(const Vector2 &v) {
    return v.x * v.x + v.y * v.y < 0.0001f;
}

/* Whether a - b is close to zero (behaviour from its body; name unknown). A header inline
 * (inferred), kept in its own header so that only its users compile the 0.0001 literal: it calls
 * other inlines, so the game C++ flags do not expand it, and callers branch to the copy the link
 * kept, CameraAdjust's (0x8000AD08), which follows that file's copy of
 * UnkCameraModePoints_8000AA70::SetUp and is followed by its operator- copy (0x8000AD64). */
extern "C" inline bool fn_8000AD08(const Vector3 *a, const Vector3 *b) {
    return IsNearZero(*a - *b);
}

#endif
