/* SonicteamUSA::System::Camera::CameraRequest (described in Game/CameraModeUser.h). USA (GUPE8P),
 * Japan (GUPJ8P) and PAL (GUPP8P) 0x8000EC28-0x8000EDC0. File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 * The weak copy of boost::shared_ptr<CameraMode>'s default constructor that follows (0x8000EDC0)
 * stays outside the unit: no function here calls it, so this file does not emit it. Its callers
 * are elsewhere (for example USA 0x801C9220 and 0x802709F4); why the link keeps the copy at this
 * address is not known. */
#include "Game/CameraModeUser.h"

#include "Game/CameraAdjust.h"
#include "Game/CameraFactory.h"
#include "Game/UnkManager_80009548.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

CameraRequest::CameraRequest(boost::shared_ptr<CameraMode> mode, int arg1, int arg2,
                             const UnkCameraParams_8000B31C *params, int arg4)
    : m_mode(mode), field_0x8(arg1), field_0xC(arg2), field_0x14(arg4) {
    int id = field_0xC;
    CameraFactory *factory = UnkManager_80009548::Instance()->m_factory;
    m_adjust = factory->fn_8000BAB4(id, params);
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
    int id = field_0xC;
    CameraFactory *factory = UnkManager_80009548::Instance()->m_factory;
    m_adjust = factory->fn_8000BAB4(id, params);
    return 1;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

using SonicteamUSA::System::Camera::CameraRequest;

bool fn_8000EC28(const CameraRequest *a, const CameraRequest *b) {
    return a->field_0x8 >= b->field_0x8;
}
