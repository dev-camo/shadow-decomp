/* PJSCamera::PJSCameraFactory (described in Game/PJSCameraFactory.h), USA (GUPE8P)
 * 0x801D03FC-0x801D06D8. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
/* The constructor addresses the unit's .rodata from its start (USA 0x804CF480), so the whole
 * section stays in the executable: 0x1C zero bytes that nothing references, the type names that
 * CharaColliBaseCharInfo.h produces, the class names of this file and the mode and adjuster names.
 * The zero bytes have no declaration here (their object is not identified), so every name offset
 * in the constructor is 0x1C lower than in the original.
 * Matching workaround: nothing here uses CharaColliBaseCharInfo.h's declarations; its stand-in
 * inline function (see that header) emits the two type names, first in .rodata as in the
 * original. Revisit when the original inline function or a real caller is recovered. */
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

/* Registers the camera modes and then the camera adjusters, each under its id and name. The modes
 * -1 ("Null") and 0 ("Command") and the adjusters -1 ("Void") and 0 ("None") get a null create
 * function; no mode is registered under 4 or 9. */
PJSCameraFactory::PJSCameraFactory() {
    fn_8000B904(-1, "Null", 0, 0);
    fn_8000B904(0, "Command", 0, 0);
    fn_8000B904(1, "Free", PJSCamera::CameraModeFree::Create, 0);
    fn_8000B904(2, "TestPlayer", PJSCamera::CameraModeTestPlayer::Create, 0);
    fn_8000B904(3, "TestPlayerNoRot", PJSCamera::CameraModeTestPlayerNoRot::Create, 0);
    fn_8000B904(5, "SetEditor", PJSCamera::CameraModeSetEditor::Create, 0);
    fn_8000B904(6, "SetCamEdit", PJSCamera::CameraModeSetCamEdit::Create, 0);
    fn_8000B904(7, "FixEye", PJSCamera::CameraModeFixEye::Create, 2);
    fn_8000B904(8, "FixLook", PJSCamera::CameraModeFixLook::Create, 0);
    fn_8000B904(10, "General", PJSCamera::CameraModeGeneral::Create, 0);
    fn_8000B904(11, "LookFront", PJSCamera::CameraModeLookFront::Create, 0);
    fn_8000B904(12, "FixEye2", PJSCamera::CameraModeFixEye2::Create, 3);
    fn_8000B904(13, "FixLook2", PJSCamera::CameraModeFixLook2::Create, 1);
    fn_8000B904(14, "FixLookChar", PJSCamera::CameraModeFixLookChar::Create, 0);

    fn_8000B76C(-1, "Void", 0);
    fn_8000B76C(0, "None", 0);
    fn_8000B76C(1, "LinerWorld", PJSCamera::AdjustLinerWorld::Create);
    fn_8000B76C(2, "LinerLocal", PJSCamera::AdjustLinerLocal::Create);
    fn_8000B76C(3, "OnlyAov", PJSCamera::AdjustOnlyAov::Create);
    fn_8000B76C(4, "CosRot", PJSCamera::AdjustCosRot::Create);
}

PJSCameraFactory::~PJSCameraFactory() {}

CameraTargetInfo *PJSCameraFactory::UnkSlot0() {
    return new PJSCamera::PJSCameraTargetInfo;
}
