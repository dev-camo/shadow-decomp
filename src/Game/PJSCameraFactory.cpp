/* PJSCamera::PJSCameraFactory (class name from RTTI; file name inferred from the class):
 * registers the game's camera modes and camera adjusters on the CameraFactory base. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
/* Matching workaround: CharaColliBaseCharInfo.h is included only for the 0x8C-byte .rodata prefix
 * (seven zero words and the CharaColliBaseCharInfo/CharaColliBase type names) that its headers
 * and stand-in inline function emit; no code in this file uses it directly. Revisit when the
 * original header include chain is recovered. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/PJSCameraFactory.h"
#include "Game/AdjustLinerLocal.h"
#include "Game/AdjustLinerWorld.h"
#include "Game/AdjustOnlyAov.h"
#include "Game/CameraModeFixEye.h"
#include "Game/CameraModeFixEye2.h"
#include "Game/CameraModeFixLook.h"
#include "Game/CameraModeFixLook2.h"
#include "Game/CameraModeFree.h"
#include "Game/CameraModeLookFront.h"
#include "Game/CameraModeSetCamEdit.h"
#include "Game/CameraModeSetEditor.h"
#include "Game/CameraModeTestPlayer.h"
#include "Game/CameraModeTestPlayerNoRot.h"

using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::UnkCamera_8029031C;

extern "C" {
/* Unrecovered camera mode and adjuster creators registered by PJSCameraFactory. */
CameraMode *fn_801C200C(const UnkCameraModeParams_8000EBB0 *params, int arg1);
CameraMode *fn_801FA718(const UnkCameraModeParams_8000EBB0 *params, int arg1);
CameraAdjust *fn_80358BD0(const UnkCameraParams_8000B31C &params);
}

namespace PJSCamera {

PJSCameraFactory::PJSCameraFactory() {
    RegisterMode(-1, "Null", 0, 0);
    RegisterMode(0, "Command", 0, 0);
    RegisterMode(1, "Free", CameraModeFree::Create, 0);
    RegisterMode(2, "TestPlayer", CameraModeTestPlayer::Create, 0);
    RegisterMode(3, "TestPlayerNoRot", CameraModeTestPlayerNoRot::Create, 0);
    RegisterMode(5, "SetEditor", CameraModeSetEditor::Create, 0);
    RegisterMode(6, "SetCamEdit", CameraModeSetCamEdit::Create, 0);
    RegisterMode(7, "FixEye", CameraModeFixEye::Create, 2);
    RegisterMode(8, "FixLook", CameraModeFixLook::Create, 0);
    RegisterMode(10, "General", fn_801C200C, 0);
    RegisterMode(11, "LookFront", CameraModeLookFront::Create, 0);
    RegisterMode(12, "FixEye2", CameraModeFixEye2::Create, 3);
    RegisterMode(13, "FixLook2", CameraModeFixLook2::Create, 1);
    RegisterMode(14, "FixLookChar", fn_801FA718, 0);

    RegisterAdjust(-1, "Void", 0);
    RegisterAdjust(0, "None", 0);
    RegisterAdjust(1, "LinerWorld", AdjustLinerWorld::Create);
    RegisterAdjust(2, "LinerLocal", AdjustLinerLocal::Create);
    RegisterAdjust(3, "OnlyAov", AdjustOnlyAov::Create);
    RegisterAdjust(4, "CosRot", fn_80358BD0);
}

PJSCameraFactory::~PJSCameraFactory() {}

UnkCamera_8029031C *PJSCameraFactory::CreateCamera() {
    return new UnkCamera_8029031C();
}

} // namespace PJSCamera
