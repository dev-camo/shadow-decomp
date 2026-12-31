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

#include "Game/Camera/CameraScreenManager.h"
#include "Game/Camera/CameraUtility.h"
#include "Game/Camera/CameraView.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/Camera/CameraManager.h"
#include "rw/rwcore.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* The size that the other two sizes start with (name inferred). */
Size<int> g_defaultScreenSize(640, 480);
/* The view window of a new camera and of the 2D view (name inferred). */
Vector2 g_defaultViewWindow(0.5f * g_aspectRatio, 0.5f);
Size<int> g_screenSize(g_defaultScreenSize);
/* The size of the display (name inferred). Nothing in the GameCube releases reads it; the North
 * American Xbox release uses it for m_displayFrameBuffer (0x2C005 and 0x2C011). */
Size<int> g_displaySize(g_defaultScreenSize);

int g_currentUserID;
int g_currentScreenType;

float g_aspectRatio = 1.3195877f;

CameraScreenManager::CameraScreenManager()
    : m_camera(NULL), m_frameBuffer(NULL), m_parentFrameBuffer(NULL), m_zBuffer(NULL),
      m_displayFrameBuffer(NULL), m_screenMode(ScreenMode::LeftRight) {
    m_viewAngles.x = g_defaultViewAngles.x;
    m_viewAngles.y = g_defaultViewAngles.y;
    CreateCamera();
}

CameraScreenManager::~CameraScreenManager() {
    ReleaseCamera();
    m_screens.clear();
}

void CameraScreenManager::CreateScreens() {
    m_screens.clear();
    for (int i = 0; i < 5; i++) {
        m_screens.push_back(boost::shared_ptr<CameraScreen>(new CameraScreen(i)));
    }
}

int CameraScreenManager::GetUserScreenType(int userId) const {
    return GetScreenType(m_screenMode, userId);
}

void CameraScreenManager::SetScreenMode(int screenMode) {
    m_screenMode = screenMode;
}

void CameraScreenManager::SetCurrentScreen(int screenType) {
    if (screenType != ScreenType::None && screenType != g_currentScreenType) {
        m_screens.at(screenType)->Apply();
        g_currentScreenType = screenType;
        g_currentUserID = GetScreenUserID(screenType);
    }
}

void CameraScreenManager::SetView(int unitIndex) {
    CameraManager *manager = CameraManager::Instance();
    const Matrix34 &matrix = manager->GetMatrix(unitIndex);
    RwMatrix transform;
    ToRwMatrix(&transform, matrix);
    RwMatrixUpdate(&transform);

    RwFrame *frame = RwCameraGetFrame(m_camera);
    RwFrameSetIdentity(frame);
    RwFrameTransform(frame, &transform, rwCOMBINEPOSTCONCAT);

    const CameraView &view = manager->GetView(unitIndex);
    Vector2 scale;
    GetViewAngleScale(&scale, GetScreenType(m_screenMode, unitIndex));
    ViewAngles angles = view.GetViewAngles();
    angles.x = angles.x * scale.x;
    angles.y = angles.y * scale.y;
    if (!IsNearEqual(m_viewAngles.x, angles.x) || !IsNearEqual(m_viewAngles.y, angles.y)) {
        Vector2 viewWindow;
        GetViewWindow(&viewWindow, angles);
        /* Vector2 and RwV2d are both two floats. */
        RwCameraSetViewWindow(m_camera, reinterpret_cast<const RwV2d *>(&viewWindow));
        m_viewAngles.x = angles.x;
        m_viewAngles.y = angles.y;
    }
}

void CameraScreenManager::Set2D() {
    SetCurrentScreen(ScreenType::Full);

    RwFrame *frame = RwCameraGetFrame(m_camera);
    const RwMatrix *ltm = RwFrameGetLTM(frame);
    m_savedMatrix.values[0][0] = ltm->right.x;
    m_savedMatrix.values[0][1] = ltm->up.x;
    m_savedMatrix.values[0][2] = ltm->at.x;
    m_savedMatrix.values[0][3] = ltm->pos.x;
    m_savedMatrix.values[1][0] = ltm->right.y;
    m_savedMatrix.values[1][1] = ltm->up.y;
    m_savedMatrix.values[1][2] = ltm->at.y;
    m_savedMatrix.values[1][3] = ltm->pos.y;
    m_savedMatrix.values[2][0] = ltm->right.z;
    m_savedMatrix.values[2][1] = ltm->up.z;
    m_savedMatrix.values[2][2] = ltm->at.z;
    m_savedMatrix.values[2][3] = ltm->pos.z;
    RwFrameSetIdentity(frame);

    RwCamera *camera = m_camera;
    m_savedViewWindow.x = camera->viewWindow.x;
    m_savedViewWindow.y = camera->viewWindow.y;
    if (!IsNearEqual(g_defaultViewWindow, m_savedViewWindow)) {
        RwV2d viewWindow;
        viewWindow.x = g_defaultViewWindow.x;
        viewWindow.y = g_defaultViewWindow.y;
        RwCameraSetViewWindow(m_camera, &viewWindow);
    }
}

void CameraScreenManager::Reset2D() {
    RwMatrix transform;
    ToRwMatrix(&transform, m_savedMatrix);
    RwMatrixUpdate(&transform);

    RwFrame *frame = RwCameraGetFrame(m_camera);
    RwFrameSetIdentity(frame);
    RwFrameTransform(frame, &transform, rwCOMBINEPOSTCONCAT);

    RwCamera *camera = m_camera;
    if (!IsNearEqual(m_savedViewWindow.x, camera->viewWindow.x) ||
        !IsNearEqual(m_savedViewWindow.y, camera->viewWindow.y)) {
        RwV2d viewWindow;
        viewWindow.x = m_savedViewWindow.x;
        viewWindow.y = m_savedViewWindow.y;
        RwCameraSetViewWindow(m_camera, &viewWindow);
    }
}

void CameraScreenManager::CreateCamera() {
    if (m_camera) {
        return;
    }
    m_camera = RwCameraCreate();
    if (m_camera) {
        _rwObjectHasFrameSetFrame(m_camera, RwFrameCreate());
        m_displayFrameBuffer =
            RwRasterCreate(g_screenSize.w, g_screenSize.h, 0, rwRASTERTYPECAMERA);
        m_zBuffer = RwRasterCreate(g_screenSize.w, g_screenSize.h, 0, rwRASTERTYPEZBUFFER);
        m_frameBuffer = m_parentFrameBuffer = m_displayFrameBuffer;
        m_camera->frameBuffer = m_frameBuffer;
        m_camera->zBuffer = m_zBuffer;

        RwFrame *frame = RwCameraGetFrame(m_camera);
        if (frame && m_camera->frameBuffer && m_camera->zBuffer) {
            RwV2d viewWindow;
            viewWindow.x = g_defaultViewWindow.x;
            viewWindow.y = g_defaultViewWindow.y;
            RwCameraSetViewWindow(m_camera, &viewWindow);
            RwCameraSetFarClipPlane(m_camera, 30000.0f);
            RwCameraSetNearClipPlane(m_camera, 1.0f);
        } else {
            ReleaseCamera();
        }
    }
}

void CameraScreenManager::ReleaseCamera() {
    if (m_camera) {
        RwFrame *frame = RwCameraGetFrame(m_camera);
        if (frame) {
            _rwObjectHasFrameSetFrame(m_camera, NULL);
            RwFrameDestroy(frame);
        }
        m_camera->frameBuffer = NULL;
        m_camera->zBuffer = NULL;
        if (m_displayFrameBuffer) {
            RwRasterDestroy(m_displayFrameBuffer);
            m_displayFrameBuffer = NULL;
        }
        if (m_zBuffer) {
            RwRasterDestroy(m_zBuffer);
            m_zBuffer = NULL;
        }
        if (m_frameBuffer) {
            m_frameBuffer = m_parentFrameBuffer = NULL;
        }
        RwCameraDestroy(m_camera);
        m_camera = NULL;
    }
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
