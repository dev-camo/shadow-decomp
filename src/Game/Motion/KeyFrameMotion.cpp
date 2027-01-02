/* The motions of the key frame files: finding a motion in a file, moving on in it and reading its
 * tracks, and the byte order of its data. USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P)
 * 0x8001102C-0x800122A0. The file name is inferred (see KeyFrameFile.cpp). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). The template
 * instances follow them: first those that the functions use, the key search's for the angle keys
 * (0x80011D68-0x80011E38) and the two readers' (0x80011E38-0x80012190), then those that the readers
 * use, the key search's for the other keys (0x80012190-0x800122A0). The compiler puts the instances
 * of the template that is defined last first in each group. */
#include "Game/Motion/KeyFrameMotion.h"
#include "Game/Motion/KeyFrameFile.h"
#include "Game/Motion/KeyFrameSwap.h"
#include <cmath>

/* The keys of a track with linear and with Hermite interpolation, whose values are floats or 32-bit
 * angles: a value at a frame, and the tangents in front of the key and behind it. */
template <class T> struct LinearKey {
    float frame;
    T value;
};

template <class T> struct HermiteKey {
    float frame;
    T value;
    float inTangent;
    float outTangent;
};

/* The same for a track whose angles and frames are 16-bit integers. */
struct LinearAngleKey {
    /* 0x0 */ s16 frame;
    /* 0x2 */ s16 angle;
};
CHECK_SIZEOF(LinearAngleKey, 0x4);

struct HermiteAngleKey {
    /* 0x0 */ s16 frame;
    /* 0x2 */ s16 angle;
    /* 0x4 */ float inTangent;
    /* 0x8 */ float outTangent;
};
CHECK_SIZEOF(HermiteAngleKey, 0xC);

/* The linear and Hermite readers of float and 32-bit keys. Each stores the last key's value when
 * frame is at or after it. Unchecked: count must be at least 1, the keys must be sorted by frame,
 * and two keys that a frame falls between must have different frames (the duration divides). For
 * 32-bit keys, the difference of two values must fit in s32 before it becomes a float, and the
 * interpolated value must fit in s32 when it is truncated back. */
template <class T>
void InterpolateLinear(T *value, float frame, const LinearKey<T> *keys, u32 count) {
    u32 index = FindKey(keys, count, frame);
    const LinearKey<T> *key = &keys[index];
    if (index < count - 1) {
        const LinearKey<T> *next = key + 1;
        float weight = (next->frame - frame) / (next->frame - key->frame);
        *value = key->value * weight + next->value * (1.0f - weight);
    } else {
        *value = key->value;
    }
}

template <class T>
void InterpolateHermite(T *value, float frame, const HermiteKey<T> *keys, u32 count) {
    u32 index = FindKey(keys, count, frame);
    const HermiteKey<T> *key = &keys[index];
    if (index < count - 1) {
        const HermiteKey<T> *next = key + 1;
        float duration = next->frame - key->frame;
        float delta = next->value - key->value;
        float t = (frame - key->frame) / duration;
        float a = -2.0f * delta + duration * (key->outTangent + next->inTangent);
        float b = 3.0f * delta - duration * (2.0f * key->outTangent + next->inTangent);
        float c = duration * key->outTangent;
        *value = ((a * t + b) * t + c) * t + key->value;
    } else {
        *value = key->value;
    }
}

/* Returns the index of the last of the count keys whose frame is at most frame, or 0. The keys must
 * be sorted by frame. The readers above find it by the types of their arguments when they are
 * instantiated; if it were declared in front of them, its six instances would stand together at the
 * end of the object. */
template <class Key> u32 FindKey(const Key *keys, u32 count, float frame) {
    u32 low = 0;
    while (count - low > 1) {
        u32 middle = (low + count) / 2;
        if (frame >= keys[middle].frame) {
            low = middle;
        } else {
            count = middle;
        }
    }
    return low;
}

KeyFrameMotion *GetKeyFrameMotion(KeyFrameFile *file, int type) {
    KeyFrameFileChunk *chunk = NULL;
    KeyFrameFileChunk *chunks =
        reinterpret_cast<KeyFrameFileChunk *>(reinterpret_cast<u8 *>(file) + file->dataOffset);
    switch (type) {
    case KeyFrameMotion::TYPE_CAMERA:
        chunk = FindKeyFrameFileChunk(chunks, "NSMC");
        break;
    case KeyFrameMotion::TYPE_LIGHT:
        chunk = FindKeyFrameFileChunk(chunks, "NSML");
        break;
    }
    if (chunk) {
        return reinterpret_cast<KeyFrameMotion *>(reinterpret_cast<u8 *>(chunk) +
                                                  chunk->dataOffset);
    }
    return NULL;
}

/* The speed's sign is tested again inside the PingPong cases although the outer tests already imply
 * it; the original's code has both tests. */
int AdvanceMotionFrame(const KeyFrameMotion *motion, float *frame, float *speed) {
    float newFrame = *frame;
    newFrame += *speed;
    int reachedEnd = 0;
    if (newFrame >= motion->endFrame && *speed > 0.0f) {
        switch (motion->type & KeyFrameRepeat::Mask) {
        case KeyFrameRepeat::None:
            break;
        case KeyFrameRepeat::Clamp:
            newFrame = motion->endFrame;
            break;
        case KeyFrameRepeat::Loop: {
            float length = motion->endFrame - motion->startFrame;
            do {
                newFrame -= length;
            } while (newFrame > motion->endFrame);
            break;
        }
        case KeyFrameRepeat::PingPong:
            if (*speed > 0.0f) {
                newFrame = 2.0f * motion->endFrame - newFrame;
                *speed = -*speed;
            } else {
                newFrame = motion->endFrame;
            }
            break;
        }
        reachedEnd = 1;
    } else if (newFrame <= motion->startFrame && *speed < 0.0f) {
        switch (motion->type & KeyFrameRepeat::Mask) {
        case KeyFrameRepeat::None:
            break;
        case KeyFrameRepeat::Clamp:
            newFrame = motion->startFrame;
            break;
        case KeyFrameRepeat::Loop: {
            float length = motion->endFrame - motion->startFrame;
            do {
                newFrame += length;
            } while (newFrame < motion->startFrame);
            break;
        }
        case KeyFrameRepeat::PingPong:
            if (*speed < 0.0f) {
                newFrame = 2.0f * motion->startFrame - newFrame;
                *speed = -*speed;
            } else {
                newFrame = motion->startFrame;
            }
            break;
        }
        reachedEnd = 1;
    }
    *frame = newFrame;
    return reachedEnd;
}

/* Applies the track's KeyFrameRepeat to a frame before its start or after its end: a clamped track
 * moves it to that end, a looping track moves it by whole lengths into the range. A looping track
 * must have an end after its start. The PS2 release (SLUS-21261) has it as an ordinary function in
 * front of its two callers (0x3CB690), and the North American Xbox release calls it as well
 * (0x24420); here the compiler expands it in both. */
static float ApplyTrackRange(const KeyFrameTrack *track, float frame);

int SampleFloatTrack(float *value, const KeyFrameTrack *track, float frame) {
    frame = ApplyTrackRange(track, frame);
    if (frame < track->startFrame || frame > track->endFrame) {
        return 0;
    }
    switch (track->interpolation & KeyFrameTrack::INTERPOLATION_MASK) {
    case KeyFrameTrack::INTERPOLATION_LINEAR:
    case KeyFrameTrack::INTERPOLATION_CONSTANT:
        InterpolateLinear(value, frame, static_cast<const LinearKey<float> *>(track->keys),
                          track->keyCount);
        break;
    case KeyFrameTrack::INTERPOLATION_HERMITE:
        InterpolateHermite(value, frame, static_cast<const HermiteKey<float> *>(track->keys),
                           track->keyCount);
        break;
    }
    return 1;
}

/* The linear and Hermite readers of 16-bit keys: the later angle is moved by a whole turn (0x10000)
 * when the two differ by more than half a turn, 0x8000. Both stay calls in SampleAngleTrack (USA
 * (GUPE8P) 0x800119B8 and 0x800119C8), because each contains a call that could be expanded as well,
 * std::abs. They have the same unchecked requirements as the readers above: count at least 1,
 * sorted keys, and different frames for the two keys a frame falls between; the result is truncated
 * to s32. */
void InterpolateLinearAngle(s32 *angle, float frame, const LinearAngleKey *keys, u32 count);
void InterpolateHermiteAngle(s32 *angle, float frame, const HermiteAngleKey *keys, u32 count);

int SampleAngleTrack(s32 *angle, const KeyFrameTrack *track, float frame) {
    frame = ApplyTrackRange(track, frame);
    if (frame < track->startFrame || frame > track->endFrame) {
        return 0;
    }
    if (track->type & KeyFrameTrack::KEY_ANGLE16) {
        switch (track->interpolation & KeyFrameTrack::INTERPOLATION_MASK) {
        case KeyFrameTrack::INTERPOLATION_LINEAR:
        case KeyFrameTrack::INTERPOLATION_CONSTANT:
            InterpolateLinearAngle(angle, frame, static_cast<const LinearAngleKey *>(track->keys),
                                   track->keyCount);
            break;
        case KeyFrameTrack::INTERPOLATION_HERMITE:
            InterpolateHermiteAngle(angle, frame, static_cast<const HermiteAngleKey *>(track->keys),
                                    track->keyCount);
            break;
        }
    } else {
        switch (track->interpolation & KeyFrameTrack::INTERPOLATION_MASK) {
        case KeyFrameTrack::INTERPOLATION_LINEAR:
            InterpolateLinear(angle, frame, static_cast<const LinearKey<s32> *>(track->keys),
                              track->keyCount);
            break;
        case KeyFrameTrack::INTERPOLATION_CONSTANT:
            return 0;
        case KeyFrameTrack::INTERPOLATION_HERMITE:
            InterpolateHermite(angle, frame, static_cast<const HermiteKey<s32> *>(track->keys),
                               track->keyCount);
            break;
        }
    }
    return 1;
}

static float ApplyTrackRange(const KeyFrameTrack *track, float frame) {
    if (frame < track->startFrame) {
        switch (track->interpolation & KeyFrameRepeat::Mask) {
        case KeyFrameRepeat::None:
            break;
        case KeyFrameRepeat::Clamp:
            frame = track->startFrame;
            break;
        case KeyFrameRepeat::Loop: {
            float length = track->endFrame - track->startFrame;
            do {
                frame += length;
            } while (frame < track->startFrame);
            break;
        }
        }
    } else if (frame > track->endFrame) {
        switch (track->interpolation & KeyFrameRepeat::Mask) {
        case KeyFrameRepeat::None:
            break;
        case KeyFrameRepeat::Clamp:
            frame = track->endFrame;
            break;
        case KeyFrameRepeat::Loop: {
            float length = track->endFrame - track->startFrame;
            do {
                frame -= length;
            } while (frame > track->endFrame);
            break;
        }
        }
    }
    return frame;
}

void InterpolateLinearAngle(s32 *angle, float frame, const LinearAngleKey *keys, u32 count) {
    u32 index = FindKey(keys, count, frame);
    const LinearAngleKey *key = &keys[index];
    if (index < count - 1) {
        float weight = (key[1].frame - frame) / (key[1].frame - key[0].frame);
        s32 from = key[0].angle;
        s32 to = key[1].angle;
        if (std::abs(to - from) > 0x8000) {
            to += (to >= 0) ? -0x10000 : 0x10000;
        }
        *angle = from * weight + to * (1.0f - weight);
    } else {
        *angle = key->angle;
    }
}

void InterpolateHermiteAngle(s32 *angle, float frame, const HermiteAngleKey *keys, u32 count) {
    u32 index = FindKey(keys, count, frame);
    const HermiteAngleKey *key = &keys[index];
    if (index < count - 1) {
        const HermiteAngleKey *next = key + 1;
        float duration = next->frame - key->frame;
        s32 from = key->angle;
        s32 to = next->angle;
        if (std::abs(to - from) > 0x8000) {
            to += (to >= 0) ? -0x10000 : 0x10000;
        }
        float outTangent = key->outTangent;
        float inTangent = next->inTangent;
        float delta = to - from;
        float t = (frame - key->frame) / duration;
        float a = -2.0f * delta + duration * (outTangent + inTangent);
        float b = 3.0f * delta - duration * (2.0f * outTangent + inTangent);
        *angle = ((a * t + b) * t + duration * outTangent) * t + from;
    } else {
        *angle = key->angle;
    }
}

#ifndef PLATFORM_PS2
/* Reverse the byte order of a key. */
void SwapKey(LinearAngleKey *key);
void SwapKey(LinearKey<s32> *key);
void SwapKey(HermiteAngleKey *key);
void SwapKey(HermiteKey<s32> *key);
void SwapKey(LinearKey<float> *key);
void SwapKey(HermiteKey<float> *key);

void SwapKeyFrameMotion(KeyFrameMotion *motion) {
    SwapWord(&motion->type);
    SwapWord(&motion->startFrame);
    SwapWord(&motion->endFrame);
    SwapWord(&motion->trackCount);
    KeyFrameTrack *track = motion->tracks;
    for (int i = 0; i < motion->trackCount; i++, track++) {
        SwapWord(&track->type);
        SwapWord(&track->interpolation);
        SwapWord(&track->id);
        SwapWord(&track->motionStartFrame);
        SwapWord(&track->motionEndFrame);
        SwapWord(&track->startFrame);
        SwapWord(&track->endFrame);
        SwapWord(&track->keyCount);
        SwapWord(&track->keySize);
        switch (track->type & KeyFrameTrack::KEY_MASK) {
        case KeyFrameTrack::KEY_FRAME_FLOAT:
            switch (track->interpolation & KeyFrameTrack::INTERPOLATION_MASK) {
            case KeyFrameTrack::INTERPOLATION_LINEAR:
            case KeyFrameTrack::INTERPOLATION_CONSTANT: {
                LinearKey<float> *key = static_cast<LinearKey<float> *>(track->keys);
                for (int j = 0; j < track->keyCount; j++) {
                    SwapKey(key);
                    key++;
                }
                break;
            }
            case KeyFrameTrack::INTERPOLATION_HERMITE: {
                HermiteKey<float> *key = static_cast<HermiteKey<float> *>(track->keys);
                for (int j = 0; j < track->keyCount; j++) {
                    SwapKey(key);
                    key++;
                }
                break;
            }
            }
            break;
        case KeyFrameTrack::KEY_ANGLE32:
            switch (track->interpolation & KeyFrameTrack::INTERPOLATION_MASK) {
            case KeyFrameTrack::INTERPOLATION_LINEAR:
            case KeyFrameTrack::INTERPOLATION_CONSTANT: {
                LinearKey<s32> *key = static_cast<LinearKey<s32> *>(track->keys);
                for (int j = 0; j < track->keyCount; j++) {
                    SwapKey(key);
                    key++;
                }
                break;
            }
            case KeyFrameTrack::INTERPOLATION_HERMITE: {
                HermiteKey<s32> *key = static_cast<HermiteKey<s32> *>(track->keys);
                for (int j = 0; j < track->keyCount; j++) {
                    SwapKey(key);
                    key++;
                }
                break;
            }
            }
            break;
        case KeyFrameTrack::KEY_ANGLE16:
        case KeyFrameTrack::KEY_ANGLE16 | KeyFrameTrack::KEY_FRAME16:
            switch (track->interpolation & KeyFrameTrack::INTERPOLATION_MASK) {
            case KeyFrameTrack::INTERPOLATION_LINEAR:
            case KeyFrameTrack::INTERPOLATION_CONSTANT: {
                LinearAngleKey *key = static_cast<LinearAngleKey *>(track->keys);
                for (int j = 0; j < track->keyCount; j++) {
                    SwapKey(key);
                    key++;
                }
                break;
            }
            case KeyFrameTrack::INTERPOLATION_HERMITE: {
                HermiteAngleKey *key = static_cast<HermiteAngleKey *>(track->keys);
                for (int j = 0; j < track->keyCount; j++) {
                    SwapKey(key);
                    key++;
                }
                break;
            }
            }
            break;
        }
    }
}

void SwapKey(LinearAngleKey *key) {
    SwapHalf(&key->frame);
    SwapHalf(&key->angle);
}

void SwapKey(LinearKey<s32> *key) {
    SwapWord(&key->frame);
    SwapWord(&key->value);
}

void SwapKey(HermiteAngleKey *key) {
    SwapHalf(&key->frame);
    SwapHalf(&key->angle);
    SwapWord(&key->inTangent);
    SwapWord(&key->outTangent);
}

void SwapKey(HermiteKey<s32> *key) {
    SwapWord(&key->frame);
    SwapWord(&key->value);
    SwapWord(&key->inTangent);
    SwapWord(&key->outTangent);
}

void SwapKey(LinearKey<float> *key) {
    SwapWord(&key->frame);
    SwapWord(&key->value);
}

void SwapKey(HermiteKey<float> *key) {
    SwapWord(&key->frame);
    SwapWord(&key->value);
    SwapWord(&key->inTangent);
    SwapWord(&key->outTangent);
}
#endif
