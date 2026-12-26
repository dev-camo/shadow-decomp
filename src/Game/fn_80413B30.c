/* Reading of animation curves (the original file name is unknown; every name here is inferred
 * from the code). Each curve is a block of keys; a cursor holds the two keys around the current
 * frame. */
#include <string.h>

#include "Game/fn_80413B30_motion_keys.h"

/* The global playback state. */
MotionPlayback g_motionPlayback;

/* Converts the half-precision float at data (1 sign, 5 exponent and 10 mantissa bits) to a float
 * by moving the bits and rebiasing the exponent. Only 0x0000 maps to 0.0f (a negative zero becomes
 * -2^-15); denormals, infinities and NaN are not handled.
 * Matching workaround: the else branch returns separately from the final return. With a single
 * return (or an early return for 0x0000) every caller's inlined conversion is scheduled and
 * allocated differently from the original. Revisit if another compiler version or inline setting
 * is found for this code. */
static inline float HalfToFloat(const unsigned short *data) {
    float result = 0.0f;
    unsigned int half = *data;

    if (half != 0) {
        unsigned int sign = (half & 0x8000) << 16;
        unsigned int magnitude = ((half & 0x7FFF) << 13) + 0x38000000;

        /* Matching workaround: copying the bits with memcpy changes the inlined key readers.
         * Avoid aliasing a float as an integer in portable builds. Revisit if a common
         * conversion preserves the original load and store order. */
#ifdef SHADOW_MATCHING
        *(unsigned int *)&result = sign | magnitude;
#else
        unsigned int bits = sign | magnitude;
        memcpy(&result, &bits, sizeof(result));
#endif
    } else {
        return result;
    }
    return result;
}

/* Reads the key at a position into a MotionKey, stores its header in header and leaves the
 * position after the key.
 * Matching workaround: a macro, not an inline function. At the unit's inline depth of 1
 * (-inline auto,level=1) an inline function containing the HalfToFloat calls is called out of
 * line; with a greater depth it is inlined but the code still differs from the original. Revisit
 * if another compiler version or inline setting is found for this code. */
#define READ_KEY(key, position, header)                                                            \
    do {                                                                                           \
        const unsigned short *key_ = (position);                                                   \
        const unsigned short *data_ = key_ + 2;                                                    \
                                                                                                   \
        (header) = key_[0];                                                                        \
        (key).time = (float)((header) & MOTION_KEY_TIME_MASK);                                     \
        (key).tangentIn = HalfToFloat(&key_[1]);                                                   \
        (key).tangentOut =                                                                         \
            ((header) & MOTION_KEY_SHARED_TANGENT) ? (key).tangentIn : HalfToFloat(data_++);       \
        (key).value = HalfToFloat(data_++);                                                        \
        (position) = data_;                                                                        \
    } while (0)

/* The distance back from a key to the previous one, in bytes, from the header of the later key. */
static inline int StepBackBytes(unsigned short header) {
    int elements = (header & MOTION_KEY_PREVIOUS_SHORT) ? 3 : 4;

    return elements * 2;
}

/* Copies the four values of a key one by one. */
static inline void CopyKey(MotionKey *to, const MotionKey *from) {
    to->time = from->time;
    to->tangentIn = from->tangentIn;
    to->tangentOut = from->tangentOut;
    to->value = from->value;
}

/* The header of the first key of a block. */
#define KEY_HEADER(block) (((const unsigned short *)((block) + 1))[0])

/* Moves a cursor to the first key of block, or to the last key when the playback runs backwards,
 * and steps to the keys around the current frame. The caller clears the cursor flags first.
 * Matching workaround: a macro because MotionKeyCursorInit contains the same code as
 * MotionKeyCursorRewind and, at the inline depth of 1, an inline function holding this code stays
 * an out-of-line local function that both call. Revisit with READ_KEY. */
#define REWIND_KEYS(cursor, block)                                                                 \
    do {                                                                                           \
        ResourceBlock *block_ = (block);                                                           \
        const unsigned short *position_;                                                           \
        int header_;                                                                               \
                                                                                                   \
        if (g_motionPlayback.speed < 0.0f) {                                                       \
            (cursor)->index = (cursor)->keyCount - 1;                                              \
            (cursor)->position =                                                                   \
                (const unsigned short *)((char *)block_ + block_->size - block_->trailingBytes -   \
                                         StepBackBytes(KEY_HEADER(block_)));                       \
            position_ = (cursor)->position;                                                        \
            READ_KEY((cursor)->next, position_, header_);                                          \
            (cursor)->position =                                                                   \
                (const unsigned short *)((char *)(cursor)->position - StepBackBytes(header_));     \
            CopyKey(&(cursor)->current, &(cursor)->next);                                          \
            (cursor)->index--;                                                                     \
            MotionKeyCursorSeekBackward(cursor);                                                   \
        } else {                                                                                   \
            (cursor)->index = 0;                                                                   \
            (cursor)->position = (const unsigned short *)(block_ + 1);                             \
            position_ = (cursor)->position;                                                        \
            READ_KEY((cursor)->current, position_, header_);                                       \
            (cursor)->position = position_;                                                        \
            CopyKey(&(cursor)->next, &(cursor)->current);                                          \
            (cursor)->index++;                                                                     \
            MotionKeyCursorSeekForward(cursor);                                                    \
        }                                                                                          \
    } while (0)

void MotionKeyCursorRewind(MotionKeyCursor *cursor) {
    ResourceBlock *block = cursor->block;

    cursor->flags = 0;
    REWIND_KEYS(cursor, block);
}

void MotionKeyCursorClear(MotionKeyCursor *cursor) {
    memset(cursor, 0, sizeof(MotionKeyCursor));
}

void MotionKeyCursorInit(MotionKeyCursor *cursor, ResourceBlock *block) {
    cursor->flags = 0;
    cursor->keyCount = block->count;
    cursor->block = block;
    REWIND_KEYS(cursor, block);
}

void MotionKeyCursorSeekBackward(MotionKeyCursor *cursor) {
    int header;
    const unsigned short *position = cursor->position;
    short index = cursor->index;

    if (g_motionPlayback.currentFrame > cursor->current.time - MOTION_FRAME_EPSILON) {
        return;
    }
    while (index > -1) {
        const unsigned short *data = position;

        CopyKey(&cursor->next, &cursor->current);
        READ_KEY(cursor->current, data, header);
        index--;
        position = (const unsigned short *)((char *)position - StepBackBytes(header));
        if (g_motionPlayback.currentFrame > cursor->current.time - MOTION_FRAME_EPSILON) {
            break;
        }
    }
    cursor->index = index;
    cursor->position = position;
}

void MotionKeyCursorSeekForward(MotionKeyCursor *cursor) {
    int header;
    const unsigned short *position = cursor->position;
    short index = cursor->index;
    short keyCount = cursor->keyCount;

    if (g_motionPlayback.currentFrame < MOTION_FRAME_EPSILON + cursor->next.time) {
        return;
    }
    while (index < keyCount) {
        CopyKey(&cursor->current, &cursor->next);
        READ_KEY(cursor->next, position, header);
        index++;
        if (g_motionPlayback.currentFrame < MOTION_FRAME_EPSILON + cursor->next.time) {
            break;
        }
    }
    cursor->index = index;
    cursor->position = position;
}

/* Evaluators of the curve at the playback frame, each in a version for the value and the slope
 * together (MotionKeyCursorEvalBothBackward, MotionKeyCursorEvalBothForward), for the slope
 * (MotionKeyCursorEvalSlopeBackward, MotionKeyCursorEvalSlopeForward) and for the value
 * (MotionKeyCursorEvalValueBackward, MotionKeyCursorEvalValueForward). The backward variants step
 * back through the keys when the frame lies before the current key; the forward variants step
 * forward when it lies after the next key. Between two keys they call the interpolation functions
 * that MotionPlaybackInit stores in the playback state. */
void MotionKeyCursorEvalBothBackward(float *value, float *slope, MotionKeyCursor *cursor) {
    int header;
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;

    if (cursor->flags & MOTION_CURSOR_BOTH_HELD) {
        *value = cursor->cachedValue;
        *slope = cursor->cachedSlope;
        return;
    }
    if (g_motionPlayback.currentFrame > next->time - MOTION_FRAME_EPSILON) {
        *value = next->value;
        if (g_motionPlayback.currentFrame > MOTION_FRAME_EPSILON + next->time) {
            *slope = next->tangentOut;
        } else {
            *slope = 0.5f * (next->tangentIn + next->tangentOut);
        }
        return;
    }
    if (g_motionPlayback.currentFrame > MOTION_FRAME_EPSILON + current->time) {
        g_motionPlayback.interpolateBoth(value, slope, current, next,
                                         g_motionPlayback.currentFrame);
        return;
    }
    if (g_motionPlayback.currentFrame > current->time - MOTION_FRAME_EPSILON) {
        *value = current->value;
        *slope = 0.5f * (current->tangentIn + current->tangentOut);
        return;
    }
    while (index > -1) {
        const unsigned short *data = position;

        CopyKey(next, current);
        READ_KEY(*current, data, header);
        index--;
        position = (const unsigned short *)((char *)position - StepBackBytes(header));
        if (g_motionPlayback.currentFrame > current->time - MOTION_FRAME_EPSILON) {
            cursor->flags &= ~MOTION_CURSOR_BOTH_HELD;
            if (g_motionPlayback.currentFrame > MOTION_FRAME_EPSILON + current->time) {
                g_motionPlayback.interpolateBoth(value, slope, current, next,
                                                 g_motionPlayback.currentFrame);
            } else {
                *value = current->value;
                *slope = 0.5f * (current->tangentIn + current->tangentOut);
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
        *value =
            current->tangentIn * (g_motionPlayback.currentFrame - current->time) + current->value;
        *slope = current->tangentIn;
    }
}

float MotionKeyCursorEvalSlopeBackward(MotionKeyCursor *cursor) {
    int header;
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;

    if (cursor->flags & MOTION_CURSOR_SLOPE_HELD) {
        return cursor->cachedSlope;
    }
    if (g_motionPlayback.currentFrame > next->time - MOTION_FRAME_EPSILON) {
        if (g_motionPlayback.currentFrame > MOTION_FRAME_EPSILON + next->time) {
            return next->tangentOut;
        }
        return 0.5f * (next->tangentIn + next->tangentOut);
    }
    if (g_motionPlayback.currentFrame > MOTION_FRAME_EPSILON + current->time) {
        return g_motionPlayback.interpolateSlope(current, next, g_motionPlayback.currentFrame);
    }
    if (g_motionPlayback.currentFrame > current->time - MOTION_FRAME_EPSILON) {
        return 0.5f * (current->tangentIn + current->tangentOut);
    }
    while (index > -1) {
        const unsigned short *data = position;

        CopyKey(next, current);
        READ_KEY(*current, data, header);
        index--;
        position = (const unsigned short *)((char *)position - StepBackBytes(header));
        if (g_motionPlayback.currentFrame > current->time - MOTION_FRAME_EPSILON) {
            cursor->flags &= ~MOTION_CURSOR_SLOPE_HELD;
            if (g_motionPlayback.currentFrame > MOTION_FRAME_EPSILON + current->time) {
                return g_motionPlayback.interpolateSlope(current, next,
                                                         g_motionPlayback.currentFrame);
            }
            return 0.5f * (current->tangentIn + current->tangentOut);
        }
    }
    cursor->index = index;
    cursor->position = position;
    cursor->flags |= MOTION_CURSOR_SLOPE_HELD;
    return cursor->cachedSlope = current->tangentIn;
}

float MotionKeyCursorEvalValueBackward(MotionKeyCursor *cursor) {
    int header;
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;

    if (cursor->flags & MOTION_CURSOR_VALUE_HELD) {
        return cursor->cachedValue;
    }
    if (g_motionPlayback.currentFrame > next->time - MOTION_FRAME_EPSILON) {
        return next->value;
    }
    if (g_motionPlayback.currentFrame > MOTION_FRAME_EPSILON + current->time) {
        if (cursor->flags & MOTION_CURSOR_FLAT_SEGMENT) {
            return cursor->cachedValue;
        }
        return g_motionPlayback.interpolateValue(current, next, g_motionPlayback.currentFrame);
    }
    if (g_motionPlayback.currentFrame > current->time - MOTION_FRAME_EPSILON) {
        return current->value;
    }
    while (index > -1) {
        const unsigned short *data = position;

        CopyKey(next, current);
        READ_KEY(*current, data, header);
        index--;
        position = (const unsigned short *)((char *)position - StepBackBytes(header));
        if (g_motionPlayback.currentFrame > current->time - MOTION_FRAME_EPSILON) {
            cursor->flags &= ~MOTION_CURSOR_VALUE_HELD;
            if (g_motionPlayback.currentFrame > MOTION_FRAME_EPSILON + current->time) {
                if (current->tangentOut == 0.0f && next->tangentIn == 0.0f &&
                    current->value == next->value) {
                    cursor->flags |= MOTION_CURSOR_FLAT_SEGMENT;
                    return cursor->cachedValue = current->value;
                }
                cursor->flags &= ~MOTION_CURSOR_FLAT_SEGMENT;
                return g_motionPlayback.interpolateValue(current, next,
                                                         g_motionPlayback.currentFrame);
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
    return current->tangentIn * (g_motionPlayback.currentFrame - current->time) + current->value;
}

void MotionKeyCursorEvalBothForward(float *value, float *slope, MotionKeyCursor *cursor) {
    int header;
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
    if (g_motionPlayback.currentFrame < MOTION_FRAME_EPSILON + current->time) {
        *value = current->value;
        if (g_motionPlayback.currentFrame < current->time - MOTION_FRAME_EPSILON) {
            *slope = current->tangentIn;
        } else {
            *slope = 0.5f * (current->tangentIn + current->tangentOut);
        }
        return;
    }
    if (g_motionPlayback.currentFrame < next->time - MOTION_FRAME_EPSILON) {
        g_motionPlayback.interpolateBoth(value, slope, current, next,
                                         g_motionPlayback.currentFrame);
        return;
    }
    if (g_motionPlayback.currentFrame < MOTION_FRAME_EPSILON + next->time) {
        *value = next->value;
        *slope = 0.5f * (next->tangentIn + next->tangentOut);
        return;
    }
    while (index < keyCount) {
        CopyKey(current, next);
        READ_KEY(*next, position, header);
        index++;
        if (g_motionPlayback.currentFrame < MOTION_FRAME_EPSILON + next->time) {
            cursor->index = index;
            cursor->position = position;
            cursor->flags &= ~MOTION_CURSOR_BOTH_HELD;
            if (g_motionPlayback.currentFrame < next->time - MOTION_FRAME_EPSILON) {
                g_motionPlayback.interpolateBoth(value, slope, current, next,
                                                 g_motionPlayback.currentFrame);
            } else {
                *value = next->value;
                *slope = 0.5f * (next->tangentIn + next->tangentOut);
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
        *value = next->tangentOut * (g_motionPlayback.currentFrame - next->time) + next->value;
        *slope = next->tangentOut;
    }
}

float MotionKeyCursorEvalSlopeForward(MotionKeyCursor *cursor) {
    int header;
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;
    short keyCount = cursor->keyCount;

    if (cursor->flags & MOTION_CURSOR_SLOPE_HELD) {
        return cursor->cachedSlope;
    }
    if (g_motionPlayback.currentFrame < MOTION_FRAME_EPSILON + current->time) {
        if (g_motionPlayback.currentFrame < current->time - MOTION_FRAME_EPSILON) {
            return current->tangentIn;
        }
        return 0.5f * (current->tangentIn + current->tangentOut);
    }
    if (g_motionPlayback.currentFrame < next->time - MOTION_FRAME_EPSILON) {
        return g_motionPlayback.interpolateSlope(current, next, g_motionPlayback.currentFrame);
    }
    if (g_motionPlayback.currentFrame < MOTION_FRAME_EPSILON + next->time) {
        return 0.5f * (next->tangentIn + next->tangentOut);
    }
    while (index < keyCount) {
        CopyKey(current, next);
        READ_KEY(*next, position, header);
        index++;
        if (g_motionPlayback.currentFrame < MOTION_FRAME_EPSILON + next->time) {
            cursor->index = index;
            cursor->position = position;
            cursor->flags &= ~MOTION_CURSOR_SLOPE_HELD;
            if (g_motionPlayback.currentFrame < next->time - MOTION_FRAME_EPSILON) {
                return g_motionPlayback.interpolateSlope(current, next,
                                                         g_motionPlayback.currentFrame);
            }
            return 0.5f * (next->tangentIn + next->tangentOut);
        }
    }
    cursor->index = index;
    cursor->position = position;
    cursor->flags |= MOTION_CURSOR_SLOPE_HELD;
    return cursor->cachedSlope = next->tangentOut;
}

float MotionKeyCursorEvalValueForward(MotionKeyCursor *cursor) {
    int header;
    MotionKey *current = &cursor->current;
    MotionKey *next = &cursor->next;
    const unsigned short *position = cursor->position;
    short index = cursor->index;
    short keyCount = cursor->keyCount;

    if (cursor->flags & MOTION_CURSOR_VALUE_HELD) {
        return cursor->cachedValue;
    }
    if (g_motionPlayback.currentFrame < MOTION_FRAME_EPSILON + current->time) {
        return current->value;
    }
    if (g_motionPlayback.currentFrame < next->time - MOTION_FRAME_EPSILON) {
        if (cursor->flags & MOTION_CURSOR_FLAT_SEGMENT) {
            return cursor->cachedValue;
        }
        return g_motionPlayback.interpolateValue(current, next, g_motionPlayback.currentFrame);
    }
    if (g_motionPlayback.currentFrame < MOTION_FRAME_EPSILON + next->time) {
        return next->value;
    }
    while (index < keyCount) {
        CopyKey(current, next);
        READ_KEY(*next, position, header);
        index++;
        if (g_motionPlayback.currentFrame < MOTION_FRAME_EPSILON + next->time) {
            cursor->index = index;
            cursor->position = position;
            cursor->flags &= ~MOTION_CURSOR_VALUE_HELD;
            if (g_motionPlayback.currentFrame < next->time - MOTION_FRAME_EPSILON) {
                if (current->tangentOut == 0.0f && next->tangentIn == 0.0f &&
                    current->value == next->value) {
                    cursor->flags |= MOTION_CURSOR_FLAT_SEGMENT;
                    return cursor->cachedValue = next->value;
                }
                cursor->flags &= ~MOTION_CURSOR_FLAT_SEGMENT;
                return g_motionPlayback.interpolateValue(current, next,
                                                         g_motionPlayback.currentFrame);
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
    return next->tangentOut * (g_motionPlayback.currentFrame - next->time) + next->value;
}

/* The interpolated value and slope between two keys: MotionHermiteEvalValue and
 * MotionHermiteEvalSlope in one pass.
 * Matching workaround: group the weights first and read both endpoints before writing either
 * output. Computing both outputs in temporaries with the old declaration order saves f29-f31
 * instead of f28-f31. Revisit if the library compiler settings change. */
void MotionHermiteEvalBoth(float *value, float *slope, MotionKey *from, MotionKey *to,
                           float frame) {
    float fromWeight;
    float toWeight;
    float fromSlopeWeight;
    float toSlopeWeight;
    float toSlopeTerm;

    float fromValue;
    float fromSlope;
    float toValue;
    float toSlope;

    float elapsed;
    float elapsedSquared;
    float cubicTerm;
    float cubicWeight;
    float quadraticTerm;
    float squareWeight;
    float inverseSpan;
    float inverseSpanSquared;
    float fromTerm;
    float middleTerm;
    float stepTerm;

    elapsed = frame - from->time;
    elapsedSquared = elapsed * elapsed;
    inverseSpan = 1.0f / (to->time - from->time);
    inverseSpanSquared = inverseSpan * inverseSpan;
    cubicTerm = inverseSpanSquared * (elapsedSquared * elapsed);
    quadraticTerm = elapsedSquared * inverseSpan;
    cubicWeight = 2.0f * cubicTerm * inverseSpan;
    squareWeight = 3.0f * elapsedSquared * inverseSpanSquared;
    fromWeight = cubicWeight - squareWeight;
    toWeight = -cubicWeight + squareWeight;
    fromSlopeWeight = elapsed + (cubicTerm - quadraticTerm - quadraticTerm);
    toSlopeWeight = cubicTerm - quadraticTerm;
    fromTerm = 6.0f * elapsedSquared * inverseSpanSquared * inverseSpan;
    middleTerm = 6.0f * elapsed * inverseSpanSquared;
    stepTerm = 2.0f * elapsed * inverseSpan;
    toSlopeTerm = squareWeight - stepTerm;

    fromValue = from->value;
    fromSlope = from->tangentOut;
    toValue = to->value;
    toSlope = to->tangentIn;

    *value = fromValue * (1.0f + fromWeight) + toValue * toWeight + fromSlope * fromSlopeWeight +
             toSlope * toSlopeWeight;
    *slope = fromValue * (fromTerm - middleTerm) + toValue * (-fromTerm + middleTerm) +
             fromSlope * (1.0f + (toSlopeTerm - stepTerm)) + toSlope * toSlopeTerm;
}

/* The derivative of MotionHermiteEvalValue with respect to the frame. */
float MotionHermiteEvalSlope(MotionKey *from, MotionKey *to, float frame) {
    float elapsed;
    float elapsedSquared;
    float inverseSpan;
    float inverseSpanSquared;
    float fromTerm;
    float middleTerm;
    float stepTerm;
    float squareWeight;
    float toSlopeTerm;

    elapsed = frame - from->time;
    elapsedSquared = elapsed * elapsed;
    inverseSpan = 1.0f / (to->time - from->time);
    inverseSpanSquared = inverseSpan * inverseSpan;
    fromTerm = 6.0f * elapsedSquared * inverseSpanSquared * inverseSpan;
    middleTerm = 6.0f * elapsed * inverseSpanSquared;
    stepTerm = 2.0f * elapsed * inverseSpan;
    /* Matching workaround: squareWeight is a separate local, as in MotionHermiteEvalBoth. Written
     * inline in the subtraction of stepTerm, the multiply and the subtraction compile to a fused
     * fmsubs, which the original does not have. Revisit if another compiler version or a
     * -fp_contract setting is found for this code. */
    squareWeight = 3.0f * elapsedSquared * inverseSpanSquared;
    toSlopeTerm = squareWeight - stepTerm;

    return from->value * (fromTerm - middleTerm) + to->value * (-fromTerm + middleTerm) +
           from->tangentOut * (1.0f + (toSlopeTerm - stepTerm)) + to->tangentIn * toSlopeTerm;
}

/* The cubic Hermite interpolation of the value between two keys, with the tangentOut of the first
 * and the tangentIn of the second. */
float MotionHermiteEvalValue(MotionKey *from, MotionKey *to, float frame) {
    float elapsed;
    float elapsedSquared;
    float inverseSpanSquared;
    float cubicTerm;
    float quadraticTerm;
    float cubicWeight;
    float squareWeight;
    float fromWeight;
    float toWeight;
    float fromSlopeWeight;
    float toSlopeWeight;
    float inverseSpan;

    elapsed = frame - from->time;
    elapsedSquared = elapsed * elapsed;
    inverseSpan = 1.0f / (to->time - from->time);
    inverseSpanSquared = inverseSpan * inverseSpan;
    cubicTerm = inverseSpanSquared * (elapsedSquared * elapsed);
    quadraticTerm = elapsedSquared * inverseSpan;
    cubicWeight = 2.0f * cubicTerm * inverseSpan;
    squareWeight = 3.0f * elapsedSquared * inverseSpanSquared;
    fromWeight = cubicWeight - squareWeight;
    toWeight = -cubicWeight + squareWeight;
    fromSlopeWeight = elapsed + (cubicTerm - quadraticTerm - quadraticTerm);
    toSlopeWeight = cubicTerm - quadraticTerm;

    return from->value * (1.0f + fromWeight) + to->value * toWeight +
           from->tangentOut * fromSlopeWeight + to->tangentIn * toSlopeWeight;
}

void MotionPlaybackSetRange(MotionRange *range) {
    g_motionPlayback.startFrame = range->startFrame;
    g_motionPlayback.endFrame = range->endFrame;
    g_motionPlayback.speed = range->speed;
    g_motionPlayback.currentFrame = range->currentFrame;
}

void MotionPlaybackInit(void) {
    memset(&g_motionPlayback, 0, sizeof(g_motionPlayback));
    g_motionPlayback.interpolateValue = MotionHermiteEvalValue;
    g_motionPlayback.interpolateSlope = MotionHermiteEvalSlope;
    g_motionPlayback.interpolateBoth = MotionHermiteEvalBoth;
    g_motionPlayback.unknown10 = 0;
}
