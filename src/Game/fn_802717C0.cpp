/* The camera screen singleton (UnkSingleton_8000DCC0): the RenderWare camera, the split-screen
 * CameraScreen objects and the 2D view switch (USA (GUPE8P) 0x802717C0..0x80272BFC, Japan
 * (GUPJ8P) 0x80271BC0..0x80272FFC, PAL (GUPP8P) 0x80271BB4..0x80272FF0; original file name
 * unknown). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
/* Matching workaround: <vector> before UnkSingleton_8000DCC0.h (which includes Boost) places
 * __vector_obj_imp::at after sp_counted_base_impl::dispose and get_deleter (3 swapped functions
 * without it) and places the checked_deleter RTTI string before "vector::at index out of range"
 * in .rodata. Revisit if the original include order or container/shared_ptr headers change. */
#include <vector>

#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/CameraModeUser.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8000AD08_near_equal.h"
#include "rw/rwcore.h"

using SonicteamUSA::System::Camera::GetScreenType;
using SonicteamUSA::System::Camera::GetScreenUserID;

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

inline void UnkSingleton_8000DCC0::ReleaseCamera() {
    if (field_0x0 != NULL) {
        RwFrame *frame = (RwFrame *)field_0x0->object.parent;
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

UnkSingleton_8000DCC0::UnkSingleton_8000DCC0()
    : field_0x0(NULL), field_0x4(NULL), field_0x8(NULL), field_0xC(NULL), field_0x10(NULL),
      field_0x20(1) {
    field_0x24.x = g_unk805EDFA8.x;
    field_0x24.y = g_unk805EDFA8.y;
    fn_802717C0();
}

UnkSingleton_8000DCC0::~UnkSingleton_8000DCC0() {
    ReleaseCamera();
    m_screens.clear();
}

void UnkSingleton_8000DCC0::fn_80271DB0() {
    m_screens.clear();
    for (int i = 0; i < 5; i++) {
        m_screens.push_back(boost::shared_ptr<SonicteamUSA::System::Camera::CameraScreen>(
            new SonicteamUSA::System::Camera::CameraScreen(i)));
    }
}

int fn_80271D8C(const UnkSingleton_8000DCC0 *singleton, int index) {
    return GetScreenType(singleton->field_0x20, index);
}

void fn_80271D84(UnkSingleton_8000DCC0 *singleton, s32 value) {
    singleton->field_0x20 = value;
}

void fn_80271D28(UnkSingleton_8000DCC0 *singleton, s32 index) {
    if (index != -1 && index != lbl_805F0174) {
        singleton->m_screens.at(index)->Apply();
        lbl_805F0174 = index;
        lbl_805F0170 = GetScreenUserID(index);
    }
}

void fn_80271BA8(UnkSingleton_8000DCC0 *singleton, s32 mode) {
    UnkManager_80009548 *manager = UnkManager_80009548::Instance();
    const Matrix34 &matrix = manager->GetMatrix(mode);
    RwMatrix transform;
    transform.right.x = matrix.values[0][0];
    transform.right.y = matrix.values[1][0];
    transform.right.z = matrix.values[2][0];
    transform.up.x = matrix.values[0][1];
    transform.up.y = matrix.values[1][1];
    transform.up.z = matrix.values[2][1];
    transform.at.x = matrix.values[0][2];
    transform.at.y = matrix.values[1][2];
    transform.at.z = matrix.values[2][2];
    transform.pos.x = matrix.values[0][3];
    transform.pos.y = matrix.values[1][3];
    transform.pos.z = matrix.values[2][3];
    transform.pad3 = 0;
    transform.pad2 = 0;
    transform.pad1 = 0;
    transform.flags = 0;
    RwMatrixUpdate(&transform);

    RwFrame *frame = (RwFrame *)singleton->field_0x0->object.parent;
    RwFrameSetIdentity(frame);
    RwFrameTransform(frame, &transform, rwCOMBINEPOSTCONCAT);

    const UnkCameraModePoints_8000AA70 &view = manager->GetView(mode);
    Vector2 scale;
    fn_80272DB0(&scale, GetScreenType(singleton->field_0x20, mode));
    Vector2 angles = view.GetViewAngles();
    angles.x = angles.x * scale.x;
    angles.y = angles.y * scale.y;
    if (!fn_801C455C(singleton->field_0x24.x, angles.x) ||
        !fn_801C455C(singleton->field_0x24.y, angles.y)) {
        Vector2 tangents;
        fn_8000F860(&tangents, &angles);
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

void UnkSingleton_8000DCC0::fn_80271A68() {
    fn_80271D28(this, 0);

    RwFrame *frame = (RwFrame *)field_0x0->object.parent;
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

void UnkSingleton_8000DCC0::fn_8027195C() {
    RwMatrix transform;
    transform.right.x = field_0x38.values[0][0];
    transform.right.y = field_0x38.values[1][0];
    transform.right.z = field_0x38.values[2][0];
    transform.up.x = field_0x38.values[0][1];
    transform.up.y = field_0x38.values[1][1];
    transform.up.z = field_0x38.values[2][1];
    transform.at.x = field_0x38.values[0][2];
    transform.at.y = field_0x38.values[1][2];
    transform.at.z = field_0x38.values[2][2];
    transform.pos.x = field_0x38.values[0][3];
    transform.pos.y = field_0x38.values[1][3];
    transform.pos.z = field_0x38.values[2][3];
    transform.pad3 = 0;
    transform.pad2 = 0;
    transform.pad1 = 0;
    transform.flags = 0;
    RwMatrixUpdate(&transform);

    RwFrame *frame = (RwFrame *)field_0x0->object.parent;
    RwFrameSetIdentity(frame);
    RwFrameTransform(frame, &transform, rwCOMBINEPOSTCONCAT);

    RwCamera *camera = field_0x0;
    if (!fn_801C455C(field_0x30.x, camera->viewWindow.x) ||
        !fn_801C455C(field_0x30.y, camera->viewWindow.y)) {
        RwV2d viewWindow;
        viewWindow.x = field_0x30.x;
        viewWindow.y = field_0x30.y;
        RwCameraSetViewWindow(field_0x0, &viewWindow);
    }
}

void UnkSingleton_8000DCC0::fn_802717C0() {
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

    RwFrame *frame = (RwFrame *)field_0x0->object.parent;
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
