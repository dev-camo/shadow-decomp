/* Camera mode slot helper (class and original file name unknown; placeholder names after USA
 * addresses): owns a CameraMode shared_ptr and an active SonicteamUSA::System::Camera::CameraRequest shared_ptr
 * registered through fn_8026F464 / released through fn_8026F444. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/fn_801CF520.h"
#include "Game/CameraMode.h"
#include "Game/CameraRequest.h"
#include "Game/ExternalCameraRequest.h"

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;

static float s_unk805E87E0 = 0.25f;

UnkCamModeSlot_801CF664::UnkCamModeSlot_801CF664(int arg) : m_active(false) {
    m_entry.reset();
    m_mode = fn_8026F6A4(g_unk805F5D18, &lbl_805812E4, arg);
}

UnkCamModeSlot_801CF664::~UnkCamModeSlot_801CF664() {
    fn_8026F444(m_entry);
    fn_8026F684(m_mode);
}

/* Guards on m_entry's pointee via HasEntry, then registers m_mode (which must be live;
 * fn_8026F464 dereferences it without a null check) and sets m_active to true without testing
 * whether fn_8026F464 returned a non-null entry. */
void UnkCamModeSlot_801CF664::Activate() {
    if (!HasEntry()) {
        CameraAdjustParam params(s_unk805E87E0);
        m_entry = fn_8026F464(m_mode, 0x14, g_unk805E87D8, &params, 0);
        m_active = true;
    }
}

void UnkCamModeSlot_801CF664::Deactivate() {
    fn_8026F444(m_entry);
    m_active = false;
}
