/* SonicteamUSA::System::Camera::CameraFactory (described in Game/CameraFactory.h), USA (GUPE8P)
 * 0x8000B50C-0x8000D094. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). This is the first file in the
 * link that inserts into a map. Both maps call the same insertion fix-up at 0x8000CD64. Its
 * colour and rotation helpers follow it here and are also used by tree removal in
 * ResourceManagerTask. The file boundary is inferred from that emission order. */
#include "Game/CameraFactory.h"
#include "Game/CameraModeMtnViewer.h"
#include "Game/CameraModeStop.h"
#include "Game/CameraModeUser.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

CameraFactory::CameraFactory() {
    m_modes.clear();
    m_adjusters.clear();
    fn_8000B904(-0x3FF, "MtnViewer", CameraModeMtnViewer::Create, 0);
    fn_8000B904(-0x400, "Stop", CameraModeStop::Create, 0);
    fn_8000B904(-0x3FE, "User", CameraModeUser::Create, 0);
}

CameraFactory::~CameraFactory() {}

CameraMode *CameraFactory::fn_8000BB00(int id, const UnkCameraModeParams_8000EBB0 *params,
                                       int arg1) const {
    return fn_8000B63C(id)->create(params, arg1);
}

CameraAdjust *CameraFactory::fn_8000BAB4(int id, const UnkCameraParams_8000B31C *params) const {
    const UnkAdjustEntry *entry = fn_8000B50C(id);
    if (entry->create != 0) {
        return entry->create(*params);
    }
    return 0;
}

void CameraFactory::fn_8000B904(int id, const char *name, ModeCreateFunc create, int arg) {
    std::pair<std::map<int, UnkModeEntry>::iterator, bool> result;
    result = m_modes.insert(std::pair<int, UnkModeEntry>(id, UnkModeEntry(name, create, arg)));
}

void CameraFactory::fn_8000B76C(int id, const char *name, AdjustCreateFunc create) {
    std::pair<std::map<int, UnkAdjustEntry>::iterator, bool> result;
    result = m_adjusters.insert(std::pair<int, UnkAdjustEntry>(id, UnkAdjustEntry(name, create)));
}

const CameraFactory::UnkModeEntry *CameraFactory::fn_8000B63C(int id) const {
    std::map<int, UnkModeEntry>::const_iterator it = m_modes.find(id);
    if (it == m_modes.end()) {
        return 0;
    }
    return &it->second;
}

const CameraFactory::UnkAdjustEntry *CameraFactory::fn_8000B50C(int id) const {
    std::map<int, UnkAdjustEntry>::const_iterator it = m_adjusters.find(id);
    if (it == m_adjusters.end()) {
        return 0;
    }
    return &it->second;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
