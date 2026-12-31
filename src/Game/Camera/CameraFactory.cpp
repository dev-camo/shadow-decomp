/* SonicteamUSA::System::Camera::CameraFactory (described in CameraFactory.h), USA (GUPE8P)
 * 0x8000B50C-0x8000D094. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). This is the first file in the
 * link that inserts into a map. Both maps call the same insertion fix-up at 0x8000CD64. Its
 * colour and rotation helpers follow it here and are also used by tree removal in
 * ResourceManagerTask. The file boundary is inferred from that emission order. */
#include "Game/Camera/CameraFactory.h"
#include "Game/Camera/CameraModeMtnViewer.h"
#include "Game/Camera/CameraModeStop.h"
#include "Game/Camera/CameraModeUser.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

CameraFactory::CameraFactory() {
    m_modes.clear();
    m_adjusters.clear();
    RegisterMode(Mode::MtnViewer, "MtnViewer", CameraModeMtnViewer::Create, 0);
    RegisterMode(Mode::Stop, "Stop", CameraModeStop::Create, 0);
    RegisterMode(Mode::User, "User", CameraModeUser::Create, 0);
}

CameraFactory::~CameraFactory() {}

CameraMode *CameraFactory::CreateMode(int id, const CameraModeParam *params, int unitIndex) const {
    return FindModeEntry(id)->create(params, unitIndex);
}

CameraAdjust *CameraFactory::CreateAdjust(int id, const CameraAdjustParam *params) const {
    const AdjustEntry *entry = FindAdjustEntry(id);
    if (entry->create) {
        return entry->create(*params);
    }
    return 0;
}

void CameraFactory::RegisterMode(int id, const char *name, ModeCreateFunc create, int flags) {
    std::pair<std::map<int, ModeEntry>::iterator, bool> result;
    result = m_modes.insert(std::pair<int, ModeEntry>(id, ModeEntry(name, create, flags)));
}

void CameraFactory::RegisterAdjust(int id, const char *name, AdjustCreateFunc create) {
    std::pair<std::map<int, AdjustEntry>::iterator, bool> result;
    result = m_adjusters.insert(std::pair<int, AdjustEntry>(id, AdjustEntry(name, create)));
}

const CameraFactory::ModeEntry *CameraFactory::FindModeEntry(int id) const {
    std::map<int, ModeEntry>::const_iterator it = m_modes.find(id);
    if (it == m_modes.end()) {
        return 0;
    }
    return &it->second;
}

const CameraFactory::AdjustEntry *CameraFactory::FindAdjustEntry(int id) const {
    std::map<int, AdjustEntry>::const_iterator it = m_adjusters.find(id);
    if (it == m_adjusters.end()) {
        return 0;
    }
    return &it->second;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
