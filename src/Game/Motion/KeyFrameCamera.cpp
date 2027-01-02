/* The camera motions of the key frame files: the values of a motion at a frame, their use for a
 * camera mode or for the view of camera unit 0, and the byte order of a camera's record. USA
 * (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P) 0x8000F8B4-0x80010290. The file name is inferred (see
 * KeyFrameFile.cpp). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Camera/CameraMode.h"
#include "Game/Motion/KeyFrameCamera.h"
#include "Game/Motion/KeyFrameMotion.h"
#include "Game/Motion/KeyFrameSwap.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Math/Geometry.h"
#include <cmath>

using SonicteamUSA::System::Camera::CameraManager;

/* Matching workaround: stands in for a function that the linker removed. A copy of an inline
 * function stands behind the first function that calls it; those of the camera manager's GetLook
 * and GetEye (USA (GUPE8P) 0x800101F8 and 0x80010244) stand behind ApplyCameraMotion, but no
 * function of this file calls them. That the function was in this file, and not at the start of the
 * next one, follows from the North American Xbox release: there the copies of GetLook (0x23C60) and
 * GetViewAngles (0x23C90) stand between ApplyCameraMotionToMode (0x23950) and ApplyCameraMotion
 * (0x23CC0), which do not call them either. So it also read the view angles. The PS2 release
 * (SLUS-21261) has GetLook's copy behind ApplyCameraMotion as well (0x3CB380). What the function
 * did with the values is not known. Revisit if a build that keeps it turns up. */
void UnkDeadStripped_800101F8(Vector3 *eye, Vector3 *look) {
    *eye = CameraManager::Instance()->GetEye(0);
    *look = CameraManager::Instance()->GetLook(0);
}

void ApplyCameraMotion(const KeyFrameMotion *motion, float frame, const Vector3 *offset) {
    if ((motion->type & KeyFrameMotion::TYPE_MASK) != KeyFrameMotion::TYPE_CAMERA) {
        return;
    }

    Vector3 eye(0.0f, 0.0f, -1.0f);
    Vector3 look(0.0f, 0.0f, 0.0f);
    CameraMotionSample sample;
    Vector3 origin;
    if (offset) {
        origin = *offset;
    } else {
        origin.x = origin.y = origin.z = 0.0f;
    }

    SampleCameraMotion(&sample, motion, frame);
    if (sample.m_flags & CameraMotionSample::FLAG_EYE_X) {
        eye.x = sample.m_eye.x + origin.x;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_EYE_Y) {
        eye.y = sample.m_eye.y + origin.y;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_EYE_Z) {
        eye.z = sample.m_eye.z + origin.z;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_LOOK_X) {
        look.x = sample.m_look.x + origin.x;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_LOOK_Y) {
        look.y = sample.m_look.y + origin.y;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_LOOK_Z) {
        look.z = sample.m_look.z + origin.z;
    }
    CameraManager::Instance()->SetPoints(eye, look, 0);
    if (sample.m_flags & CameraMotionSample::FLAG_ROLL) {
        CameraManager::Instance()->SetRoll(sample.m_roll * g_pi / 32768.0f, 0);
    }
    if (sample.m_flags & CameraMotionSample::FLAG_VIEW_ANGLE) {
        CameraManager::Instance()->SetViewAngle(sample.m_viewAngle * g_pi / 32768.0f, 0);
    }
}

CameraMotionSample::CameraMotionSample() {}

void ApplyCameraMotionToMode(
    const boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> &mode,
    const KeyFrameMotion *motion, float frame, const Matrix34 *matrix) {
    if ((motion->type & KeyFrameMotion::TYPE_MASK) != KeyFrameMotion::TYPE_CAMERA) {
        return;
    }

    Vector3 eye(0.0f, 0.0f, -1.0f);
    Vector3 look(0.0f, 0.0f, 0.0f);
    CameraMotionSample sample;
    float roll = 0.0f;

    SampleCameraMotion(&sample, motion, frame);
    if (sample.m_flags & CameraMotionSample::FLAG_EYE_X) {
        eye.x = sample.m_eye.x;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_EYE_Y) {
        eye.y = sample.m_eye.y;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_EYE_Z) {
        eye.z = sample.m_eye.z;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_LOOK_X) {
        look.x = sample.m_look.x;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_LOOK_Y) {
        look.y = sample.m_look.y;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_LOOK_Z) {
        look.z = sample.m_look.z;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_ROLL) {
        roll = sample.m_roll * g_pi / 32768.0f;
    }
    if (sample.m_flags & CameraMotionSample::FLAG_VIEW_ANGLE) {
        mode->SetViewAngle(sample.m_viewAngle * g_pi / 32768.0f);
    }

    Vector3 up(0.0f, 1.0f, 0.0f);
    Vector3 direction;
    Angle3 angles;
    eye = matrix->TransformPoint(eye);
    look = matrix->TransformPoint(look);
    if (roll != 0.0f) {
        up.x = -std::sin(roll);
        up.y = std::cos(roll);
    }

    direction = look - eye;
    if (direction.y != 0.0f) {
        direction.Normalize();
        /* Tilts the up vector by the direction's pitch. */
        float sine = -direction.y;
        float upY = up.y;
        float upZ = up.z;
        float cosine = std::sqrt(1.0f - sine * sine);
        up.y = -sine * upZ + cosine * upY;
        up.z = sine * upY + cosine * upZ;
    }
    up = matrix->TransformDirection(up);
    angles = ForwardUpToRotationZXY(direction, up);
    mode->SetPoints(eye, look);
    mode->SetAngles(angles);
}

void SampleCameraMotion(CameraMotionSample *sample, const KeyFrameMotion *motion, float frame) {
    const KeyFrameTrack *track = motion->tracks;

    sample->m_flags = 0;
    for (s32 i = 0; i < motion->trackCount; i++, track++) {
        switch (track->type & ~KeyFrameTrack::KEY_MASK) {
        case CameraMotionSample::TRACK_EYE_X:
            if (SampleFloatTrack(&sample->m_eye.x, track, frame)) {
                sample->m_flags |= CameraMotionSample::FLAG_EYE_X;
            }
            break;
        case CameraMotionSample::TRACK_EYE_Y:
            if (SampleFloatTrack(&sample->m_eye.y, track, frame)) {
                sample->m_flags |= CameraMotionSample::FLAG_EYE_Y;
            }
            break;
        case CameraMotionSample::TRACK_EYE_Z:
            if (SampleFloatTrack(&sample->m_eye.z, track, frame)) {
                sample->m_flags |= CameraMotionSample::FLAG_EYE_Z;
            }
            break;
        case CameraMotionSample::TRACK_LOOK_X:
            if (SampleFloatTrack(&sample->m_look.x, track, frame)) {
                sample->m_flags |= CameraMotionSample::FLAG_LOOK_X;
            }
            break;
        case CameraMotionSample::TRACK_LOOK_Y:
            if (SampleFloatTrack(&sample->m_look.y, track, frame)) {
                sample->m_flags |= CameraMotionSample::FLAG_LOOK_Y;
            }
            break;
        case CameraMotionSample::TRACK_LOOK_Z:
            if (SampleFloatTrack(&sample->m_look.z, track, frame)) {
                sample->m_flags |= CameraMotionSample::FLAG_LOOK_Z;
            }
            break;
        case CameraMotionSample::TRACK_ROLL:
            if (SampleAngleTrack(&sample->m_roll, track, frame)) {
                sample->m_flags |= CameraMotionSample::FLAG_ROLL;
            }
            break;
        case CameraMotionSample::TRACK_VIEW_ANGLE:
            if (SampleAngleTrack(&sample->m_viewAngle, track, frame)) {
                sample->m_flags |= CameraMotionSample::FLAG_VIEW_ANGLE;
            }
            break;
        }
    }
}

#ifndef PLATFORM_PS2
void SwapKeyFrameCamera(KeyFrameCamera *camera) {
    SwapWord(&camera->type);
    if (camera->type != KeyFrameCamera::TYPE_TARGET_ROLL) {
        return;
    }

    TargetRollCameraRecord *record = camera->record;
    SwapWord(&record->user);
    SwapWord(&record->viewAngle);
    SwapWord(&record->aspectRatio);
    SwapWord(&record->nearPlane);
    SwapWord(&record->farPlane);
    //! @bug Of the position and the target only the x is converted. The y and the z keep the byte
    //! order of the file.
    SwapWord(&record->position.x);
    SwapWord(&record->target.x);
    SwapWord(&record->roll);
}
#endif
