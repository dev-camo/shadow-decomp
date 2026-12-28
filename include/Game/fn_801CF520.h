#ifndef GAME_FN_801CF520_H
#define GAME_FN_801CF520_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
struct CameraRequest;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* Camera mode slot helper (class and original file name unknown; placeholder names after USA
 * addresses): owns a CameraMode shared_ptr and an active
 * SonicteamUSA::System::Camera::CameraRequest shared_ptr registered through CreateCameraRequest /
 * released through ReleaseCameraRequest. Its members are defined in Game/fn_801CF520.cpp; the stage
 * camera manager's implementation (Game/StageCameraManager.cpp) keeps one at 0x54. */
class UnkCamModeSlot_801CF664 {
  public:
    UnkCamModeSlot_801CF664(int arg);
    ~UnkCamModeSlot_801CF664();

    void Activate();
    void Deactivate();

    /* Whether m_entry holds an entry (name inferred). The linked copy at USA 0x801CA8A0 follows
     * the stage camera manager's state change (0x801C9EA4), its first caller; Activate also calls
     * it out of line. */
    bool HasEntry() {
        return m_entry.get() != 0;
    }

    /* Records attempted activation (set to true in Activate without testing CreateCameraRequest's
     * result; cleared in Deactivate). */
    /* 0x00 */ bool m_active;
    /* 0x04 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_mode;
    /* 0x0C */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraRequest> m_entry;
};
CHECK_SIZEOF(UnkCamModeSlot_801CF664, 0x14);

#endif
