/* The light motions of the key frame files: the values of a motion at a frame, their use for a
 * light, and the byte order of a light's record. USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P)
 * 0x800106B4-0x8001102C. The file name is inferred (see Game/KeyFrameFile.cpp). That these
 * functions had a file of their own follows from the PS2 release (SLUS-21261), which has them at
 * another place (0x401730-0x401B94) than the functions of the key frame files (0x3CB3E0) and the
 * motions (0x3CB520). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/KeyFrameLight.h"
#include "Game/KeyFrameMotion.h"
#include "Game/KeyFrameSwap.h"

/* Stores the values of a point light in its record. The North American Xbox release has it as a
 * function of its own (0x24190); here and in the PS2 release (SLUS-21261) the compiler expands it.
 * The value of FLAG_FIELD_0x30 replaces that of FLAG_FIELD_0x2C, as in the original. */
static void ApplyToPointLight(KeyFrameLight *light, const LightMotionSample &sample) {
    PointLightRecord *record = static_cast<PointLightRecord *>(light->m_record);
    if (sample.m_flags & LightMotionSample::FLAG_POSITION_X) {
        record->position.x = sample.m_position.x;
    }
    if (sample.m_flags & LightMotionSample::FLAG_POSITION_Y) {
        record->position.y = sample.m_position.y;
    }
    if (sample.m_flags & LightMotionSample::FLAG_POSITION_Z) {
        record->position.z = sample.m_position.z;
    }
    if (sample.m_flags & LightMotionSample::FLAG_FIELD_0x2C) {
        record->field_0x24 = sample.field_0x2C;
    }
    if (sample.m_flags & LightMotionSample::FLAG_FIELD_0x30) {
        record->field_0x24 = sample.field_0x30;
    }
}

void ApplyLightMotion(KeyFrameLight *light, const KeyFrameMotion *motion, float frame) {
    if ((motion->type & KeyFrameMotion::TYPE_MASK) != KeyFrameMotion::TYPE_LIGHT) {
        return;
    }
    KeyFrameLightRecord *record = light->m_record;
    LightMotionSample sample;
    sample.m_flags = 0;
#ifndef SHADOW_MATCHING
    sample.m_angle[0] = 0;
    sample.m_angle[1] = 0;
    sample.m_angle[2] = 0;
#endif
    SampleLightMotion(&sample, motion, frame);
    record->flags = sample.m_flags;
    if (sample.m_flags & LightMotionSample::FLAG_RED) {
        record->color.red = sample.m_red;
    }
    if (sample.m_flags & LightMotionSample::FLAG_GREEN) {
        record->color.green = sample.m_green;
    }
    if (sample.m_flags & LightMotionSample::FLAG_BLUE) {
        record->color.blue = sample.m_blue;
    }
    if (sample.m_flags & LightMotionSample::FLAG_FIELD_0x10) {
        record->field_0x14 = sample.field_0x10;
    }
    switch (light->m_type & 0xFF) {
    case KeyFrameLight::TYPE_DIRECTIONAL: {
        //! @bug The three angles are copied without a test of their flags, so a motion without
        //! those tracks copies uninitialised stack words. Builds without SHADOW_MATCHING clear them
        //! before sampling.
        DirectionalLightRecord *directional =
            static_cast<DirectionalLightRecord *>(light->m_record);
        directional->angle[0] = sample.m_angle[0];
        directional->angle[1] = sample.m_angle[1];
        directional->angle[2] = sample.m_angle[2];
        break;
    }
    case KeyFrameLight::TYPE_POINT:
        ApplyToPointLight(light, sample);
        break;
    }
}

void SampleLightMotion(LightMotionSample *sample, const KeyFrameMotion *motion, float frame) {
    const KeyFrameTrack *track = motion->tracks;

    sample->m_flags = 0;
    for (s32 i = 0; i < motion->trackCount; i++, track++) {
        switch (track->type & ~KeyFrameTrack::KEY_MASK) {
        case LightMotionSample::TRACK_POSITION_X:
            if (SampleFloatTrack(&sample->m_position.x, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_POSITION_X;
            }
            break;
        case LightMotionSample::TRACK_POSITION_Y:
            if (SampleFloatTrack(&sample->m_position.y, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_POSITION_Y;
            }
            break;
        case LightMotionSample::TRACK_POSITION_Z:
            if (SampleFloatTrack(&sample->m_position.z, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_POSITION_Z;
            }
            break;
        case LightMotionSample::TRACK_RED:
            if (SampleFloatTrack(&sample->m_red, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_RED;
            }
            break;
        case LightMotionSample::TRACK_GREEN:
            if (SampleFloatTrack(&sample->m_green, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_GREEN;
            }
            break;
        case LightMotionSample::TRACK_BLUE:
            if (SampleFloatTrack(&sample->m_blue, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_BLUE;
            }
            break;
        case LightMotionSample::TRACK_FIELD_0x10:
            if (SampleFloatTrack(&sample->field_0x10, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_FIELD_0x10;
            }
            break;
        case LightMotionSample::TRACK_ANGLE_X:
            if (SampleAngleTrack(&sample->m_angle[0], track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_ANGLE_X;
            }
            break;
        case LightMotionSample::TRACK_ANGLE_Y:
            if (SampleAngleTrack(&sample->m_angle[1], track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_ANGLE_Y;
            }
            break;
        case LightMotionSample::TRACK_ANGLE_Z:
            if (SampleAngleTrack(&sample->m_angle[2], track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_ANGLE_Z;
            }
            break;
        case LightMotionSample::TRACK_FIELD_0x2C:
            if (SampleFloatTrack(&sample->field_0x2C, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_FIELD_0x2C;
            }
            break;
        case LightMotionSample::TRACK_FIELD_0x30:
            if (SampleFloatTrack(&sample->field_0x30, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_FIELD_0x30;
            }
            break;
        }
    }
}

void SwapKeyFrameLight(KeyFrameLight *light) {
    SwapWord(&light->m_type);
    SwapWord(&light->m_record->flags);
    SwapWord(&light->m_record->color.red);
    SwapWord(&light->m_record->color.green);
    SwapWord(&light->m_record->color.blue);
    SwapWord(&light->m_record->color.alpha);
    SwapWord(&light->m_record->field_0x14);
    switch (light->m_type) {
    case KeyFrameLight::TYPE_DIRECTIONAL: {
        DirectionalLightRecord *record = static_cast<DirectionalLightRecord *>(light->m_record);
        SwapWord(&record->angle[0]);
        SwapWord(&record->angle[1]);
        SwapWord(&record->angle[2]);
        break;
    }
    case KeyFrameLight::TYPE_POINT: {
        PointLightRecord *record = static_cast<PointLightRecord *>(light->m_record);
        SwapWord(&record->position.x);
        SwapWord(&record->position.y);
        SwapWord(&record->position.z);
        SwapWord(&record->field_0x24);
        SwapWord(&record->field_0x28);
        break;
    }
    case 4: {
        LightRecord4 *record = static_cast<LightRecord4 *>(light->m_record);
        SwapWord(&record->field_0x18[0]);
        SwapWord(&record->field_0x18[1]);
        SwapWord(&record->field_0x18[2]);
        SwapWord(&record->field_0x18[3]);
        SwapWord(&record->field_0x18[4]);
        SwapWord(&record->field_0x18[5]);
        SwapWord(&record->field_0x18[6]);
        SwapWord(&record->field_0x18[7]);
        SwapWord(&record->field_0x18[8]);
        SwapWord(&record->field_0x18[9]);
        break;
    }
    case 8: {
        LightRecord8 *record = static_cast<LightRecord8 *>(light->m_record);
        SwapWord(&record->field_0x18[0]);
        SwapWord(&record->field_0x18[1]);
        SwapWord(&record->field_0x18[2]);
        SwapWord(&record->field_0x18[3]);
        SwapWord(&record->field_0x18[4]);
        SwapWord(&record->field_0x18[5]);
        SwapWord(&record->field_0x18[6]);
        SwapWord(&record->field_0x18[7]);
        SwapWord(&record->field_0x18[8]);
        SwapWord(&record->field_0x18[9]);
        SwapWord(&record->field_0x18[10]);
        break;
    }
    case 16: {
        LightRecord16 *record = static_cast<LightRecord16 *>(light->m_record);
        //! @bug The word at 0x14 is reversed a second time, so it has the byte order of the file
        //! again.
        SwapWord(&record->field_0x14);
        SwapWord(&record->field_0x18[0]);
        SwapWord(&record->field_0x18[1]);
        break;
    }
    }
}
