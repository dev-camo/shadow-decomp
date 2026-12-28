/* PJSCamera::PJSCameraFactory (described in Game/PJSCameraFactory.h), USA (GUPE8P)
 * 0x801D03FC-0x801D06D8. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
/* The constructor addresses the unit's .rodata from its start (USA 0x804CF480), so the whole
 * section stays in the executable: the zero templates of ToRwV3d.h, which
 * CharaColliBaseCharInfo.h includes through RangeBase.h, the type names that
 * CharaColliBaseCharInfo.h produces, the class names of this file and the mode and adjuster names.
 * Matching workaround: nothing here uses CharaColliBaseCharInfo.h's declarations; its stand-in
 * inline function (see that header) emits the two type names. Revisit when the original inline
 * function or a real caller is recovered. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/PJSCameraFactory.h"
#include "Game/AdjustCosRot.h"
#include "Game/AdjustLinerLocal.h"
#include "Game/AdjustLinerWorld.h"
#include "Game/AdjustOnlyAov.h"
#include "Game/CameraFactory.h"
#include "Game/CameraModeFixEye.h"
#include "Game/CameraModeFixEye2.h"
#include "Game/CameraModeFixLook.h"
#include "Game/CameraModeFixLook2.h"
#include "Game/CameraModeFixLookChar.h"
#include "Game/CameraModeFree.h"
#include "Game/CameraModeGeneral.h"
#include "Game/CameraModeLookFront.h"
#include "Game/CameraModeSetCamEdit.h"
#include "Game/CameraModeSetEditor.h"
#include "Game/CameraModeTestPlayer.h"
#include "Game/CameraModeTestPlayerNoRot.h"
#include "Game/PJSCameraTargetInfo.h"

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
