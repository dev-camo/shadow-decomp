#include "Game/CameraAdjust.h"
#include "Game/CameraFactory.h"
#include "Game/CameraModeUser.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/CameraShake.h"
#include "Game/Task.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/UnkManager_80009548.h"

using namespace SonicteamUSA::System::Camera;

/* SonicteamUSA::System::Camera::CameraManagerUnit and the free functions that create camera
 * requests and modes for it (USA (GUPE8P) 0x8026F444-0x802717C0). The game units are compiled with
 * deferred inlining, which emits functions in the reverse of their source order, so the
 * definitions below run from the highest address to the lowest. */

/* The deleters of the shared pointers that fn_8026F464 and fn_8026F6A4 create. */
static void fn_8026F878(CameraRequest *request);
static void fn_8026F8DC(CameraMode *mode);

boost::shared_ptr<CameraMode> CameraManagerUnit::fn_802709D8() {
    boost::shared_ptr<CameraMode> mode;
    if (fn_80270920()) {
        mode = m_requests.front().lock()->m_mode;
    }
    return mode;
}

boost::shared_ptr<CameraRequest> CameraManagerUnit::fn_80270950() {
    boost::shared_ptr<CameraRequest> request;
    if (fn_80270920()) {
        request = m_requests.front().lock();
    }
    return request;
}

bool CameraManagerUnit::fn_80270920() {
    return !m_requests.empty();
}

/* Updates the unit by dt (behaviour from its body). While tasks are paused (lbl_805EE1DC), a
 * current request whose id (field_0x8) is in 0..0x400 stops the update. Otherwise the current
 * request's mode is updated, then every other live request flagged 2; the unit's points become the
 * adjuster's result (or the mode's points without an adjuster), shaken while a shake is active,
 * and the two matrices are rebuilt from them. Without a live current request only the record at
 * 0xF8 is refreshed. The listed requests and their modes, and the target information, must be
 * live. */
void CameraManagerUnit::fn_80270618(float dt) {
    if (!fn_80270920()) {
        return;
    }

    std::list<boost::weak_ptr<CameraRequest> >::iterator it = m_requests.begin();
    boost::shared_ptr<CameraRequest> current = it->lock();
    if (current) {
        if (lbl_805EE1DC && current->field_0x8 >= 0 && current->field_0x8 <= 0x400) {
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
            m_shake->fn_8000EFC0(&points, dt);
            if (m_shake->fn_8000EF58()) {
                fn_8000D578(&m_shake);
            }
        }

        field_0x8 = points;
        if (field_0xD0 == 0) {
            field_0x9C = points;
        }
        Fn8040Matrix34 matrix;
        fn_8000A6C4(&matrix, &field_0x8);
        field_0x6C = matrix;
        field_0x3C = fn_8000A67C(&field_0x8);
    }

    field_0xF8.field_0x34 = fn_8040CD74(&field_0x8.m_start, &field_0xF8.field_0x0.m_start);
    if (fn_8000A950(dt)) {
        field_0xF8.field_0x34 = lbl_805E07A0;
    } else {
        field_0xF8.field_0x34 = fn_8040CD74(&field_0x8.m_start, &field_0xF8.field_0x0.m_start);
        field_0xF8.field_0x34 = fn_8040CDA8(&field_0xF8.field_0x34, 1.0f / dt);
    }
    field_0xF8.field_0x40 = field_0xF4->field_0x0;
    field_0xF8.field_0x0 = field_0x8;
}

void CameraManagerUnit::fn_802704F4(boost::shared_ptr<CameraMode> mode) {
    m_modes.push_back(boost::weak_ptr<CameraMode>(mode));
}

/* Removes the first expired mode from the unit's modes (called by the modes' deleter, so the mode
 * being deleted is the expired one; behaviour from its body). */
void CameraManagerUnit::fn_8027041C() {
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
 * adjuster set to the unit's points; any other request flagged 2 is started as well (behaviour
 * from its body; the meaning of the flag is inferred). request must be live and hold a live mode,
 * and every listed request must still be live. */
void CameraManagerUnit::fn_802701A4(boost::shared_ptr<CameraRequest> request) {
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
            request->m_adjust->fn_8000AF74(&field_0x8, request->m_mode.get());
        }
    } else if (request->field_0x14 & 2) {
        request->m_mode->fn_8000E8D8(request.get());
    }
    m_requests.insert(it, boost::weak_ptr<CameraRequest>(request));
}

/* Removes request, whose last shared pointer is being released, from the unit's requests. When it
 * was the first (current) request, the mode is told it ended and the next request, if any, is
 * started and adjusted to the unit's points; any other started request (flag 2) also tells its
 * mode (behaviour from its body; the meaning of the flag is inferred). request must be live and
 * hold a live mode. */
void CameraManagerUnit::fn_8026FEC8(CameraRequest *request) {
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
                nextRequest->m_adjust->fn_8000AF74(&field_0x8, nextRequest->m_mode.get());
            }
        }
    } else if (it != m_requests.end() && (request->field_0x14 & 2)) {
        request->m_mode->fn_8000E88C(request);
    }
    m_requests.erase(it);
}

CameraManagerUnit::CameraManagerUnit(int index)
    : field_0x0(0), field_0x4(index), field_0x3C(lbl_805E0720), field_0x6C(lbl_805E0720),
      field_0xD0(0), field_0xF4(NULL) {
    m_modes.clear();
    m_requests.clear();
    field_0xF4 = UnkManager_80009548::Instance()->field_0x0->UnkSlot0();
}

CameraManagerUnit::~CameraManagerUnit() {
    if (field_0xF4 != NULL) {
        delete field_0xF4;
        field_0xF4 = NULL;
    }
}

/* Deletes a mode whose last shared pointer was released, after telling the camera manager unit of
 * its entry index (behaviour from its body). mode must be live (its 0xA0 word is read before the
 * delete) and its unit must exist. */
static void fn_8026F8DC(CameraMode *mode) {
    UnkManager_80009548 *manager = UnkManager_80009548::Instance();
    fn_8000D0F0(manager, mode->field_0xA0)->fn_8027041C();
    delete mode;
}

/* Deletes a request whose last shared pointer was released, after removing it from the camera
 * manager unit of its mode (behaviour from its body). request and its mode must be live. */
static void fn_8026F878(CameraRequest *request) {
    UnkManager_80009548 *manager = UnkManager_80009548::Instance();
    fn_8000D0F0(manager, request->m_mode->field_0xA0)->fn_8026FEC8(request);
    delete request;
}

boost::shared_ptr<CameraMode> fn_8026F6A4(int arg0, const UnkCameraModeParams_8000EBB0 *params,
                                          int arg2) {
    UnkManager_80009548 *manager = UnkManager_80009548::Instance();
    boost::shared_ptr<CameraMode> mode(manager->field_0x0->fn_8000BB00(arg0, params, arg2),
                                       fn_8026F8DC);
    fn_8000D0F0(UnkManager_80009548::Instance(), arg2)->fn_802704F4(mode);
    return mode;
}

void fn_8026F684(boost::shared_ptr<CameraMode> &mode) {
    mode.reset();
}

boost::shared_ptr<CameraRequest> fn_8026F464(boost::shared_ptr<CameraMode> mode, int arg1, int arg2,
                                             const UnkCameraParams_8000B31C *arg3, int arg4) {
    boost::shared_ptr<CameraRequest> request(new CameraRequest(mode, arg1, arg2, arg3, arg4),
                                             fn_8026F878);
    UnkManager_80009548 *manager = UnkManager_80009548::Instance();
    fn_8000D0F0(manager, mode->field_0xA0)->fn_802701A4(request);
    return request;
}

void fn_8026F444(boost::shared_ptr<CameraRequest> &entry) {
    entry.reset();
}
