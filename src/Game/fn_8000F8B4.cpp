/* Camera motions: the byte order of a camera motion chunk, the values of a motion's tracks at a
 * time, and their application to a camera mode or to the camera manager's first entry. USA
 * (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P) 0x8000F8B4-0x800101F8. The file name is a placeholder
 * after its first function. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/CameraModeUser.h"
#include "Game/SharedConstants.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

extern "C" {

void fn_80010010(const UnkCameraMotion_80012510 *motion, float time, const Fn8040Vector3 *offset) {
    if ((motion->field_0x0 & 0xFFFF) != 2) {
        return;
    }

    Fn8040Vector3 start(0.0f, 0.0f, -1.0f);
    Fn8040Vector3 end(0.0f, 0.0f, 0.0f);
    UnkCameraMotionSample_8000F9E8 sample;
    Fn8040Vector3 origin;
    if (offset != NULL) {
        origin = *offset;
    } else {
        origin.x = origin.y = origin.z = 0.0f;
    }

    fn_8000F9E8(&sample, motion, time);
    if (sample.m_flags & 0x1) {
        start.x = sample.m_start.x + origin.x;
    }
    if (sample.m_flags & 0x2) {
        start.y = sample.m_start.y + origin.y;
    }
    if (sample.m_flags & 0x4) {
        start.z = sample.m_start.z + origin.z;
    }
    if (sample.m_flags & 0x8) {
        end.x = sample.m_end.x + origin.x;
    }
    if (sample.m_flags & 0x10) {
        end.y = sample.m_end.y + origin.y;
    }
    if (sample.m_flags & 0x20) {
        end.z = sample.m_end.z + origin.z;
    }
    fn_8000DAB8(UnkManager_80009548::Instance(), &start, &end, 0);
    /* The original fetches the manager before it converts each angle. */
    if (sample.m_flags & 0x40) {
        UnkManager_80009548 *manager = UnkManager_80009548::Instance();
        fn_8000DA24(manager, 0, sample.field_0x18 * lbl_805FAD38 / 32768.0f);
    }
    if (sample.m_flags & 0x80) {
        UnkManager_80009548 *manager = UnkManager_80009548::Instance();
        fn_8000D988(manager, 0, sample.field_0x1C * lbl_805FAD38 / 32768.0f);
    }
}
}

UnkCameraMotionSample_8000F9E8::UnkCameraMotionSample_8000F9E8() {}

extern "C" {

void fn_8000FBFC(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode,
                 const UnkCameraMotion_80012510 *motion, const Fn8040Matrix34 *matrix, float time) {
    if ((motion->field_0x0 & 0xFFFF) != 2) {
        return;
    }

    Fn8040Vector3 start(0.0f, 0.0f, -1.0f);
    Fn8040Vector3 end(0.0f, 0.0f, 0.0f);
    UnkCameraMotionSample_8000F9E8 sample;
    float roll = 0.0f;

    fn_8000F9E8(&sample, motion, time);
    if (sample.m_flags & 0x1) {
        start.x = sample.m_start.x;
    }
    if (sample.m_flags & 0x2) {
        start.y = sample.m_start.y;
    }
    if (sample.m_flags & 0x4) {
        start.z = sample.m_start.z;
    }
    if (sample.m_flags & 0x8) {
        end.x = sample.m_end.x;
    }
    if (sample.m_flags & 0x10) {
        end.y = sample.m_end.y;
    }
    if (sample.m_flags & 0x20) {
        end.z = sample.m_end.z;
    }
    if (sample.m_flags & 0x40) {
        roll = sample.field_0x18 * lbl_805FAD38 / 32768.0f;
    }
    if (sample.m_flags & 0x80) {
        mode->SetViewAngle(sample.field_0x1C * lbl_805FAD38 / 32768.0f);
    }

    Fn8040Vector3 up(0.0f, 1.0f, 0.0f);
    Fn8040Vector3 direction;
    UnkRotation3 angles(0.0f, 0.0f, 0.0f);
    start = *matrix * start;
    end = *matrix * end;
    if (roll != 0.0f) {
        up.x = -std::sin(roll);
        up.y = std::cos(roll);
    }

    direction = end - start;
    if (direction.y != 0.0f) {
        fn_8040CE74(&direction);
        /* Tilts the up vector by the direction's pitch. */
        float sine = -direction.y;
        float upY = up.y;
        float upZ = up.z;
        float cosine = std::sqrt(1.0f - sine * sine);
        up.y = -sine * upZ + cosine * upY;
        up.z = sine * upY + cosine * upZ;
    }
    up = fn_8040B618(*matrix, up);
    angles = fn_8040F364(direction, up);
    mode->SetPoints(start, end);
    mode->SetAngles(angles);
}

void fn_8000F9E8(UnkCameraMotionSample_8000F9E8 *sample, const UnkCameraMotion_80012510 *motion,
                 float time) {
    const UnkCameraTrack_8000F9E8 *track = motion->field_0x10;

    sample->m_flags = 0;
    for (s32 i = 0; i < motion->field_0xC; i++, track++) {
        switch (track->field_0x0 & ~0xFF) {
        case 0x100:
            if (fn_80011A34(&sample->m_start.x, track, time)) {
                sample->m_flags |= 0x1;
            }
            break;
        case 0x200:
            if (fn_80011A34(&sample->m_start.y, track, time)) {
                sample->m_flags |= 0x2;
            }
            break;
        case 0x400:
            if (fn_80011A34(&sample->m_start.z, track, time)) {
                sample->m_flags |= 0x4;
            }
            break;
        case 0x40000:
            if (fn_80011A34(&sample->m_end.x, track, time)) {
                sample->m_flags |= 0x8;
            }
            break;
        case 0x80000:
            if (fn_80011A34(&sample->m_end.y, track, time)) {
                sample->m_flags |= 0x10;
            }
            break;
        case 0x100000:
            if (fn_80011A34(&sample->m_end.z, track, time)) {
                sample->m_flags |= 0x20;
            }
            break;
        case 0x200000:
            if (fn_8001188C(&sample->field_0x18, track, time)) {
                sample->m_flags |= 0x40;
            }
            break;
        case 0x10000000:
            if (fn_8001188C(&sample->field_0x1C, track, time)) {
                sample->m_flags |= 0x80;
            }
            break;
        }
    }
}

/* Reverses the byte order of the four bytes at value (name inferred). */
static inline void SwapBytes4(void *value) {
    u8 *bytes = (u8 *)value;
    u8 byte0 = bytes[0];
    u8 byte2 = bytes[2];
    bytes[0] = bytes[3];
    bytes[3] = byte0;
    bytes[2] = bytes[1];
    bytes[1] = byte2;
}

void fn_8000F8B4(UnkCameraChunk_8000F8B4 *chunk) {
    SwapBytes4(&chunk->field_0x0);
    if (chunk->field_0x0 != 0xFF) {
        return;
    }

    UnkCameraChunkData_8000F8B4 *data = chunk->field_0x4;
    SwapBytes4(&data->field_0x0);
    SwapBytes4(&data->field_0x4);
    SwapBytes4(&data->field_0x8);
    SwapBytes4(&data->field_0xC);
    SwapBytes4(&data->field_0x10);
    SwapBytes4(&data->field_0x14);
    SwapBytes4(&data->field_0x20);
    SwapBytes4(&data->field_0x2C);
}
}
