/* The camera render tasks CameraMatrixChangeFor2D, RenderStop, RenderStart, CameraRenderClose and
 * CameraRender (file name inferred from the class names). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/CameraRender.h"
#include "CRI/crimwsfd.h"
#include "Game/TMovieManager.h"
#include "Game/TPerfomance.h"
#include "Game/GameState.h"
#include "Game/CLIGHT.h"
#include "Game/CameraScreenManager.h"
#include "Game/LandManager.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <dolphin/os.h>

using SonicteamUSA::System::Camera::CameraScreenManager;

u8 lbl_805EF948;

const char *CameraRender::s_name = "CameraRender";
const char *CameraRenderClose::s_name = "CameraRenderClose";
const char *RenderStart::s_name = "RenderStart";
const char *RenderStop::s_name = "RenderStop";

CameraRender::CameraRender(Task *parent, u32 flags) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    fn_80045A64(*this);
    m_renderFlags = flags;
}

void CameraRender::SetRenderState() {
    LandManager::Instance()->SetRenderState(m_renderFlags, NULL);
}

/* Requires CameraScreenManager to hold a live camera: the camera is used without a null check.
 * CLIGHT's world is optional. When there is one, adds the camera to it. Then begins the camera's
 * update and sets the level's render states, with or without a world. Then, again only when there
 * is a world, sets rpWORLDNORMALS and rpWORLDLIGHT in the world's flags and passes the world to
 * CLIGHT::ChangeWorld. */
void CameraRender::Update(float dt) {
    RpWorld *world = CLIGHT::Instance()->m_world;

    if (world != 0) {
        RpWorldAddCamera(world, CameraScreenManager::Instance()->field_0x0);
    }
    RwCameraBeginUpdate(CameraScreenManager::Instance()->field_0x0);
    SetRenderState();

    if (world != 0) {
        world->flags |= rpWORLDNORMALS | rpWORLDLIGHT;
        CLIGHT::Instance()->ChangeWorld(world);
    }
}

CameraRenderClose::CameraRenderClose(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    fn_80045A64(*this);
}

/* Requires CameraScreenManager to hold a live camera (used without a null check). Ends the camera's
 * update before the world is checked, then removes the camera from CLIGHT's world only when there
 * is one. */
void CameraRenderClose::Update(float dt) {
    RwCameraEndUpdate(CameraScreenManager::Instance()->field_0x0);

    RpWorld *world = CLIGHT::Instance()->m_world;
    if (world != 0) {
        RpWorldRemoveCamera(world, CameraScreenManager::Instance()->field_0x0);
    }
}

RenderStart::RenderStart(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    lbl_805EF948 = 0;
}

/* Yields the thread and, when a TMovieManager exists, waits for the next vertical sync; then clears
 * the image and Z buffer of CameraScreenManager's camera to g_gameState.backgroundColor and records
 * the time in record 0. */
void RenderStart::Update(float dt) {
    OSYieldThread();
    if (lbl_805EE0B0 != 0) {
        mwPlySwitchToIdle();
    }
    /* The clear reads the four bytes as an RwRGBA, although TFogSet stores blue first (see
     * BackgroundColor). */
    RwCameraClear(CameraScreenManager::Instance()->field_0x0,
                  (RwRGBA *)&g_gameState.backgroundColor, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
    fn_801CFFDC(0);
}

RenderStop::RenderStop(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

/* Records in record 0 the time elapsed since RenderStart's update, then passes
 * CameraScreenManager's camera to RsCameraShowRaster. */
void RenderStop::Update(float dt) {
    RwCamera *camera = CameraScreenManager::Instance()->field_0x0;

    fn_801CFEEC(0);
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
        CameraScreenManager::Instance()->fn_80271A68();
    } else {
        CameraScreenManager::Instance()->fn_8027195C();
    }
}

CameraMatrixChangeFor2D::~CameraMatrixChangeFor2D() {}
