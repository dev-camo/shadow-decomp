/* Camera mode slot helper (class unknown; placeholder names after USA addresses). File name
 * inferred: the North American Xbox release links the files of a folder in alphabetical order, and
 * this one (0x165540) stands behind StageDefaultCamera.cpp there. Owns a CameraMode shared_ptr and
 * an active SonicteamUSA::System::Camera::CameraRequest shared_ptr registered through
 * CreateCameraRequest / released through ReleaseCameraRequest. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/StageUtilityCamera.h"
#include "Game/CameraMode.h"
#include "Game/CameraRequest.h"
#include "Game/ExternalCameraRequest.h"

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CreateCameraMode;
using SonicteamUSA::System::Camera::CreateCameraRequest;
using SonicteamUSA::System::Camera::ReleaseCameraMode;
using SonicteamUSA::System::Camera::ReleaseCameraRequest;

static float s_unk805E87E0 = 0.25f;

UnkCamModeSlot_801CF664::UnkCamModeSlot_801CF664(int arg) : m_active(false) {
    m_entry.reset();
    m_mode = CreateCameraMode(g_unk805F5D18, &lbl_805812E4, arg);
}

UnkCamModeSlot_801CF664::~UnkCamModeSlot_801CF664() {
    ReleaseCameraRequest(m_entry);
    ReleaseCameraMode(m_mode);
}

/* Guards on m_entry's pointee via HasEntry, then registers m_mode (which must be live;
 * CreateCameraRequest dereferences it without a null check) and sets m_active to true without
 * testing whether CreateCameraRequest returned a non-null entry. */
void UnkCamModeSlot_801CF664::Activate() {
    if (!HasEntry()) {
        CameraAdjustParam params(s_unk805E87E0);
        m_entry = CreateCameraRequest(m_mode, 0x14, g_unk805E87D8, &params, 0);
        m_active = true;
    }
}

void UnkCamModeSlot_801CF664::Deactivate() {
    ReleaseCameraRequest(m_entry);
    m_active = false;
}
