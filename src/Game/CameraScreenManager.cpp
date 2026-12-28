/* CameraScreenManager: the RenderWare camera of the game, the CameraScreen objects that share it
 * and the switch to the 2D view (USA (GUPE8P) 0x802717C0-0x80272BFC, Japan (GUPJ8P)
 * 0x80271BC0-0x80272FFC, PAL (GUPP8P) 0x80271BB4-0x80272FF0). The original file name is unknown,
 * but it sorts between CameraModeParam and CameraRequest: the North American Xbox release links the
 * files of a folder in alphabetical order, and this one (0x2BE60) stands between those two there.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
/* Matching workaround: <vector> before CameraScreenManager.h (which includes Boost) places
 * __vector_obj_imp::at after sp_counted_base_impl::dispose and get_deleter (3 swapped functions
 * without it) and places the checked_deleter RTTI string before "vector::at index out of range" in
 * .rodata. Revisit if the original include order or container/shared_ptr headers change. */
#include <vector>

#include "Game/CameraScreenManager.h"
#include "Game/CameraUtility.h"
#include "Game/CameraView.h"
#include "Game/NearZero.h"
#include "Game/ToRwMatrix.h"
#include "Game/CameraManager.h"
#include "Game/UnkScreen_80272E94.h"
#include "rw/rwcore.h"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraScreenManager;
using SonicteamUSA::System::Camera::CameraView;
using SonicteamUSA::System::Camera::g_defaultViewAngles;
using SonicteamUSA::System::Camera::GetScreenType;
using SonicteamUSA::System::Camera::GetScreenUserID;
using SonicteamUSA::System::Camera::GetViewWindow;
using SonicteamUSA::System::Camera::ViewAngles;

/* Screen sizes and the camera's view window (placeholder names; the static constructor at USA
 * (GUPE8P) 0x80272BB4 sets them). */
UnkSize_80272EDC<int> lbl_805F0150(640, 480);
Vector2 lbl_805F0158(0.5f * lbl_805EA980, 0.5f);
UnkSize_80272EDC<int> g_screenSize_805F0160(lbl_805F0150);
UnkSize_80272EDC<int> lbl_805F0168(lbl_805F0150);

/* The user ID and the type of the current screen, which fn_80271D28 sets (placeholder names). */
int lbl_805F0170;
int lbl_805F0174;

float lbl_805EA980 = 1.3195877f;

inline void CameraScreenManager::ReleaseCamera() {
    if (field_0x0 != NULL) {
        RwFrame *frame = RwCameraGetFrame(field_0x0);
        if (frame != NULL) {
            _rwObjectHasFrameSetFrame(field_0x0, NULL);
            RwFrameDestroy(frame);
        }
        field_0x0->frameBuffer = NULL;
        field_0x0->zBuffer = NULL;
        if (field_0x10 != NULL) {
            RwRasterDestroy(field_0x10);
            field_0x10 = NULL;
        }
        if (field_0xC != NULL) {
            RwRasterDestroy(field_0xC);
            field_0xC = NULL;
        }
        if (field_0x4 != NULL) {
            field_0x4 = field_0x8 = NULL;
        }
        RwCameraDestroy(field_0x0);
        field_0x0 = NULL;
    }
}

CameraScreenManager::CameraScreenManager()
    : field_0x0(NULL), field_0x4(NULL), field_0x8(NULL), field_0xC(NULL), field_0x10(NULL),
      field_0x20(1) {
    field_0x24.x = g_defaultViewAngles.x;
    field_0x24.y = g_defaultViewAngles.y;
    fn_802717C0();
}

CameraScreenManager::~CameraScreenManager() {
    ReleaseCamera();
    m_screens.clear();
}

void CameraScreenManager::fn_80271DB0() {
    m_screens.clear();
    for (int i = 0; i < 5; i++) {
        m_screens.push_back(boost::shared_ptr<SonicteamUSA::System::Camera::CameraScreen>(
            new SonicteamUSA::System::Camera::CameraScreen(i)));
    }
}

int fn_80271D8C(const CameraScreenManager *singleton, int index) {
    return GetScreenType(singleton->field_0x20, index);
}

void fn_80271D84(CameraScreenManager *singleton, s32 value) {
    singleton->field_0x20 = value;
}

void fn_80271D28(CameraScreenManager *singleton, s32 index) {
    if (index != -1 && index != lbl_805F0174) {
        singleton->m_screens.at(index)->Apply();
        lbl_805F0174 = index;
        lbl_805F0170 = GetScreenUserID(index);
    }
}

void fn_80271BA8(CameraScreenManager *singleton, s32 mode) {
    CameraManager *manager = CameraManager::Instance();
    const Matrix34 &matrix = manager->GetMatrix(mode);
    RwMatrix transform;
    ToRwMatrix(&transform, matrix);
    RwMatrixUpdate(&transform);

    RwFrame *frame = RwCameraGetFrame(singleton->field_0x0);
    RwFrameSetIdentity(frame);
    RwFrameTransform(frame, &transform, rwCOMBINEPOSTCONCAT);

    const CameraView &view = manager->GetView(mode);
    Vector2 scale;
    fn_80272DB0(&scale, GetScreenType(singleton->field_0x20, mode));
    ViewAngles angles = view.GetViewAngles();
    angles.x = angles.x * scale.x;
    angles.y = angles.y * scale.y;
    if (!IsNearEqual(singleton->field_0x24.x, angles.x) ||
        !IsNearEqual(singleton->field_0x24.y, angles.y)) {
        Vector2 tangents;
        GetViewWindow(&tangents, angles);
        /* Vector2 and RwV2d are both two floats. */
        RwCameraSetViewWindow(singleton->field_0x0, (const RwV2d *)&tangents);
        singleton->field_0x24.x = angles.x;
        singleton->field_0x24.y = angles.y;
    }
}

/* Returns whether a and b are less than 0.01 apart (squared distance below 0.0001; behaviour from
 * its body). */
static bool fn_80271B58(const Vector2 &a, const Vector2 &b) {
    return IsNearZero(a - b);
}

void CameraScreenManager::fn_80271A68() {
    fn_80271D28(this, 0);

    RwFrame *frame = RwCameraGetFrame(field_0x0);
    const RwMatrix *ltm = RwFrameGetLTM(frame);
    field_0x38.values[0][0] = ltm->right.x;
    field_0x38.values[0][1] = ltm->up.x;
    field_0x38.values[0][2] = ltm->at.x;
    field_0x38.values[0][3] = ltm->pos.x;
    field_0x38.values[1][0] = ltm->right.y;
    field_0x38.values[1][1] = ltm->up.y;
    field_0x38.values[1][2] = ltm->at.y;
    field_0x38.values[1][3] = ltm->pos.y;
    field_0x38.values[2][0] = ltm->right.z;
    field_0x38.values[2][1] = ltm->up.z;
    field_0x38.values[2][2] = ltm->at.z;
    field_0x38.values[2][3] = ltm->pos.z;
    RwFrameSetIdentity(frame);

    RwCamera *camera = field_0x0;
    field_0x30.x = camera->viewWindow.x;
    field_0x30.y = camera->viewWindow.y;
    if (!fn_80271B58(lbl_805F0158, field_0x30)) {
        RwV2d viewWindow;
        viewWindow.x = lbl_805F0158.x;
        viewWindow.y = lbl_805F0158.y;
        RwCameraSetViewWindow(field_0x0, &viewWindow);
    }
}

void CameraScreenManager::fn_8027195C() {
    RwMatrix transform;
    ToRwMatrix(&transform, field_0x38);
    RwMatrixUpdate(&transform);

    RwFrame *frame = RwCameraGetFrame(field_0x0);
    RwFrameSetIdentity(frame);
    RwFrameTransform(frame, &transform, rwCOMBINEPOSTCONCAT);

    RwCamera *camera = field_0x0;
    if (!IsNearEqual(field_0x30.x, camera->viewWindow.x) ||
        !IsNearEqual(field_0x30.y, camera->viewWindow.y)) {
        RwV2d viewWindow;
        viewWindow.x = field_0x30.x;
        viewWindow.y = field_0x30.y;
        RwCameraSetViewWindow(field_0x0, &viewWindow);
    }
}

void CameraScreenManager::fn_802717C0() {
    if (field_0x0 != NULL) {
        return;
    }
    field_0x0 = RwCameraCreate();
    if (field_0x0 == NULL) {
        return;
    }

    _rwObjectHasFrameSetFrame(field_0x0, RwFrameCreate());
    field_0x10 =
        RwRasterCreate(g_screenSize_805F0160.w, g_screenSize_805F0160.h, 0, rwRASTERTYPECAMERA);
    field_0xC =
        RwRasterCreate(g_screenSize_805F0160.w, g_screenSize_805F0160.h, 0, rwRASTERTYPEZBUFFER);
    field_0x4 = field_0x8 = field_0x10;
    field_0x0->frameBuffer = field_0x4;
    field_0x0->zBuffer = field_0xC;

    RwFrame *frame = RwCameraGetFrame(field_0x0);
    if (frame != NULL && field_0x0->frameBuffer != NULL && field_0x0->zBuffer != NULL) {
        RwV2d viewWindow;
        viewWindow.x = lbl_805F0158.x;
        viewWindow.y = lbl_805F0158.y;
        RwCameraSetViewWindow(field_0x0, &viewWindow);
        RwCameraSetFarClipPlane(field_0x0, 30000.0f);
        RwCameraSetNearClipPlane(field_0x0, 1.0f);
        return;
    }

    ReleaseCamera();
}
