/* The reading of animation curves (the original file name is unknown; the names are inferred). A
 * cursor holds the two keys around the current frame.
 *
 * The functions are in the order of the original, which the linker shows in reverse, and have the
 * structure that the North American Xbox release still shows (0x379BF0 to 0x37C2B0). It has more of
 * them, among others for an array of keys. */
#include <cstring>

#include "Game/Motion/MotionCurve.h"

/* Bits of the header of a key; the other 14 bits hold the time. */
#define KEY_SHARED_TANGENT 0x8000 /* tangentOut is not stored: it is the same as tangentIn */
/* The key before this one takes three half-words (it shares its tangent) and not four. In the first
 * key the bit says so of the last one. */
#define KEY_PREVIOUS_SHORT 0x4000
#define KEY_TIME_MASK 0x3FFF

/* The current frame counts as that of a key within this distance. */
#define FRAME_EPSILON 0.0001f

/* What all cursors share. */
struct MotionPlayback {
    /* 0x00 */ float startFrame;
    /* 0x04 */ float endFrame;
    /* 0x08 */ float speed;
    /* 0x0C */ float currentFrame;
    /* 0x10 */ int interpolation;
    /* 0x14 */ float (*interpolateValue)(MotionKey *from, MotionKey *to, float frame);
    /* 0x18 */ float (*interpolateSlope)(MotionKey *from, MotionKey *to, float frame);
    /* 0x1C */ void (*interpolateBoth)(float *value, float *slope, MotionKey *from, MotionKey *to,
                                       float frame);
};
CHECK_SIZEOF(MotionPlayback, 0x20);

static MotionPlayback s_playback;

void MotionPlaybackInit() {
    /* cppcheck-suppress memsetClassFloat ; 0.0f is all zero bits */
    std::memset(&s_playback, 0, sizeof(s_playback));
    MotionSetInterpolation(MOTION_INTERPOLATION_CUBIC);
}

/* Converts a half-precision float (1 sign, 5 exponent and 10 mantissa bits) by moving its bits.
 * Only 0 becomes 0: a negative zero gives -2^-15, and values without the implied bit, infinities
 * and NaN are not handled. */
float HalfToFloat(const unsigned short half) {
    float result = 0.0f;

    //! @bug The original writes the bits through a pointer to an integer, which C++ does not
    //! define for a float. Other builds copy them.
#ifdef SHADOW_MATCHING
    unsigned int *bits = reinterpret_cast<unsigned int *>(&result);
    float *value = &result;

    if (half != 0) {
        *bits = ((half & 0x8000) << 16) | (((half & 0x7FFF) << 13) + 0x38000000);
    } else {
        return result;
    }
    return *value;
#else
    if (half != 0) {
        unsigned int bits = ((half & 0x8000) << 16) | (((half & 0x7FFF) << 13) + 0x38000000);

        std::memcpy(&result, &bits, sizeof(result));
    }
    return result;
#endif
}

/* The linker dropped this function, which is expanded in MotionPlaybackInit, and with it the linear
 * interpolation. The Xbox release has it at 0x379C70. */
int MotionSetInterpolation(int interpolation) {
    int previous = s_playback.interpolation;

    switch (interpolation) {
    case MOTION_INTERPOLATION_CUBIC:
        s_playback.interpolateValue = MotionHermiteEvalValue;
        s_playback.interpolateSlope = MotionHermiteEvalSlope;
        s_playback.interpolateBoth = MotionHermiteEvalBoth;
        break;
    case MOTION_INTERPOLATION_LINEAR:
        s_playback.interpolateValue = MotionLinearEvalValue;
        s_playback.interpolateSlope = MotionLinearEvalSlope;
        s_playback.interpolateBoth = MotionLinearEvalBoth;
        break;
    }
    s_playback.interpolation = interpolation;
    return previous;
}

void MotionPlaybackSetRange(MotionRange *range) {
    s_playback.startFrame = range->startFrame;
    s_playback.endFrame = range->endFrame;
    s_playback.speed = range->speed;
    s_playback.currentFrame = range->currentFrame;
}

float MotionHermiteEvalValue(MotionKey *from, MotionKey *to, float frame) {
    float fromValue;
    float fromSlope;
    float toValue;
    float toSlope;
    float elapsed;
    float elapsedSquared;
    float cubicTerm;
    float cubicWeight;
    float squareWeight;
    float quadraticTerm;
    float inverseSpan;
    float inverseSpanSquared;

    inverseSpan = 1.0f / (to->time - from->time);
    elapsed = frame - from->time;
    fromValue = from->value;
    inverseSpanSquared = inverseSpan * inverseSpan;
    fromSlope = from->tangentOut;
    elapsedSquared = elapsed * elapsed;
    quadraticTerm = elapsedSquared * inverseSpan;
    toValue = to->value;
    cubicTerm = elapsedSquared * elapsed * inverseSpanSquared;
    toSlope = to->tangentIn;
    cubicWeight = 2.0f * cubicTerm * inverseSpan;
    squareWeight = 3.0f * elapsedSquared * inverseSpanSquared;
    return (cubicWeight - squareWeight + 1.0f) * fromValue +
           (-cubicWeight + squareWeight) * toValue +
           (cubicTerm - quadraticTerm - quadraticTerm + elapsed) * fromSlope +
           (cubicTerm - quadraticTerm) * toSlope;
}

float MotionLinearEvalValue(MotionKey *from, MotionKey *to, float frame) {
    float inverseSpan = 1.0f / (to->time - from->time);
    float elapsed = frame - from->time;
    float fromValue = from->value;
    float ratio = elapsed * inverseSpan;
    float toValue = to->value;

    return (1.0f - ratio) * fromValue + toValue * ratio;
}

float MotionHermiteEvalSlope(MotionKey *from, MotionKey *to, float frame) {
    float fromValue;
    float fromSlope;
    float toValue;
    float toSlope;
    float elapsed;
    float elapsedSquared;
    float cubicTerm;
    float squareWeight;
    float quadraticTerm;
    float inverseSpan;
    float inverseSpanSquared;
    float fromTerm;
    float middleTerm;
    float stepTerm;

    inverseSpan = 1.0f / (to->time - from->time);
    elapsed = frame - from->time;
    fromValue = from->value;
    inverseSpanSquared = inverseSpan * inverseSpan;
    fromSlope = from->tangentOut;
    elapsedSquared = elapsed * elapsed;
    quadraticTerm = elapsedSquared * inverseSpan;
    toValue = to->value;
    cubicTerm = elapsedSquared * elapsed * inverseSpanSquared;
    toSlope = to->tangentIn;
    squareWeight = 3.0f * elapsedSquared * inverseSpanSquared;
    fromTerm = 6.0f * elapsedSquared * inverseSpanSquared * inverseSpan;
    middleTerm = 6.0f * elapsed * inverseSpanSquared;
    stepTerm = 2.0f * elapsed * inverseSpan;
    return (fromTerm - middleTerm) * fromValue + (-fromTerm + middleTerm) * toValue +
           (squareWeight - stepTerm - stepTerm + 1.0f) * fromSlope +
           (squareWeight - stepTerm) * toSlope;
}

float MotionLinearEvalSlope(MotionKey *from, MotionKey *to, float frame) {
    return (to->value - from->value) / (to->time - from->time);
}

void MotionHermiteEvalBoth(float *value, float *slope, MotionKey *from, MotionKey *to,
                           float frame) {
    float fromValue;
    float fromSlope;
    float toValue;
    float toSlope;
    float elapsed;
    float elapsedSquared;
    float cubicTerm;
    float cubicWeight;
    float squareWeight;
    float quadraticTerm;
    float inverseSpan;
    float inverseSpanSquared;
    float fromTerm;
    float middleTerm;
    float stepTerm;

    inverseSpan = 1.0f / (to->time - from->time);
    elapsed = frame - from->time;
    fromValue = from->value;
    inverseSpanSquared = inverseSpan * inverseSpan;
    fromSlope = from->tangentOut;
    elapsedSquared = elapsed * elapsed;
    quadraticTerm = elapsedSquared * inverseSpan;
    toValue = to->value;
    cubicTerm = elapsedSquared * elapsed * inverseSpanSquared;
    toSlope = to->tangentIn;
    cubicWeight = 2.0f * cubicTerm * inverseSpan;
    squareWeight = 3.0f * elapsedSquared * inverseSpanSquared;
    fromTerm = 6.0f * elapsedSquared * inverseSpanSquared * inverseSpan;
    middleTerm = 6.0f * elapsed * inverseSpanSquared;
    stepTerm = 2.0f * elapsed * inverseSpan;
    *value = (cubicWeight - squareWeight + 1.0f) * fromValue +
             (-cubicWeight + squareWeight) * toValue +
             (cubicTerm - quadraticTerm - quadraticTerm + elapsed) * fromSlope +
             (cubicTerm - quadraticTerm) * toSlope;
    *slope = (fromTerm - middleTerm) * fromValue + (-fromTerm + middleTerm) * toValue +
             (squareWeight - stepTerm - stepTerm + 1.0f) * fromSlope +
             (squareWeight - stepTerm) * toSlope;
}

void MotionLinearEvalBoth(float *value, float *slope, MotionKey *from, MotionKey *to, float frame) {
    float inverseSpan = 1.0f / (to->time - from->time);
    float elapsed = frame - from->time;
    float fromValue = from->value;
    float ratio = elapsed * inverseSpan;
    float toValue = to->value;

    *value = (1.0f - ratio) * fromValue + toValue * ratio;
    *slope = (toValue - fromValue) * inverseSpan;
}

/* Reads the key at the position and moves the position behind it. The two readers are macros, as
 * they stand in place in the Xbox release too. */
#define READ_KEY(key, position)                                                                    \
    {                                                                                              \
        const unsigned short header = *(position);                                                 \
        const unsigned short *data = (position);                                                   \
                                                                                                   \
        (key)->time = static_cast<float>(header & KEY_TIME_MASK);                                  \
        data++;                                                                                    \
        (key)->tangentIn = HalfToFloat(*data++);                                                   \
        (key)->tangentOut =                                                                        \
            (header & KEY_SHARED_TANGENT) ? (key)->tangentIn : HalfToFloat(*data++);               \
        (key)->value = HalfToFloat(*data++);                                                       \
        (position) = data;                                                                         \
    }

/* The same, but moves the position to the key before. */
#define READ_KEY_BACKWARD(key, position)                                                           \
    {                                                                                              \
        const unsigned short header = *(position);                                                 \
        const unsigned short *data = (position);                                                   \
                                                                                                   \
        data++;                                                                                    \
        (key)->time = static_cast<float>(header & KEY_TIME_MASK);                                  \
        (key)->tangentIn = HalfToFloat(*data++);                                                   \
        (key)->tangentOut =                                                                        \
            (header & KEY_SHARED_TANGENT) ? (key)->tangentIn : HalfToFloat(*data++);               \
        (key)->value = HalfToFloat(*data);                                                         \
        (position) -= (header & KEY_PREVIOUS_SHORT) ? 3 : 4;                                       \
    }

float MotionKeyCursorEvalValueForward(MotionKeyCursor *cursor) {
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;
    short keyCount = cursor->keyCount;

    if (cursor->flags & MOTION_CURSOR_VALUE_HELD) {
        return cursor->cachedValue;
    }
    if (s_playback.currentFrame < current->time + FRAME_EPSILON) {
        return current->value;
    }
    if (s_playback.currentFrame < next->time - FRAME_EPSILON) {
        if (cursor->flags & MOTION_CURSOR_FLAT_SEGMENT) {
            return cursor->cachedValue;
        }
        return s_playback.interpolateValue(current, next, s_playback.currentFrame);
    }
    if (s_playback.currentFrame < next->time + FRAME_EPSILON) {
        return next->value;
    }
    while (index < keyCount) {
        *current = *next;
        READ_KEY(next, position);
        index++;
        if (s_playback.currentFrame < next->time + FRAME_EPSILON) {
            cursor->index = index;
            cursor->position = position;
            cursor->flags &= ~MOTION_CURSOR_VALUE_HELD;
            if (s_playback.currentFrame < next->time - FRAME_EPSILON) {
                if (current->tangentOut == 0.0f && next->tangentIn == 0.0f &&
                    current->value == next->value) {
                    cursor->flags |= MOTION_CURSOR_FLAT_SEGMENT;
                    return cursor->cachedValue = next->value;
                }
                cursor->flags &= ~MOTION_CURSOR_FLAT_SEGMENT;
                return s_playback.interpolateValue(current, next, s_playback.currentFrame);
            }
            return next->value;
        }
    }
    cursor->index = index;
    cursor->position = position;
    if (next->tangentOut == 0.0f) {
        cursor->flags |= MOTION_CURSOR_VALUE_HELD;
        return cursor->cachedValue = next->value;
    }
    return (s_playback.currentFrame - next->time) * next->tangentOut + next->value;
}

float MotionKeyCursorEvalSlopeForward(MotionKeyCursor *cursor) {
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;
    short keyCount = cursor->keyCount;

    if (cursor->flags & MOTION_CURSOR_SLOPE_HELD) {
        return cursor->cachedSlope;
    }
    if (s_playback.currentFrame < current->time + FRAME_EPSILON) {
        if (s_playback.currentFrame < current->time - FRAME_EPSILON) {
            return current->tangentIn;
        }
        return (current->tangentIn + current->tangentOut) * 0.5f;
    }
    if (s_playback.currentFrame < next->time - FRAME_EPSILON) {
        return s_playback.interpolateSlope(current, next, s_playback.currentFrame);
    }
    if (s_playback.currentFrame < next->time + FRAME_EPSILON) {
        return (next->tangentIn + next->tangentOut) * 0.5f;
    }
    while (index < keyCount) {
        *current = *next;
        READ_KEY(next, position);
        index++;
        if (s_playback.currentFrame < next->time + FRAME_EPSILON) {
            cursor->index = index;
            cursor->position = position;
            cursor->flags &= ~MOTION_CURSOR_SLOPE_HELD;
            if (s_playback.currentFrame < next->time - FRAME_EPSILON) {
                return s_playback.interpolateSlope(current, next, s_playback.currentFrame);
            }
            return (next->tangentIn + next->tangentOut) * 0.5f;
        }
    }
    cursor->index = index;
    cursor->position = position;
    cursor->flags |= MOTION_CURSOR_SLOPE_HELD;
    return cursor->cachedSlope = next->tangentOut;
}

void MotionKeyCursorEvalBothForward(float *value, float *slope, MotionKeyCursor *cursor) {
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;
    short keyCount = cursor->keyCount;

    if (cursor->flags & MOTION_CURSOR_BOTH_HELD) {
        *value = cursor->cachedValue;
        *slope = cursor->cachedSlope;
        return;
    }
    if (s_playback.currentFrame < current->time + FRAME_EPSILON) {
        *value = current->value;
        if (s_playback.currentFrame < current->time - FRAME_EPSILON) {
            *slope = current->tangentIn;
        } else {
            *slope = (current->tangentIn + current->tangentOut) * 0.5f;
        }
        return;
    }
    if (s_playback.currentFrame < next->time - FRAME_EPSILON) {
        s_playback.interpolateBoth(value, slope, current, next, s_playback.currentFrame);
        return;
    }
    if (s_playback.currentFrame < next->time + FRAME_EPSILON) {
        *value = next->value;
        *slope = (next->tangentIn + next->tangentOut) * 0.5f;
        return;
    }
    while (index < keyCount) {
        *current = *next;
        READ_KEY(next, position);
        index++;
        if (s_playback.currentFrame < next->time + FRAME_EPSILON) {
            cursor->index = index;
            cursor->position = position;
            cursor->flags &= ~MOTION_CURSOR_BOTH_HELD;
            if (s_playback.currentFrame < next->time - FRAME_EPSILON) {
                s_playback.interpolateBoth(value, slope, current, next, s_playback.currentFrame);
            } else {
                *value = next->value;
                *slope = (next->tangentIn + next->tangentOut) * 0.5f;
            }
            return;
        }
    }
    cursor->index = index;
    cursor->position = position;
    if (next->tangentOut == 0.0f) {
        cursor->flags |= MOTION_CURSOR_BOTH_HELD;
        *value = cursor->cachedValue = next->value;
        *slope = cursor->cachedSlope = next->tangentOut;
    } else {
        *value = (s_playback.currentFrame - next->time) * next->tangentOut + next->value;
        *slope = next->tangentOut;
    }
}

//! @bug This function and the next two do not store the new place in the keys when they find the
//! frame in their loop. The keys themselves have changed, but the next step back starts from the
//! old place.
float MotionKeyCursorEvalValueBackward(MotionKeyCursor *cursor) {
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;

    if (cursor->flags & MOTION_CURSOR_VALUE_HELD) {
        return cursor->cachedValue;
    }
    if (s_playback.currentFrame > next->time - FRAME_EPSILON) {
        return next->value;
    }
    if (s_playback.currentFrame > current->time + FRAME_EPSILON) {
        if (cursor->flags & MOTION_CURSOR_FLAT_SEGMENT) {
            return cursor->cachedValue;
        }
        return s_playback.interpolateValue(current, next, s_playback.currentFrame);
    }
    if (s_playback.currentFrame > current->time - FRAME_EPSILON) {
        return current->value;
    }
    while (index > -1) {
        *next = *current;
        READ_KEY_BACKWARD(current, position);
        index--;
        if (s_playback.currentFrame > current->time - FRAME_EPSILON) {
            cursor->flags &= ~MOTION_CURSOR_VALUE_HELD;
            if (s_playback.currentFrame > current->time + FRAME_EPSILON) {
                if (current->tangentOut == 0.0f && next->tangentIn == 0.0f &&
                    current->value == next->value) {
                    cursor->flags |= MOTION_CURSOR_FLAT_SEGMENT;
                    return cursor->cachedValue = current->value;
                }
                cursor->flags &= ~MOTION_CURSOR_FLAT_SEGMENT;
                return s_playback.interpolateValue(current, next, s_playback.currentFrame);
            }
            return current->value;
        }
    }
    cursor->index = index;
    cursor->position = position;
    if (current->tangentIn == 0.0f) {
        cursor->flags |= MOTION_CURSOR_VALUE_HELD;
        return cursor->cachedValue = current->value;
    }
    return (s_playback.currentFrame - current->time) * current->tangentIn + current->value;
}

float MotionKeyCursorEvalSlopeBackward(MotionKeyCursor *cursor) {
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;

    if (cursor->flags & MOTION_CURSOR_SLOPE_HELD) {
        return cursor->cachedSlope;
    }
    if (s_playback.currentFrame > next->time - FRAME_EPSILON) {
        if (s_playback.currentFrame > next->time + FRAME_EPSILON) {
            return next->tangentOut;
        }
        return (next->tangentIn + next->tangentOut) * 0.5f;
    }
    if (s_playback.currentFrame > current->time + FRAME_EPSILON) {
        return s_playback.interpolateSlope(current, next, s_playback.currentFrame);
    }
    if (s_playback.currentFrame > current->time - FRAME_EPSILON) {
        return (current->tangentIn + current->tangentOut) * 0.5f;
    }
    while (index > -1) {
        *next = *current;
        READ_KEY_BACKWARD(current, position);
        index--;
        if (s_playback.currentFrame > current->time - FRAME_EPSILON) {
            cursor->flags &= ~MOTION_CURSOR_SLOPE_HELD;
            if (s_playback.currentFrame > current->time + FRAME_EPSILON) {
                return s_playback.interpolateSlope(current, next, s_playback.currentFrame);
            }
            return (current->tangentIn + current->tangentOut) * 0.5f;
        }
    }
    cursor->index = index;
    cursor->position = position;
    cursor->flags |= MOTION_CURSOR_SLOPE_HELD;
    return cursor->cachedSlope = current->tangentIn;
}

void MotionKeyCursorEvalBothBackward(float *value, float *slope, MotionKeyCursor *cursor) {
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;

    if (cursor->flags & MOTION_CURSOR_BOTH_HELD) {
        *value = cursor->cachedValue;
        *slope = cursor->cachedSlope;
        return;
    }
    if (s_playback.currentFrame > next->time - FRAME_EPSILON) {
        *value = next->value;
        if (s_playback.currentFrame > next->time + FRAME_EPSILON) {
            *slope = next->tangentOut;
        } else {
            *slope = (next->tangentIn + next->tangentOut) * 0.5f;
        }
        return;
    }
    if (s_playback.currentFrame > current->time + FRAME_EPSILON) {
        s_playback.interpolateBoth(value, slope, current, next, s_playback.currentFrame);
        return;
    }
    if (s_playback.currentFrame > current->time - FRAME_EPSILON) {
        *value = current->value;
        *slope = (current->tangentIn + current->tangentOut) * 0.5f;
        return;
    }
    while (index > -1) {
        *next = *current;
        READ_KEY_BACKWARD(current, position);
        index--;
        if (s_playback.currentFrame > current->time - FRAME_EPSILON) {
            cursor->flags &= ~MOTION_CURSOR_BOTH_HELD;
            if (s_playback.currentFrame > current->time + FRAME_EPSILON) {
                s_playback.interpolateBoth(value, slope, current, next, s_playback.currentFrame);
            } else {
                *value = current->value;
                *slope = (current->tangentIn + current->tangentOut) * 0.5f;
            }
            return;
        }
    }
    cursor->index = index;
    cursor->position = position;
    if (current->tangentIn == 0.0f) {
        cursor->flags |= MOTION_CURSOR_BOTH_HELD;
        *value = cursor->cachedValue = current->value;
        *slope = cursor->cachedSlope = current->tangentIn;
    } else {
        *value = (s_playback.currentFrame - current->time) * current->tangentIn + current->value;
        *slope = current->tangentIn;
    }
}

static void MotionKeyCursorSeekForward(MotionKeyCursor *cursor) {
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;
    short keyCount = cursor->keyCount;

    if (s_playback.currentFrame < next->time + FRAME_EPSILON) {
        return;
    }
    while (index < keyCount) {
        *current = *next;
        READ_KEY(next, position);
        index++;
        if (s_playback.currentFrame < next->time + FRAME_EPSILON) {
            break;
        }
    }
    cursor->index = index;
    cursor->position = position;
}

static void MotionKeyCursorSeekBackward(MotionKeyCursor *cursor) {
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;

    if (s_playback.currentFrame > current->time - FRAME_EPSILON) {
        return;
    }
    while (index > -1) {
        *next = *current;
        READ_KEY_BACKWARD(current, position);
        index--;
        if (s_playback.currentFrame > current->time - FRAME_EPSILON) {
            break;
        }
    }
    cursor->index = index;
    cursor->position = position;
}

#define FIRST_KEY(curve) reinterpret_cast<const unsigned short *>((curve) + 1)

/* Starts from the first key, or from the last one for a speed below 0, and moves the cursor to the
 * current frame. */
#define REWIND_KEYS(cursor, curve)                                                                 \
    if (s_playback.speed < 0.0f) {                                                                 \
        (cursor)->index = (cursor)->keyCount - 1;                                                  \
        (cursor)->position =                                                                       \
            reinterpret_cast<const unsigned short *>(reinterpret_cast<const char *>(curve) +       \
                                                     (curve)->size - (curve)->trailingBytes) -     \
            ((*FIRST_KEY(curve) & KEY_PREVIOUS_SHORT) ? 3 : 4);                                    \
        READ_KEY_BACKWARD(&(cursor)->next, (cursor)->position);                                    \
        (cursor)->current = (cursor)->next;                                                        \
        (cursor)->index--;                                                                         \
        MotionKeyCursorSeekBackward(cursor);                                                       \
    } else {                                                                                       \
        (cursor)->index = 0;                                                                       \
        (cursor)->position = FIRST_KEY(curve);                                                     \
        READ_KEY(&(cursor)->current, (cursor)->position);                                          \
        (cursor)->next = (cursor)->current;                                                        \
        (cursor)->index++;                                                                         \
        MotionKeyCursorSeekForward(cursor);                                                        \
    }

void MotionKeyCursorInit(MotionKeyCursor *cursor, MotionCurve *curve) {
    cursor->flags = 0;
    cursor->keyCount = curve->keyCount;
    cursor->curve = curve;
    REWIND_KEYS(cursor, curve)
}

void MotionKeyCursorClear(MotionKeyCursor *cursor) {
    /* cppcheck-suppress memsetClassFloat ; 0.0f is all zero bits */
    std::memset(cursor, 0, sizeof(MotionKeyCursor));
}

void MotionKeyCursorRewind(MotionKeyCursor *cursor) {
    MotionCurve *curve = cursor->curve;

    cursor->flags = 0;
    REWIND_KEYS(cursor, curve)
}
