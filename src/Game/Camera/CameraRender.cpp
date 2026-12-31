/* The camera render tasks CameraMatrixChangeFor2D, RenderStop, RenderStart, CameraRenderClose and
 * CameraRender (file name inferred from the class names). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraRender.h"
#include "CRI/crimwsfd.h"
#include "Game/System/TMovieManager.h"
#include "Game/System/TPerfomance.h"
#include "Game/GameState/GameState.h"
#include "Game/System/CLIGHT.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/System/LandManager.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <dolphin/os.h>

using SonicteamUSA::System::Camera::CameraScreenManager;

bool g_yieldOnFrameUpdate;

const char *CameraRender::s_name = "CameraRender";
const char *CameraRenderClose::s_name = "CameraRenderClose";
const char *RenderStart::s_name = "RenderStart";
const char *RenderStop::s_name = "RenderStop";

CameraRender::CameraRender(Task *parent, u32 flags) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    RegisterHandleUser(*this);
    m_renderFlags = flags;
}

inline void CameraRender::SetRenderState() {
    LandManager::Instance()->SetRenderState(m_renderFlags, NULL);
}

/* Requires CameraScreenManager to hold a live camera: the camera is used without a null check.
 * CLIGHT's world is optional. When there is one, adds the camera to it. Then begins the camera's
 * update and sets the level's render states, with or without a world. Then, again only when there
 * is a world, sets rpWORLDNORMALS and rpWORLDLIGHT in the world's flags and passes the world to
 * CLIGHT::ChangeWorld. */
void CameraRender::Update(float dt) {
    RpWorld *world = CLIGHT::Instance()->m_world;

    if (world) {
        RpWorldAddCamera(world, CameraScreenManager::Instance()->m_camera);
    }
    RwCameraBeginUpdate(CameraScreenManager::Instance()->m_camera);
    SetRenderState();

    if (world) {
        world->flags |= rpWORLDNORMALS | rpWORLDLIGHT;
        CLIGHT::Instance()->ChangeWorld(world);
    }
}

CameraRenderClose::CameraRenderClose(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    RegisterHandleUser(*this);
}

/* Requires CameraScreenManager to hold a live camera (used without a null check). Ends the camera's
 * update before the world is checked, then removes the camera from CLIGHT's world only when there
 * is one. */
void CameraRenderClose::Update(float dt) {
    RwCameraEndUpdate(CameraScreenManager::Instance()->m_camera);

    RpWorld *world = CLIGHT::Instance()->m_world;
    if (world) {
        RpWorldRemoveCamera(world, CameraScreenManager::Instance()->m_camera);
    }
}

RenderStart::RenderStart(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    g_yieldOnFrameUpdate = false;
}

/* Yields the thread and, when a TMovieManager exists, waits for the next vertical sync; then clears
 * the image and Z buffer of CameraScreenManager's camera to g_gameState.backgroundColor. */
void RenderStart::Update(float dt) {
    OSYieldThread();
    if (g_movieManager) {
        mwPlySwitchToIdle();
    }
    /* The clear reads the four bytes as an RwRGBA, although TFogSet stores blue first (see
     * BackgroundColor). */
    RwCameraClear(CameraScreenManager::Instance()->m_camera, (RwRGBA *)&g_gameState.backgroundColor,
                  rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
    StartRenderTimer(0);
}

RenderStop::RenderStop(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

/* Shows the finished picture. */
void RenderStop::Update(float dt) {
    RwCamera *camera = CameraScreenManager::Instance()->m_camera;

    StopRenderTimer(0);
    RsCameraShowRaster(camera);
}

CameraMatrixChangeFor2D::CameraMatrixChangeFor2D(Task *parent, bool set2D) : Task(parent) {
    SetUpdateWhilePaused();
    m_set2D = set2D;
    if (m_set2D) {
        m_name = "CameraMatrix->Set2D";
    } else {
        m_name = "CameraMatrix->Reset2D";
    }
}

void CameraMatrixChangeFor2D::Update(float dt) {
    if (m_set2D) {
        CameraScreenManager::Instance()->Set2D();
    } else {
        CameraScreenManager::Instance()->Reset2D();
    }
}

CameraMatrixChangeFor2D::~CameraMatrixChangeFor2D() {}
