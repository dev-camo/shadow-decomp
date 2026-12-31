/* SonicteamUSA::System::Camera::CameraRequest (described in CameraRequest.h). USA (GUPE8P),
 * Japan (GUPJ8P) and PAL (GUPP8P) 0x8000EC28-0x8000EDD0. File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Camera/CameraRequest.h"

#include "Game/Camera/CameraAdjust.h"
#include "Game/Camera/CameraFactory.h"
#include "Game/Camera/CameraMode.h"
#include "Game/Camera/CameraManager.h"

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
                             const CameraAdjustParam *params, int flags)
    : m_mode(mode), m_priority(priority), m_adjustId(adjustId), m_flags(flags) {
    int id = m_adjustId;
    CameraFactory *factory = CameraManager::Instance()->m_factory;
    m_adjust = factory->CreateAdjust(id, params);
}

CameraRequest::~CameraRequest() {
    if (m_adjust) {
        delete m_adjust;
        m_adjust = 0;
    }
}

bool CameraRequest::ChangeAdjust(int adjustId, const CameraAdjustParam *params) {
    if (m_adjust) {
        if (m_adjust->m_status == CameraAdjust::STATUS_RUNNING) {
            return false;
        }
        delete m_adjust;
        m_adjust = 0;
    }
    m_adjustId = adjustId;
    int id = m_adjustId;
    CameraFactory *factory = CameraManager::Instance()->m_factory;
    m_adjust = factory->CreateAdjust(id, params);
    return true;
}

bool HasPriorityOver(const CameraRequest *request, const CameraRequest *other) {
    return request->m_priority >= other->m_priority;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
