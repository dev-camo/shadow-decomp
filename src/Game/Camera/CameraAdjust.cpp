/* SonicteamUSA::System::Camera::CameraAdjust (described in CameraAdjust.h), USA (GUPE8P)
 * 0x8000ABA4-0x8000B228. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). The file also holds the copies the
 * link kept of the view's assignment and of BitSet32's. */
#include "Game/Camera/CameraAdjust.h"
#include "Game/System/BitSet.h"
#include "Game/Camera/CameraMode.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/Geometry.h"

using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraView;
using SonicteamUSA::System::Camera::ViewAngles;

CameraAdjust::CameraAdjust(const CameraAdjustParam &params)
    : m_status(STATUS_NOT_STARTED), m_params(params), m_currentSec(0.0f), m_positionRate(0.0f),
      m_aovRate(0.0f), m_positionStatus(STATUS_NOT_STARTED), m_aovStatus(STATUS_NOT_STARTED) {}

CameraAdjust::~CameraAdjust() {}

void CameraAdjust::Start(const CameraView *view, CameraMode *mode) {
    m_startView = m_view = *view;
    m_currentSec = 0.0f;
    m_status = m_positionStatus = m_aovStatus = STATUS_RUNNING;

    if (IsZero(m_params.m_sec) || m_params.m_sec <= 0.0f) {
        m_positionStatus = STATUS_DONE;
    }
    if (IsZero(m_params.m_aovSec) || m_params.m_aovSec <= 0.0f) {
        m_aovStatus = STATUS_DONE;
    }

    OnStart(view, mode);
}

CameraView *CameraAdjust::Update(float dt, CameraMode *mode) {
    if (m_status != STATUS_RUNNING) {
        return &mode->m_view;
    }

    int positionDone = 0;
    int aovDone = 0;
    m_currentSec += dt;

    if (m_positionStatus == STATUS_RUNNING) {
        m_positionRate = GetPositionRate(m_currentSec, m_params.m_sec);
        if (m_currentSec > m_params.m_sec) {
            m_positionRate = 1.0f;
            positionDone = 1;
        }
        UpdateUp(mode);
        AdjustPoints(mode, dt);
        if (positionDone) {
            m_positionStatus = STATUS_DONE;
        }
    } else {
        m_view.SetPoints(mode->m_view.m_eye, mode->m_view.m_look, mode->m_view.GetRoll());
    }

    if (m_aovStatus == STATUS_RUNNING) {
        m_aovRate = GetAovRate(m_currentSec, m_params.m_aovSec);
        if (m_currentSec > m_params.m_aovSec) {
            m_aovRate = 1.0f;
            aovDone = 1;
        }
        UpdateViewAngles(mode);
        if (aovDone) {
            m_aovStatus = STATUS_DONE;
        }
    } else {
        m_view.SetViewAngles(mode->m_view.GetViewAngles());
    }

    if (m_positionStatus == STATUS_DONE && m_aovStatus == STATUS_DONE) {
        m_status = STATUS_DONE;
    }
    return &m_view;
}

float CameraAdjust::GetPositionRate(float currentSec, float sec) {
    return currentSec / sec;
}

float CameraAdjust::GetAovRate(float currentSec, float sec) {
    return currentSec / sec;
}

void CameraAdjust::UpdateViewAngles(CameraMode *mode) {
    const ViewAngles &from = m_startView.GetViewAngles();
    const ViewAngles &to = mode->m_view.GetViewAngles();
    float x = from.x + m_aovRate * (to.x - from.x);
    float y = from.y + m_aovRate * (to.y - from.y);
    m_view.m_viewAngles.x = x;
    m_view.m_viewAngles.y = y;
}

void CameraAdjust::UpdateUp(CameraMode *mode) {
    const Vector3 &from = m_startView.m_up;
    const Vector3 &to = mode->m_view.m_up;
    if (!IsNearEqual(from, to)) {
        Vector3 axis(Cross(from, to));
        float angle = AngleBetween(&from, &to);
        if (IsNearZero(axis)) {
            /* The cross product's squared length is below 0.0001, so the up vectors are close to
             * parallel: turn about the z axis instead, or about the y axis when the start view's up
             * vector is within the same tolerance of +z. */
            axis = Vector3(0.0f, 0.0f, 1.0f);
            if (IsNearEqual(axis, from)) {
                axis = Vector3(0.0f, 1.0f, 0.0f);
            }
        }

        Matrix34 rotation(AxisAngleToMatrix(axis, angle * m_positionRate));
        m_view.SetUp(rotation * from);
    }
}

void CameraAdjust::UnkSlot6() {}
