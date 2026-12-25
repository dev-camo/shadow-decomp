/* The vibration requests: Vibration::RequestHandle, Request and RequestWithPos, and the request
 * functions the gadgets call (USA (GUPE8P) 0x8034DB60-0x8034EE18). File named after
 * Vibration::Request. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Vibration.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_80169BB0.h"

namespace Vibration {

RequestHandle::RequestHandle() {
    m_requests.clear();
    m_requests.reserve(kMaxUnits);
}

RequestHandle::~RequestHandle() {
    m_requests.clear();
}

void RequestHandle::Add(boost::weak_ptr<Request> request) {
    m_requests.push_back(request);
}

Request::Request(boost::shared_ptr<RequestHandle> handle, int unit, int type, int presetType,
                 const Params &params, int mode, int arg6, float totalDuration)
    : m_handle(handle), m_unit(unit), m_type(type), m_presetType(presetType), m_params(params),
      m_mode(mode), m_totalDuration(totalDuration), field_0x34(arg6), m_active(true),
      m_left(params.leftStrength), m_right(params.rightStrength), m_patternTimer(m_params.duration),
      m_totalTimer(totalDuration) {}

Request::~Request() {}

void Request::Update(float dt) {
    if (!m_active) {
        return;
    }

    /* The strengths start to fall off after the first update (m_patternTimer starts at
     * m_params.duration). */
    if (!fn_801C455C(m_patternTimer, m_params.duration)) {
        m_left -= m_params.leftDecay;
        m_right -= m_params.rightDecay;
    }
    m_patternTimer -= dt;

    switch (m_mode) {
    case MODE_ONCE:
        /* Once: the request ends when the pattern timer runs out. */
        if (m_patternTimer < 0.0f) {
            Stop();
        }
        break;
    case MODE_LOOP:
        /* Repeats the pattern until stopped. */
        if (m_patternTimer < 0.0f) {
            m_left = m_params.leftStrength;
            m_right = m_params.rightStrength;
            m_patternTimer = m_params.duration;
        }
        break;
    case MODE_LOOP_TIMED:
        /* Repeats the pattern until m_totalTimer (from totalDuration) runs out. */
        if (m_patternTimer < 0.0f) {
            m_left = m_params.leftStrength;
            m_right = m_params.rightStrength;
            m_patternTimer = m_params.duration;
        }
        m_totalTimer -= dt;
        if (m_totalTimer < 0.0f) {
            Stop();
        }
        break;
    }
}

RequestWithPos::RequestWithPos(boost::shared_ptr<RequestHandle> handle, int unit, int presetType,
                               const Params &params, const Vector3 &position, int mode, int arg6,
                               float totalDuration)
    : Request(handle, unit, TYPE_WITH_POS, presetType, params, mode, arg6, totalDuration),
      m_position(position) {}

RequestWithPos::~RequestWithPos() {}

} // namespace Vibration

using Vibration::GetPreset;
using Vibration::Params;
using Vibration::Request;
using Vibration::RequestHandle;

boost::weak_ptr<RequestHandle> fn_8034DF48(int kind, int pad) {
    const Params &params = GetPreset(kind);
    return Vibration::Manager::Instance()->StartRequest(kind, params, Request::MODE_ONCE, 0, pad,
                                                        0.0f);
}

boost::weak_ptr<RequestHandle> fn_8034DEE4(int kind, int pad) {
    const Params &params = GetPreset(kind);
    return Vibration::Manager::Instance()->StartRequest(kind, params, Request::MODE_LOOP, 0, pad,
                                                        0.0f);
}

boost::weak_ptr<RequestHandle> fn_8034DE74(int kind, int pad, float totalDuration) {
    const Params &params = GetPreset(kind);
    return Vibration::Manager::Instance()->StartRequest(kind, params, Request::MODE_LOOP_TIMED, 0,
                                                        pad, totalDuration);
}

boost::weak_ptr<RequestHandle> fn_8034DE08(int kind, const Vector3 *position, int pad) {
    const Params &params = GetPreset(kind);
    return Vibration::Manager::Instance()->StartRequestWithPos(kind, params, *position,
                                                               Request::MODE_ONCE, 0, pad, 0.0f);
}

boost::weak_ptr<RequestHandle> fn_8034DD9C(int kind, const Vector3 *position, int pad) {
    const Params &params = GetPreset(kind);
    return Vibration::Manager::Instance()->StartRequestWithPos(kind, params, *position,
                                                               Request::MODE_LOOP, 0, pad, 0.0f);
}

boost::weak_ptr<RequestHandle> fn_8034DD24(int kind, float totalDuration, const Vector3 *position,
                                           int pad) {
    const Params &params = GetPreset(kind);
    return Vibration::Manager::Instance()->StartRequestWithPos(
        kind, params, *position, Request::MODE_LOOP_TIMED, 0, pad, totalDuration);
}

void fn_8034DB60(boost::weak_ptr<RequestHandle> &handle) {
    if (!handle.expired()) {
        boost::shared_ptr<RequestHandle> locked = handle.lock();
        Vibration::Manager::Instance()->Stop(locked);
    }
    handle.reset();
}
