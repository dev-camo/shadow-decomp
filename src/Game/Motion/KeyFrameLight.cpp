/* The light motions of the key frame files: the values of a motion at a frame, their use for a
 * light, and the byte order of a light's record. USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P)
 * 0x800106B4-0x8001102C. The file name is inferred (see KeyFrameFile.cpp). That these
 * functions had a file of their own follows from the PS2 release (SLUS-21261), which has them at
 * another place (0x401730-0x401B94) than the functions of the key frame files (0x3CB3E0) and the
 * motions (0x3CB520). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Motion/KeyFrameLight.h"
#include "Game/Motion/KeyFrameMotion.h"
#include "Game/Motion/KeyFrameSwap.h"

/* Stores the values of a point light in its record. The North American Xbox release has it as a
 * function of its own (0x24190); here and in the PS2 release (SLUS-21261) the compiler expands
 * it. */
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
    if (sample.m_flags & LightMotionSample::FLAG_FALLOFF_START) {
        record->falloffStart = sample.m_falloffStart;
    }
    //! @bug The end of the falloff is stored as its start. The PS2 and the North American Xbox
    //! release have this mistake as well.
    if (sample.m_flags & LightMotionSample::FLAG_FALLOFF_END) {
        record->falloffStart = sample.m_falloffEnd;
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
    if (sample.m_flags & LightMotionSample::FLAG_INTENSITY) {
        record->intensity = sample.m_intensity;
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
        switch (track->type & KeyFrameTrack::TARGET_MASK) {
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
        case LightMotionSample::TRACK_INTENSITY:
            if (SampleFloatTrack(&sample->m_intensity, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_INTENSITY;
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
        case LightMotionSample::TRACK_FALLOFF_START:
            if (SampleFloatTrack(&sample->m_falloffStart, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_FALLOFF_START;
            }
            break;
        case LightMotionSample::TRACK_FALLOFF_END:
            if (SampleFloatTrack(&sample->m_falloffEnd, track, frame)) {
                sample->m_flags |= LightMotionSample::FLAG_FALLOFF_END;
            }
            break;
        }
    }
}

#ifndef PLATFORM_PS2
void SwapKeyFrameLight(KeyFrameLight *light) {
    SwapWord(&light->m_type);
    SwapWord(&light->m_record->flags);
    SwapWord(&light->m_record->color.red);
    SwapWord(&light->m_record->color.green);
    SwapWord(&light->m_record->color.blue);
    SwapWord(&light->m_record->color.alpha);
    SwapWord(&light->m_record->intensity);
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
        SwapWord(&record->falloffStart);
        SwapWord(&record->falloffEnd);
        break;
    }
    case KeyFrameLight::TYPE_TARGET_SPOT: {
        TargetSpotLightRecord *record = static_cast<TargetSpotLightRecord *>(light->m_record);
        SwapWord(&record->position.x);
        SwapWord(&record->position.y);
        SwapWord(&record->position.z);
        SwapWord(&record->target.x);
        SwapWord(&record->target.y);
        SwapWord(&record->target.z);
        SwapWord(&record->innerAngle);
        SwapWord(&record->outerAngle);
        SwapWord(&record->falloffStart);
        SwapWord(&record->falloffEnd);
        break;
    }
    case KeyFrameLight::TYPE_ROTATION_SPOT: {
        RotationSpotLightRecord *record = static_cast<RotationSpotLightRecord *>(light->m_record);
        SwapWord(&record->position.x);
        SwapWord(&record->position.y);
        SwapWord(&record->position.z);
        SwapWord(&record->rotationType);
        SwapWord(&record->rotation[0]);
        SwapWord(&record->rotation[1]);
        SwapWord(&record->rotation[2]);
        SwapWord(&record->innerAngle);
        SwapWord(&record->outerAngle);
        SwapWord(&record->falloffStart);
        SwapWord(&record->falloffEnd);
        break;
    }
    case KeyFrameLight::TYPE_SPECULAR: {
        SpecularLightRecord *record = static_cast<SpecularLightRecord *>(light->m_record);
        //! @bug The x of the direction is the word that has been reversed above as the intensity.
        //! Reversed a second time, it has the byte order of the file again.
        SwapWord(&record->intensity);
        SwapWord(&record->directionY);
        SwapWord(&record->directionZ);
        break;
    }
    }
}
#endif
