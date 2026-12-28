/* SonicteamUSA::System::Camera::CameraRequest (described in Game/CameraRequest.h). USA (GUPE8P),
 * Japan (GUPJ8P) and PAL (GUPP8P) 0x8000EC28-0x8000EDD0. File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CameraRequest.h"

#include "Game/CameraAdjust.h"
#include "Game/CameraFactory.h"
#include "Game/CameraMode.h"
#include "Game/UnkManager_80009548.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* Matching workaround: stands in for a function that the linker removed. The first copy of
 * boost::shared_ptr<CameraMode>'s default constructor stands behind this file's functions
 * (0x8000EDC0), but none of them calls it; its callers are in later files. Revisit if a build that
 * keeps the function turns up. */
boost::shared_ptr<CameraMode> UnkDeadStripped_8000EDC0() {
    return boost::shared_ptr<CameraMode>();
}

CameraRequest::CameraRequest(boost::shared_ptr<CameraMode> mode, int priority, int adjustId,
                             const UnkCameraParams_8000B31C *params, int arg4)
    : m_mode(mode), m_priority(priority), m_adjustId(adjustId), field_0x14(arg4) {
    int id = m_adjustId;
    CameraFactory *factory = UnkManager_80009548::Instance()->m_factory;
    m_adjust = factory->fn_8000BAB4(id, params);
}

CameraRequest::~CameraRequest() {
    if (m_adjust != 0) {
        delete m_adjust;
        m_adjust = 0;
    }
}

int CameraRequest::fn_8000EC44(int adjustId, const UnkCameraParams_8000B31C *params) {
    if (m_adjust != 0) {
        /* The current adjuster is still running. */
        if (m_adjust->m_status == 1) {
            return 0;
        }
        delete m_adjust;
        m_adjust = 0;
    }
    m_adjustId = adjustId;
    int id = m_adjustId;
    CameraFactory *factory = UnkManager_80009548::Instance()->m_factory;
    m_adjust = factory->fn_8000BAB4(id, params);
    return 1;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

using SonicteamUSA::System::Camera::CameraRequest;

bool fn_8000EC28(const CameraRequest *a, const CameraRequest *b) {
    return a->m_priority >= b->m_priority;
}
