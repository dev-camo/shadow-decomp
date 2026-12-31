/* PJSCamera::PJSCameraFactory (described in PJSCameraFactory.h), USA (GUPE8P)
 * 0x801D03FC-0x801D06D8. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/PJSCameraFactory.h"
#include "Game/Camera/AdjustCosRot.h"
#include "Game/Camera/AdjustLinerLocal.h"
#include "Game/Camera/AdjustLinerWorld.h"
#include "Game/Camera/AdjustOnlyAov.h"
#include "Game/Camera/CameraFactory.h"
#include "Game/Camera/CameraModeFixEye.h"
#include "Game/Camera/CameraModeFixEye2.h"
#include "Game/Camera/CameraModeFixLook.h"
#include "Game/Camera/CameraModeFixLook2.h"
#include "Game/Camera/CameraModeFixLookChar.h"
#include "Game/Camera/CameraModeFree.h"
#include "Game/Camera/CameraModeGeneral.h"
#include "Game/Camera/CameraModeLookFront.h"
#include "Game/Camera/CameraModeSetCamEdit.h"
#include "Game/Camera/CameraModeSetEditor.h"
#include "Game/Camera/CameraModeTestPlayer.h"
#include "Game/Camera/CameraModeTestPlayerNoRot.h"
#include "Game/Camera/PJSCameraTargetInfo.h"

using PJSCamera::PJSCameraFactory;
using SonicteamUSA::System::Camera::CameraTargetInfo;

PJSCameraFactory::PJSCameraFactory() {
    RegisterMode(Mode::Null, "Null", 0, 0);
    RegisterMode(Mode::Command, "Command", 0, 0);
    RegisterMode(Mode::Free, "Free", CameraModeFree::Create, 0);
    RegisterMode(Mode::TestPlayer, "TestPlayer", CameraModeTestPlayer::Create, 0);
    RegisterMode(Mode::TestPlayerNoRot, "TestPlayerNoRot", CameraModeTestPlayerNoRot::Create, 0);
    RegisterMode(Mode::SetEditor, "SetEditor", CameraModeSetEditor::Create, 0);
    RegisterMode(Mode::SetCamEdit, "SetCamEdit", CameraModeSetCamEdit::Create, 0);
    RegisterMode(Mode::FixEye, "FixEye", CameraModeFixEye::Create, MODE_FLAG_FIX_EYE);
    RegisterMode(Mode::FixLook, "FixLook", CameraModeFixLook::Create, 0);
    RegisterMode(Mode::General, "General", CameraModeGeneral::Create, 0);
    RegisterMode(Mode::LookFront, "LookFront", CameraModeLookFront::Create, 0);
    RegisterMode(Mode::FixEye2, "FixEye2", CameraModeFixEye2::Create,
                 MODE_FLAG_EXTRA_CAMERA | MODE_FLAG_FIX_EYE);
    RegisterMode(Mode::FixLook2, "FixLook2", CameraModeFixLook2::Create, MODE_FLAG_EXTRA_CAMERA);
    RegisterMode(Mode::FixLookChar, "FixLookChar", CameraModeFixLookChar::Create, 0);

    RegisterAdjust(Adjust::Void, "Void", 0);
    RegisterAdjust(Adjust::None, "None", 0);
    RegisterAdjust(Adjust::LinerWorld, "LinerWorld", AdjustLinerWorld::Create);
    RegisterAdjust(Adjust::LinerLocal, "LinerLocal", AdjustLinerLocal::Create);
    RegisterAdjust(Adjust::OnlyAov, "OnlyAov", AdjustOnlyAov::Create);
    RegisterAdjust(Adjust::CosRot, "CosRot", AdjustCosRot::Create);
}

PJSCameraFactory::~PJSCameraFactory() {}

CameraTargetInfo *PJSCameraFactory::CreateTargetInfo() {
    return new PJSCameraTargetInfo;
}
