#include "Game/CameraAdjust.h"
#include "Game/CameraFactory.h"
#include "Game/CameraMode.h"
#include "Game/CameraRequest.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/CameraShake.h"
#include "Game/NearZero.h"
#include "Game/Task.h"
#include "Game/CameraManager.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraManagerUnit and the free functions that create camera
 * requests and modes for it (USA (GUPE8P) 0x8026F444-0x802717C0). The game units are compiled with
 * deferred inlining, which emits functions in the reverse of their source order, so the
 * definitions below run from the highest address to the lowest. */

/* The deleters of the shared pointers that CreateCameraRequest and CreateCameraMode make. */
static void DeleteCameraRequest(CameraRequest *request);
static void DeleteCameraMode(CameraMode *mode);

boost::shared_ptr<CameraMode> CameraManagerUnit::GetMode() {
    boost::shared_ptr<CameraMode> mode;
    if (HasRequest()) {
        mode = m_requests.front().lock()->m_mode;
    }
    return mode;
}

boost::shared_ptr<CameraRequest> CameraManagerUnit::GetRequest() {
    boost::shared_ptr<CameraRequest> request;
    if (HasRequest()) {
        request = m_requests.front().lock();
    }
    return request;
}

bool CameraManagerUnit::HasRequest() {
    return !m_requests.empty();
}

/* While the tasks are paused, a current request whose priority is from 0 to 0x400 stops the update.
 * Otherwise the current request's mode is updated, then the mode of every other live request
 * flagged 2. The unit's view becomes the adjuster's result (or the mode's view without an
 * adjuster), shaken while a shake is active, and the two matrices are rebuilt from it. When the
 * current request has expired, only the snapshot is renewed. The current request's mode and the
 * target information must be live. */
void CameraManagerUnit::Update(float dt) {
    if (!HasRequest()) {
        return;
    }

    std::list<boost::weak_ptr<CameraRequest> >::iterator it = m_requests.begin();
    boost::shared_ptr<CameraRequest> current = it->lock();
    if (current) {
        if (g_tasksPaused && current->m_priority >= 0 && current->m_priority <= 0x400) {
            return;
        }

        boost::shared_ptr<CameraMode> mode = current->m_mode;
        CameraView view;
        mode->fn_8000E928(current.get(), dt);
        for (it++; it != m_requests.end(); it++) {
            boost::shared_ptr<CameraRequest> other = it->lock();
            if (other && (other->field_0x14 & 2)) {
                boost::shared_ptr<CameraMode> otherMode = other->m_mode;
                otherMode->UnkSlot1(other.get(), dt);
            }
        }

        if (current->m_adjust != NULL) {
            view = *current->m_adjust->fn_8000ADD0(current->m_mode.get(), dt);
        } else {
            view = mode->m_view;
        }

        if (m_shake) {
            m_shake->Apply(&view, dt);
            if (m_shake->IsFinished()) {
                CameraShake::Destroy(m_shake);
            }
        }

        m_view = view;
        if (m_keepControlView == 0) {
            m_controlView = view;
        }
        m_matrix = m_view.GetMatrix();
        m_viewMatrix = m_view.GetViewMatrix();
    }

    m_snapshot.eyeVelocity = m_view.m_eye - m_snapshot.view.m_eye;
    if (IsNearZero(dt)) {
        m_snapshot.eyeVelocity = g_zeroVector;
    } else {
        m_snapshot.eyeVelocity = m_view.m_eye - m_snapshot.view.m_eye;
        m_snapshot.eyeVelocity = m_snapshot.eyeVelocity * (1.0f / dt);
    }
    m_snapshot.targetPosition = m_targetInfo->m_cameraTargetPos;
    m_snapshot.view = m_view;
}

void CameraManagerUnit::AddMode(boost::shared_ptr<CameraMode> mode) {
    m_modes.push_back(boost::weak_ptr<CameraMode>(mode));
}

/* The mode that is being deleted is the expired one. */
void CameraManagerUnit::RemoveExpiredMode() {
    for (std::list<boost::weak_ptr<CameraMode> >::iterator it = m_modes.begin();
         it != m_modes.end(); it++) {
        if (it->expired()) {
            m_modes.erase(it);
            break;
        }
    }
}

/* Inserts request before the first request for which fn_8000EC28 holds. A request that becomes the
 * first one ends the previous first request (unless that one is flagged 2), is started and has its
 * adjuster set to the unit's view; any other request flagged 2 is started as well (behaviour
 * from its body; the meaning of the flag is inferred). request must be live and hold a live mode,
 * and every listed request must still be live. */
void CameraManagerUnit::AddRequest(boost::shared_ptr<CameraRequest> request) {
    std::list<boost::weak_ptr<CameraRequest> >::iterator it;
    for (it = m_requests.begin(); it != m_requests.end(); it++) {
        if (fn_8000EC28(request.get(), it->lock().get())) {
            break;
        }
    }

    if (it == m_requests.begin()) {
        if (!m_requests.empty()) {
            boost::shared_ptr<CameraRequest> current = m_requests.front().lock();
            if (!(current->field_0x14 & 2)) {
                current->m_mode->fn_8000E88C(current.get());
            }
        }
        request->m_mode->fn_8000E8D8(request.get());
        if (request->m_adjust != NULL) {
            request->m_adjust->fn_8000AF74(&m_view, request->m_mode.get());
        }
    } else if (request->field_0x14 & 2) {
        request->m_mode->fn_8000E8D8(request.get());
    }
    m_requests.insert(it, boost::weak_ptr<CameraRequest>(request));
}

/* Removes request, whose last shared pointer is being released, from the unit's requests. When it
 * was the first (current) request, the mode is told it ended and the next request, if any, is
 * started and adjusted to the unit's view; any other started request (flag 2) also tells its
 * mode (behaviour from its body; the meaning of the flag is inferred). request must be live and
 * hold a live mode. */
void CameraManagerUnit::RemoveRequest(CameraRequest *request) {
    std::list<boost::weak_ptr<CameraRequest> >::iterator it;
    for (it = m_requests.begin(); it != m_requests.end(); it++) {
        if (it->expired()) {
            break;
        }
    }

    if (it == m_requests.begin()) {
        request->m_mode->fn_8000E88C(request);
        if (m_requests.size() > 1) {
            std::list<boost::weak_ptr<CameraRequest> >::iterator next = m_requests.begin();
            next++;
            boost::shared_ptr<CameraRequest> nextRequest = next->lock();
            if (!(nextRequest->field_0x14 & 2)) {
                nextRequest->m_mode->fn_8000E8D8(nextRequest.get());
            }
            if (nextRequest->m_adjust != NULL) {
                nextRequest->m_adjust->fn_8000AF74(&m_view, nextRequest->m_mode.get());
            }
        }
    } else if (it != m_requests.end() && (request->field_0x14 & 2)) {
        request->m_mode->fn_8000E88C(request);
    }
    m_requests.erase(it);
}

CameraManagerUnit::CameraManagerUnit(int index)
    : m_enabled(false), m_index(index), m_viewMatrix(g_identityMatrix), m_matrix(g_identityMatrix),
      m_keepControlView(0), m_targetInfo(NULL) {
    m_modes.clear();
    m_requests.clear();
    m_targetInfo = CameraManager::Instance()->m_factory->UnkSlot0();
}

CameraManagerUnit::~CameraManagerUnit() {
    if (m_targetInfo != NULL) {
        delete m_targetInfo;
        m_targetInfo = NULL;
    }
}

/* Deletes a mode whose last shared pointer was released, after its unit has dropped it. mode must
 * not be null, although CreateCameraMode would pass on the null pointer of a failed allocation. */
static void DeleteCameraMode(CameraMode *mode) {
    CameraManager::Instance()->GetUnit(mode->field_0xA0)->RemoveExpiredMode();
    delete mode;
}

/* Deletes a request whose last shared pointer was released, after its mode's unit has removed it.
 * request and its mode must be live. */
static void DeleteCameraRequest(CameraRequest *request) {
    CameraManager::Instance()->GetUnit(request->m_mode->field_0xA0)->RemoveRequest(request);
    delete request;
}

boost::shared_ptr<CameraMode> CreateCameraMode(int id, const CameraModeParam *params,
                                               int unitIndex) {
    boost::shared_ptr<CameraMode> mode(
        CameraManager::Instance()->m_factory->fn_8000BB00(id, params, unitIndex), DeleteCameraMode);
    CameraManager::Instance()->GetUnit(unitIndex)->AddMode(mode);
    return mode;
}

void ReleaseCameraMode(boost::shared_ptr<CameraMode> &mode) {
    mode.reset();
}

boost::shared_ptr<CameraRequest> CreateCameraRequest(boost::shared_ptr<CameraMode> mode,
                                                     int priority, int adjustId,
                                                     const CameraAdjustParam *params, int flags) {
    boost::shared_ptr<CameraRequest> request(
        new CameraRequest(mode, priority, adjustId, params, flags), DeleteCameraRequest);
    CameraManager::Instance()->GetUnit(mode->field_0xA0)->AddRequest(request);
    return request;
}

void ReleaseCameraRequest(boost::shared_ptr<CameraRequest> &request) {
    request.reset();
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
