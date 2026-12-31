/* The vibration requests: Vibration::RequestHandle, Request and RequestWithPos, and the request
 * functions the gadgets call (USA (GUPE8P) 0x8034DB60-0x8034EE18). File named after
 * Vibration::Request. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Peripheral/Vibration.h"
#include "Game/Math/NearZero.h"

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
                 const Params &params, int mode, float totalDuration, int unknown)
    : m_handle(handle), m_unit(unit), m_type(type), m_presetType(presetType), m_params(params),
      m_mode(mode), m_totalDuration(totalDuration), field_0x34(unknown), m_active(true),
      m_left(params.leftStrength), m_right(params.rightStrength), m_patternTimer(m_params.duration),
      m_totalTimer(totalDuration) {}

Request::~Request() {}

void Request::Update(float dt) {
    if (m_active) {
        /* The strengths start to fall off after the first update (m_patternTimer starts at
         * m_params.duration). */
        if (!IsNearEqual(m_patternTimer, m_params.duration)) {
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
}

RequestWithPos::RequestWithPos(boost::shared_ptr<RequestHandle> handle, int unit, int presetType,
                               const Params &params, const Vector3 &position, int mode,
                               float totalDuration, int unknown)
    : Request(handle, unit, TYPE_WITH_POS, presetType, params, mode, totalDuration, unknown),
      m_position(position) {}

RequestWithPos::~RequestWithPos() {}

boost::weak_ptr<RequestHandle> Start(int presetType, int pad) {
    return Manager::Instance()->StartRequest(presetType, GetPreset(presetType), Request::MODE_ONCE,
                                             0.0f, 0, pad);
}

boost::weak_ptr<RequestHandle> StartLoop(int presetType, int pad) {
    return Manager::Instance()->StartRequest(presetType, GetPreset(presetType), Request::MODE_LOOP,
                                             0.0f, 0, pad);
}

boost::weak_ptr<RequestHandle> StartTimed(int presetType, float totalDuration, int pad) {
    return Manager::Instance()->StartRequest(presetType, GetPreset(presetType),
                                             Request::MODE_LOOP_TIMED, totalDuration, 0, pad);
}

boost::weak_ptr<RequestHandle> StartWithPos(int presetType, const Vector3 *position, int pad) {
    return Manager::Instance()->StartRequestWithPos(presetType, GetPreset(presetType), *position,
                                                    Request::MODE_ONCE, 0.0f, 0, pad);
}

boost::weak_ptr<RequestHandle> StartLoopWithPos(int presetType, const Vector3 *position, int pad) {
    return Manager::Instance()->StartRequestWithPos(presetType, GetPreset(presetType), *position,
                                                    Request::MODE_LOOP, 0.0f, 0, pad);
}

boost::weak_ptr<RequestHandle> StartTimedWithPos(int presetType, float totalDuration,
                                                 const Vector3 *position, int pad) {
    return Manager::Instance()->StartRequestWithPos(presetType, GetPreset(presetType), *position,
                                                    Request::MODE_LOOP_TIMED, totalDuration, 0,
                                                    pad);
}

void Stop(boost::weak_ptr<RequestHandle> &handle) {
    if (!handle.expired()) {
        boost::shared_ptr<RequestHandle> locked = handle.lock();
        Manager::Instance()->Stop(locked);
    }
    handle.reset();
}

} // namespace Vibration
