/* SonicteamUSA::System::Camera::CameraRequest (described in Game/CameraModeUser.h). USA (GUPE8P),
 * Japan (GUPJ8P) and PAL (GUPP8P) 0x8000EC28-0x8000EDC0. File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 * The weak copy of boost::shared_ptr<CameraMode>'s default constructor that follows (0x8000EDC0)
 * stays outside the unit: nothing here calls it (its only caller is at 0x802709F4), so this file
 * does not emit it. */
#include "Game/CameraModeUser.h"

#include "Game/CameraAdjust.h"
#include "Game/CameraFactory.h"
#include "Game/UnkManager_80009548.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* Creates the adjuster registered under id from params with the camera manager's factory, or
 * returns null when id has no create function (then params is not read). Inferred inline helper
 * (name inferred): both callers read the id at 0xC before they fetch the manager (USA (GUPE8P)
 * 0x8000ECA8 and 0x8000ED8C), which is how an argument to an inline body is evaluated; written out
 * at each call, the read follows the manager call in fn_8000EC44. */
static inline CameraAdjust *CreateAdjust(int id, const UnkCameraParams_8000B31C &params) {
    CameraFactory *factory = fn_80009548()->field_0x0;
    return factory->fn_8000BAB4(id, params);
}

CameraRequest::CameraRequest(boost::shared_ptr<CameraMode> mode, int arg1, int arg2,
                             const UnkCameraParams_8000B31C *params, int arg4)
    : m_mode(mode), field_0x8(arg1), field_0xC(arg2), field_0x14(arg4) {
    m_adjust = CreateAdjust(field_0xC, *params);
}

CameraRequest::~CameraRequest() {
    if (m_adjust != 0) {
        delete m_adjust;
        m_adjust = 0;
    }
}

int CameraRequest::fn_8000EC44(int arg1, const UnkCameraParams_8000B31C *params) {
    if (m_adjust != 0) {
        /* The current adjuster is still running. */
        if (m_adjust->field_0x0 == 1) {
            return 0;
        }
        delete m_adjust;
        m_adjust = 0;
    }
    field_0xC = arg1;
    m_adjust = CreateAdjust(field_0xC, *params);
    return 1;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

using SonicteamUSA::System::Camera::CameraRequest;

bool fn_8000EC28(const CameraRequest *a, const CameraRequest *b) {
    return a->field_0x8 >= b->field_0x8;
}
