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
    m_requests.reserve(lbl_805FA370);
}

RequestHandle::~RequestHandle() {
    m_requests.clear();
}

void RequestHandle::Add(boost::weak_ptr<Request> request) {
    m_requests.push_back(request);
}

Request::Request(boost::shared_ptr<RequestHandle> handle, int unit, int type, int arg3,
                 const Params &params, int arg5, int arg6, float arg7)
    : m_handle(handle), m_unit(unit), m_type(type), field_0x14(arg3), m_params(params),
      field_0x2C(arg5), field_0x30(arg7), field_0x34(arg6), m_active(true),
      m_left(params.field_0x0), m_right(params.field_0x8), field_0x44(m_params.field_0x10),
      field_0x48(arg7) {}

Request::~Request() {}

void Request::Update(float dt) {
    if (!m_active) {
        return;
    }

    /* The strengths start to fall off after the first update (field_0x44 starts at the
     * pattern's word at 0x10). */
    if (!fn_801C455C(field_0x44, m_params.field_0x10)) {
        m_left -= m_params.field_0x4;
        m_right -= m_params.field_0xC;
    }
    field_0x44 -= dt;

    switch (field_0x2C) {
    case 0:
        /* Once: the request ends when the time runs out. */
        if (field_0x44 < 0.0f) {
            Stop();
        }
        break;
    case 1:
        /* Repeats the pattern until stopped. */
        if (field_0x44 < 0.0f) {
            m_left = m_params.field_0x0;
            m_right = m_params.field_0x8;
            field_0x44 = m_params.field_0x10;
        }
        break;
    case 2:
        /* Repeats the pattern until field_0x48 (from arg7) runs out. */
        if (field_0x44 < 0.0f) {
            m_left = m_params.field_0x0;
            m_right = m_params.field_0x8;
            field_0x44 = m_params.field_0x10;
        }
        field_0x48 -= dt;
        if (field_0x48 < 0.0f) {
            Stop();
        }
        break;
    }
}

RequestWithPos::RequestWithPos(boost::shared_ptr<RequestHandle> handle, int unit, int arg2,
                               const Params &params, const Fn8040Vector3 &position, int arg5,
                               int arg6, float arg7)
    : Request(handle, unit, 1, arg2, params, arg5, arg6, arg7), m_position(position) {}

RequestWithPos::~RequestWithPos() {}

} // namespace Vibration

using Vibration::fn_8034DAF0;
using Vibration::Params;
using Vibration::RequestHandle;

boost::weak_ptr<RequestHandle> fn_8034DF48(int kind, int pad) {
    const Params &params = fn_8034DAF0(kind);
    return Vibration::Manager::Instance()->fn_8034B0A8(kind, params, 0, 0, pad, 0.0f);
}

boost::weak_ptr<RequestHandle> fn_8034DEE4(int kind, int pad) {
    const Params &params = fn_8034DAF0(kind);
    return Vibration::Manager::Instance()->fn_8034B0A8(kind, params, 1, 0, pad, 0.0f);
}

boost::weak_ptr<RequestHandle> fn_8034DE74(int kind, int pad, float arg2) {
    const Params &params = fn_8034DAF0(kind);
    return Vibration::Manager::Instance()->fn_8034B0A8(kind, params, 2, 0, pad, arg2);
}

boost::weak_ptr<RequestHandle> fn_8034DE08(int kind, const Fn8040Vector3 *position, int pad) {
    const Params &params = fn_8034DAF0(kind);
    return Vibration::Manager::Instance()->fn_8034AF24(kind, params, *position, 0, 0, pad, 0.0f);
}

boost::weak_ptr<RequestHandle> fn_8034DD9C(int kind, const Fn8040Vector3 *position, int pad) {
    const Params &params = fn_8034DAF0(kind);
    return Vibration::Manager::Instance()->fn_8034AF24(kind, params, *position, 1, 0, pad, 0.0f);
}

boost::weak_ptr<RequestHandle> fn_8034DD24(int kind, float arg1, const Fn8040Vector3 *position,
                                           int pad) {
    const Params &params = fn_8034DAF0(kind);
    return Vibration::Manager::Instance()->fn_8034AF24(kind, params, *position, 2, 0, pad, arg1);
}

void fn_8034DB60(boost::weak_ptr<RequestHandle> &handle) {
    if (!handle.expired()) {
        boost::shared_ptr<RequestHandle> locked = handle.lock();
        Vibration::Manager::Instance()->Stop(locked);
    }
    handle.reset();
}
