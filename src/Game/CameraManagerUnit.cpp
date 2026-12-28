#include "Game/CameraAdjust.h"
#include "Game/CameraFactory.h"
#include "Game/CameraMode.h"
#include "Game/CameraRequest.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/CameraShake.h"
#include "Game/NearZero.h"
#include "Game/Task.h"
#include "Game/UnkManager_80009548.h"

using namespace SonicteamUSA::System::Camera;

/* SonicteamUSA::System::Camera::CameraManagerUnit and the free functions that create camera
 * requests and modes for it (USA (GUPE8P) 0x8026F444-0x802717C0). The game units are compiled with
 * deferred inlining, which emits functions in the reverse of their source order, so the
 * definitions below run from the highest address to the lowest. */

/* The deleters of the shared pointers that fn_8026F464 and fn_8026F6A4 create. */
static void fn_8026F878(CameraRequest *request);
static void fn_8026F8DC(CameraMode *mode);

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

/* Updates the unit by dt (behaviour from its body). While the tasks are paused, a current request
 * whose priority is from 0 to 0x400 stops the update. Otherwise the current request's mode is
 * updated, then every other live request flagged 2; the unit's view becomes the adjuster's result
 * (or the mode's view without an adjuster), shaken while a shake is active, and the two matrices
 * are rebuilt from it. When the current request has expired only the record at 0xF8 is refreshed.
 * The current request's mode and the target information must be live. */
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
        UnkCameraModePoints_8000AA70 points;
        mode->fn_8000E928(current.get(), dt);
        for (it++; it != m_requests.end(); it++) {
            boost::shared_ptr<CameraRequest> other = it->lock();
            if (other && (other->field_0x14 & 2)) {
                boost::shared_ptr<CameraMode> otherMode = other->m_mode;
                otherMode->UnkSlot1(other.get(), dt);
            }
        }

        if (current->m_adjust != NULL) {
            points = *current->m_adjust->fn_8000ADD0(current->m_mode.get(), dt);
        } else {
            points = mode->m_points;
        }

        if (m_shake) {
            m_shake->Apply(&points, dt);
            if (m_shake->IsFinished()) {
                CameraShake::Destroy(m_shake);
            }
        }

        m_view = points;
        if (field_0xD0 == 0) {
            field_0x9C = points;
        }
        m_matrix = m_view.GetMatrix();
        m_viewMatrix = m_view.GetViewMatrix();
    }

    field_0xF8.field_0x34 = m_view.m_start - field_0xF8.field_0x0.m_start;
    if (IsNearZero(dt)) {
        field_0xF8.field_0x34 = g_zeroVector;
    } else {
        field_0xF8.field_0x34 = m_view.m_start - field_0xF8.field_0x0.m_start;
        field_0xF8.field_0x34 = field_0xF8.field_0x34 * (1.0f / dt);
    }
    field_0xF8.field_0x40 = m_targetInfo->m_cameraTargetPos;
    field_0xF8.field_0x0 = m_view;
}

void CameraManagerUnit::AddMode(boost::shared_ptr<CameraMode> mode) {
    m_modes.push_back(boost::weak_ptr<CameraMode>(mode));
}

/* Removes the first expired mode from the unit's modes (called by the modes' deleter, so the mode
 * being deleted is the expired one; behaviour from its body). */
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
      field_0xD0(0), m_targetInfo(NULL) {
    m_modes.clear();
    m_requests.clear();
    m_targetInfo = UnkManager_80009548::Instance()->m_factory->UnkSlot0();
}

CameraManagerUnit::~CameraManagerUnit() {
    if (m_targetInfo != NULL) {
        delete m_targetInfo;
        m_targetInfo = NULL;
    }
}

/* Deletes a mode whose last shared pointer was released, after telling its camera unit (behaviour
 * from its body). mode must be live (its 0xA0 word is read before the delete) and its unit must
 * exist. */
static void fn_8026F8DC(CameraMode *mode) {
    UnkManager_80009548::Instance()->GetUnit(mode->field_0xA0)->RemoveExpiredMode();
    delete mode;
}

/* Deletes a request whose last shared pointer was released, after removing it from the camera unit
 * of its mode (behaviour from its body). request and its mode must be live. */
static void fn_8026F878(CameraRequest *request) {
    UnkManager_80009548::Instance()->GetUnit(request->m_mode->field_0xA0)->RemoveRequest(request);
    delete request;
}

boost::shared_ptr<CameraMode> fn_8026F6A4(int arg0, const UnkCameraModeParams_8000EBB0 *params,
                                          int arg2) {
    boost::shared_ptr<CameraMode> mode(
        UnkManager_80009548::Instance()->m_factory->fn_8000BB00(arg0, params, arg2), fn_8026F8DC);
    UnkManager_80009548::Instance()->GetUnit(arg2)->AddMode(mode);
    return mode;
}

void fn_8026F684(boost::shared_ptr<CameraMode> &mode) {
    mode.reset();
}

boost::shared_ptr<CameraRequest> fn_8026F464(boost::shared_ptr<CameraMode> mode, int priority,
                                             int adjustId, const UnkCameraParams_8000B31C *params,
                                             int arg4) {
    boost::shared_ptr<CameraRequest> request(
        new CameraRequest(mode, priority, adjustId, params, arg4), fn_8026F878);
    UnkManager_80009548::Instance()->GetUnit(mode->field_0xA0)->AddRequest(request);
    return request;
}

void fn_8026F444(boost::shared_ptr<CameraRequest> &entry) {
    entry.reset();
}
