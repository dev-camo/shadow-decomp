/* SonicteamUSA::System::Camera::CameraAdjust (described in Game/CameraAdjust.h), USA (GUPE8P)
 * 0x8000ABA4-0x8000B228. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). The file also holds the copies the
 * link kept of the view's assignment and of BitSet32's. */
#include "Game/CameraAdjust.h"
#include "Game/BitSet.h"
#include "Game/CameraMode.h"
#include "Game/NearZero.h"
#include "Game/Geometry.h"

using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraView;
using SonicteamUSA::System::Camera::ViewAngles;

CameraAdjust::CameraAdjust(const CameraAdjustParam &params)
    : m_status(0), m_params(params), m_currentSec(0.0f), m_positionRate(0.0f), m_aovRate(0.0f),
      field_0xA4(0), field_0xA8(0) {}

CameraAdjust::~CameraAdjust() {}

void CameraAdjust::fn_8000AF74(const CameraView *points, CameraMode *mode) {
    field_0x30 = field_0x64 = *points;
    m_currentSec = 0.0f;
    m_status = field_0xA4 = field_0xA8 = 1;

    if (IsZero(m_params.m_sec) || m_params.m_sec <= 0.0f) {
        field_0xA4 = 2;
    }
    if (IsZero(m_params.m_aovSec) || m_params.m_aovSec <= 0.0f) {
        field_0xA8 = 2;
    }

    UnkSlot1(points, mode);
}

CameraView *CameraAdjust::fn_8000ADD0(CameraMode *mode, float delta) {
    if (m_status != 1) {
        return &mode->m_points;
    }

    int firstDone = 0;
    int secondDone = 0;
    m_currentSec += delta;

    if (field_0xA4 == 1) {
        m_positionRate = UnkSlot3(m_currentSec, m_params.m_sec);
        if (m_currentSec > m_params.m_sec) {
            m_positionRate = 1.0f;
            firstDone = 1;
        }
        fn_8000ABA8(mode);
        UnkSlot2(mode, delta);
        if (firstDone) {
            field_0xA4 = 2;
        }
    } else {
        field_0x64.SetPoints(mode->m_points.m_start, mode->m_points.m_end,
                             mode->m_points.GetRoll());
    }

    if (field_0xA8 == 1) {
        m_aovRate = UnkSlot4(m_currentSec, m_params.m_aovSec);
        if (m_currentSec > m_params.m_aovSec) {
            m_aovRate = 1.0f;
            secondDone = 1;
        }
        fn_8000AD90(mode);
        if (secondDone) {
            field_0xA8 = 2;
        }
    } else {
        field_0x64.SetViewAngles(mode->m_points.GetViewAngles());
    }

    if (field_0xA4 == 2 && field_0xA8 == 2) {
        m_status = 2;
    }
    return &field_0x64;
}

float CameraAdjust::UnkSlot3(float arg0, float arg1) {
    return arg0 / arg1;
}

float CameraAdjust::UnkSlot4(float arg0, float arg1) {
    return arg0 / arg1;
}

void CameraAdjust::fn_8000AD90(CameraMode *mode) {
    const ViewAngles &from = field_0x30.GetViewAngles();
    const ViewAngles &to = mode->m_points.GetViewAngles();
    float x = from.x + m_aovRate * (to.x - from.x);
    float y = from.y + m_aovRate * (to.y - from.y);
    field_0x64.m_viewAngles.x = x;
    field_0x64.m_viewAngles.y = y;
}

void CameraAdjust::fn_8000ABA8(CameraMode *mode) {
    const Vector3 &from = field_0x30.m_up;
    const Vector3 &to = mode->m_points.m_up;
    if (IsNearEqual(from, to)) {
        return;
    }

    Vector3 axis(Cross(from, to));
    float angle = AngleBetween(&from, &to);
    if (IsNearZero(axis)) {
        /* The cross product's squared length is below 0.0001, so the up vectors are close to
         * parallel: turn about the z axis instead, or about the y axis when the start view's
         * up vector is within the same tolerance of +z. */
        axis = Vector3(0.0f, 0.0f, 1.0f);
        if (IsNearEqual(axis, from)) {
            axis = Vector3(0.0f, 1.0f, 0.0f);
        }
    }

    Matrix34 rotation(AxisAngleToMatrix(axis, angle * m_positionRate));
    field_0x64.SetUp(rotation * from);
}

void CameraAdjust::UnkSlot6() {}
