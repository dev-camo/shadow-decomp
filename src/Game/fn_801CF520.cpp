/* Camera mode slot helper (class and original file name unknown; placeholder names after USA
 * addresses): owns a CameraMode shared_ptr and an active UnkCameraModeEntry_801CCBF4 shared_ptr
 * registered through fn_8026F464 / released through fn_8026F444. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

using SonicteamUSA::System::Camera::CameraMode;

extern "C" {
extern UnkCameraModeParams_8000EBB0 lbl_805812E4;
extern int g_unk805F5D18;
extern int g_unk805E87D8;
void fn_8026F684(boost::shared_ptr<CameraMode> &mode);
}

static float s_unk805E87E0 = 0.25f;

class UnkCamModeSlot_801CF664 {
  public:
    UnkCamModeSlot_801CF664(int arg);
    ~UnkCamModeSlot_801CF664();

    void Activate();
    void Deactivate();

    /* 0x00 */ bool m_active;
    /* 0x04 */ boost::shared_ptr<CameraMode> m_mode;
    /* 0x0C */ boost::shared_ptr<UnkCameraModeEntry_801CCBF4> m_entry;
};
CHECK_SIZEOF(UnkCamModeSlot_801CF664, 0x14);

extern "C" bool fn_801CA8A0(UnkCamModeSlot_801CF664 *slot);

UnkCamModeSlot_801CF664::UnkCamModeSlot_801CF664(int arg) : m_active(false) {
    m_entry.reset();
    m_mode = fn_8026F6A4(g_unk805F5D18, &lbl_805812E4, arg);
}

UnkCamModeSlot_801CF664::~UnkCamModeSlot_801CF664() {
    fn_8026F444(m_entry);
    fn_8026F684(m_mode);
}

void UnkCamModeSlot_801CF664::Activate() {
    if (!fn_801CA8A0(this)) {
        UnkCameraParams_8000B31C params(s_unk805E87E0);
        m_entry = fn_8026F464(m_mode, 0x14, g_unk805E87D8, &params, 0);
        m_active = true;
    }
}

void UnkCamModeSlot_801CF664::Deactivate() {
    fn_8026F444(m_entry);
    m_active = false;
}
