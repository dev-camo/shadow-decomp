/* Camera motion tracks: reading a track's keys at a time, advancing a motion's time and finding a
 * motion's data in a camera resource file. USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P)
 * 0x800115DC-0x800122A0. The file name is a placeholder after its first function. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). The template
 * instances follow them: the two readers' instances at 0x80011E38-0x80012190, then the key
 * search's at 0x80012190-0x800122A0. Each group comes out in the reverse of the order in which the
 * calls creating them were compiled, as template instances do. */
#include "Game/CameraModeUser.h"
#include "Game/UnkCameraResource_80011CE8.h"
#include <cstdlib>

/* A key of a linear track: the value at a time (placeholder name). */
template <class T> struct UnkLinearKey {
    float m_time;
    T m_value;
};

/* A key of a Hermite track: the value and its incoming and outgoing tangents at a time
 * (placeholder name). */
template <class T> struct UnkHermiteKey {
    float m_time;
    T m_value;
    float m_inTangent;
    float m_outTangent;
};

/* The keys of angle tracks, whose times and angles are 16-bit integers (placeholder names). */
struct UnkAngleKey {
    /* 0x0 */ s16 m_time;
    /* 0x2 */ s16 m_value;
};
CHECK_SIZEOF(UnkAngleKey, 0x4);
struct UnkAngleHermiteKey {
    /* 0x0 */ s16 m_time;
    /* 0x2 */ s16 m_value;
    /* 0x4 */ float m_inTangent;
    /* 0x8 */ float m_outTangent;
};
CHECK_SIZEOF(UnkAngleHermiteKey, 0xC);

/* Returns the index of the last of the count keys whose time is at most time, or 0 (name
 * inferred). Defined at the end of the file. */
template <class Key> u32 FindKey(const Key *keys, u32 count, float time);

/* The linear and Hermite readers of float and integer keys (names inferred). Each stores the
 * last key's value when time is at or after it (behaviour from their bodies). Unchecked: count
 * must be at least 1, the keys must be sorted by time, and two keys that a time falls between
 * must have different times (the duration divides). For integer keys, the difference of two
 * values must fit in s32 before it becomes a float, and the interpolated value must fit in s32
 * when it is truncated back. */
template <class T>
void InterpolateLinear(T *value, float time, const UnkLinearKey<T> *keys, u32 count) {
    u32 index = FindKey(keys, count, time);
    const UnkLinearKey<T> *key = &keys[index];
    if (index < count - 1) {
        const UnkLinearKey<T> *next = key + 1;
        float weight = (next->m_time - time) / (next->m_time - key->m_time);
        *value = key->m_value * weight + next->m_value * (1.0f - weight);
    } else {
        *value = key->m_value;
    }
}

template <class T>
void InterpolateHermite(T *value, float time, const UnkHermiteKey<T> *keys, u32 count) {
    u32 index = FindKey(keys, count, time);
    const UnkHermiteKey<T> *key = &keys[index];
    if (index < count - 1) {
        const UnkHermiteKey<T> *next = key + 1;
        float duration = next->m_time - key->m_time;
        float delta = next->m_value - key->m_value;
        float t = (time - key->m_time) / duration;
        float a = -2.0f * delta + duration * (key->m_outTangent + next->m_inTangent);
        float b = 3.0f * delta - duration * (2.0f * key->m_outTangent + next->m_inTangent);
        float c = duration * key->m_outTangent;
        *value = ((a * t + b) * t + c) * t + key->m_value;
    } else {
        *value = key->m_value;
    }
}

extern "C" {

/* Return the index of the last of the count angle keys whose time is at most time, or 0. The keys
 * must be sorted by time (behaviour from their bodies). */
u32 fn_80011DD0(const UnkAngleKey *keys, u32 count, float time) {
    u32 low = 0;
    while (count - low > 1) {
        u32 middle = (low + count) / 2;
        if (time >= keys[middle].m_time) {
            low = middle;
        } else {
            count = middle;
        }
    }
    return low;
}

u32 fn_80011D68(const UnkAngleHermiteKey *keys, u32 count, float time) {
    u32 low = 0;
    while (count - low > 1) {
        u32 middle = (low + count) / 2;
        if (time >= keys[middle].m_time) {
            low = middle;
        } else {
            count = middle;
        }
    }
    return low;
}

void *fn_80011CE8(UnkCameraResource_80011CE8 *resource, int kind) {
    UnkCameraResourceChunk_800105C8 *chunk = NULL;
    UnkCameraResourceChunk_800105C8 *chunks =
        (UnkCameraResourceChunk_800105C8 *)((u8 *)resource + resource->field_0xC);
    switch (kind) {
    case 2:
        chunk = fn_800105C8(chunks, "NSMC");
        break;
    case 3:
        break;
    case 4:
        chunk = fn_800105C8(chunks, "NSML");
        break;
    }
    if (chunk != NULL) {
        return (u8 *)chunk + chunk->field_0x8;
    }
    return NULL;
}

/* The speed's sign is tested again inside the 0x80000 cases although the outer tests already
 * imply it; the original's code has both tests. */
int fn_80011B7C(const UnkCameraMotion_80012510 *motion, float *time, float *speed) {
    float newTime = *time;
    newTime += *speed;
    int reachedEnd = 0;
    if (newTime >= motion->field_0x8 && *speed > 0.0f) {
        switch (motion->field_0x0 & 0xFF0000) {
        case 0x10000:
            break;
        case 0x20000:
            newTime = motion->field_0x8;
            break;
        case 0x40000: {
            float length = motion->field_0x8 - motion->field_0x4;
            do {
                newTime -= length;
            } while (newTime > motion->field_0x8);
            break;
        }
        case 0x80000:
            if (*speed > 0.0f) {
                newTime = 2.0f * motion->field_0x8 - newTime;
                *speed = -*speed;
            } else {
                newTime = motion->field_0x8;
            }
            break;
        }
        reachedEnd = 1;
    } else if (newTime <= motion->field_0x4 && *speed < 0.0f) {
        switch (motion->field_0x0 & 0xFF0000) {
        case 0x10000:
            break;
        case 0x20000:
            newTime = motion->field_0x4;
            break;
        case 0x40000: {
            float length = motion->field_0x8 - motion->field_0x4;
            do {
                newTime += length;
            } while (newTime < motion->field_0x4);
            break;
        }
        case 0x80000:
            if (*speed < 0.0f) {
                newTime = 2.0f * motion->field_0x4 - newTime;
                *speed = -*speed;
            } else {
                newTime = motion->field_0x4;
            }
            break;
        }
        reachedEnd = 1;
    }
    *time = newTime;
    return reachedEnd;
}
}

/* Applies the track's range mode to a time before its start or after its end: a clamped track
 * moves it to that end, a looping track moves it by whole lengths into the range (name
 * inferred). A looping track must have an end after its start.
 * Matching workaround: inferred inline helper. The same code is expanded at the start of both
 * fn_80011A34 and fn_8001188C, and writing it out in each changes both functions. Revisit if
 * another build names the helper or keeps an out-of-line copy. */
static inline float ApplyTrackRange(const UnkCameraTrack_8000F9E8 *track, float time) {
    if (time < track->field_0x14) {
        switch (track->field_0x4 & 0xFF0000) {
        case 0x10000:
            break;
        case 0x20000:
            time = track->field_0x14;
            break;
        case 0x40000: {
            float length = track->field_0x18 - track->field_0x14;
            do {
                time += length;
            } while (time < track->field_0x14);
            break;
        }
        }
    } else if (time > track->field_0x18) {
        switch (track->field_0x4 & 0xFF0000) {
        case 0x10000:
            break;
        case 0x20000:
            time = track->field_0x18;
            break;
        case 0x40000: {
            float length = track->field_0x18 - track->field_0x14;
            do {
                time -= length;
            } while (time > track->field_0x18);
            break;
        }
        }
    }
    return time;
}

extern "C" {

int fn_80011A34(float *value, const UnkCameraTrack_8000F9E8 *track, float time) {
    time = ApplyTrackRange(track, time);
    if (time < track->field_0x14 || time > track->field_0x18) {
        return 0;
    }
    switch (track->field_0x4 & 0xFFFF) {
    case 2:
    case 4:
        InterpolateLinear(value, time, (const UnkLinearKey<float> *)track->field_0x24,
                          track->field_0x1C);
        break;
    case 0x20:
        InterpolateHermite(value, time, (const UnkHermiteKey<float> *)track->field_0x24,
                           track->field_0x1C);
        break;
    }
    return 1;
}

/* The linear and Hermite readers of angle keys: the later angle is moved by a whole turn (0x10000)
 * when the two differ by more than half a turn, 0x8000 (behaviour from their bodies). They have
 * the same unchecked requirements as the readers above: count at least 1, sorted keys, and
 * different times for the two keys a time falls between; the result is truncated to s32. */
void fn_80011758(s32 *value, float time, const UnkAngleKey *keys, u32 count);
void fn_800115DC(s32 *value, float time, const UnkAngleHermiteKey *keys, u32 count);

int fn_8001188C(s32 *value, const UnkCameraTrack_8000F9E8 *track, float time) {
    time = ApplyTrackRange(track, time);
    if (time < track->field_0x14 || time > track->field_0x18) {
        return 0;
    }
    if (track->field_0x0 & 0x10) {
        switch (track->field_0x4 & 0xFFFF) {
        case 2:
        case 4:
            fn_80011758(value, time, (const UnkAngleKey *)track->field_0x24, track->field_0x1C);
            break;
        case 0x20:
            fn_800115DC(value, time, (const UnkAngleHermiteKey *)track->field_0x24,
                        track->field_0x1C);
            break;
        }
    } else {
        switch (track->field_0x4 & 0xFFFF) {
        case 2:
            InterpolateLinear(value, time, (const UnkLinearKey<s32> *)track->field_0x24,
                              track->field_0x1C);
            break;
        case 4:
            return 0;
        case 0x20:
            InterpolateHermite(value, time, (const UnkHermiteKey<s32> *)track->field_0x24,
                               track->field_0x1C);
            break;
        }
    }
    return 1;
}

void fn_80011758(s32 *value, float time, const UnkAngleKey *keys, u32 count) {
    u32 index = fn_80011DD0(keys, count, time);
    const UnkAngleKey *key = &keys[index];
    if (index < count - 1) {
        float weight = (key[1].m_time - time) / (key[1].m_time - key[0].m_time);
        s32 from = key[0].m_value;
        s32 to = key[1].m_value;
        if (labs(to - from) > 0x8000) {
            to += (to >= 0) ? -0x10000 : 0x10000;
        }
        *value = from * weight + to * (1.0f - weight);
    } else {
        *value = key->m_value;
    }
}

void fn_800115DC(s32 *value, float time, const UnkAngleHermiteKey *keys, u32 count) {
    u32 index = fn_80011D68(keys, count, time);
    const UnkAngleHermiteKey *key = &keys[index];
    if (index < count - 1) {
        const UnkAngleHermiteKey *next = key + 1;
        float duration = next->m_time - key->m_time;
        s32 from = key->m_value;
        s32 to = next->m_value;
        if (labs(to - from) > 0x8000) {
            to += (to >= 0) ? -0x10000 : 0x10000;
        }
        float outTangent = key->m_outTangent;
        float inTangent = next->m_inTangent;
        float delta = to - from;
        float t = (time - key->m_time) / duration;
        float a = -2.0f * delta + duration * (outTangent + inTangent);
        float b = 3.0f * delta - duration * (2.0f * outTangent + inTangent);
        *value = ((a * t + b) * t + duration * outTangent) * t + from;
    } else {
        *value = key->m_value;
    }
}
}

/* The keys must be sorted by time. Its four instances follow this file's functions
 * (USA (GUPE8P) 0x80012190-0x800122A0), one for each key type. */
template <class Key> u32 FindKey(const Key *keys, u32 count, float time) {
    u32 low = 0;
    while (count - low > 1) {
        u32 middle = (low + count) / 2;
        if (time >= keys[middle].m_time) {
            low = middle;
        } else {
            count = middle;
        }
    }
    return low;
}
