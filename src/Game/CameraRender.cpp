/* The camera render tasks CameraMatrixChangeFor2D, RenderStop, RenderStart, CameraRenderClose and
 * CameraRender (file name inferred from the class names). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/CameraRender.h"
#include "CRI/crimwsfd.h"
#include "Game/TMovieManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkRenderManager_800289B0.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/fn_80051A94.h"
#include "Game/fn_8003A840.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <dolphin/os.h>

u8 lbl_805EF948;

const char *CameraRender::s_name = "CameraRender";
const char *CameraRenderClose::s_name = "CameraRenderClose";
const char *RenderStart::s_name = "RenderStart";
const char *RenderStop::s_name = "RenderStop";

CameraRender::CameraRender(Task *parent, u32 flags) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    fn_80045A64(*this);
    field_0x30 = flags;
}

void CameraRender::fn_801D01B4() {
    UnkManager_8003A840::Instance()->SetRenderState(field_0x30, 0);
}

/* Requires UnkSingleton_8000DCC0 to hold a live camera: the camera is used without a null check.
 * The render manager's world is optional. When the manager has a world, adds the camera to it. Then
 * begins the camera's update and calls fn_801D01B4, with or without a world. Then, again only when
 * there is a world, sets rpWORLDNORMALS and rpWORLDLIGHT in the world's flags and passes the world
 * to the render manager's SetWorld. */
void CameraRender::Update(float dt) {
    RpWorld *world = UnkRenderManagerSingleton_800289B0::Instance()->m_world;

    if (world != 0) {
        RpWorldAddCamera(world, UnkSingleton_8000DCC0::Instance()->field_0x0);
    }
    RwCameraBeginUpdate(UnkSingleton_8000DCC0::Instance()->field_0x0);
    fn_801D01B4();

    if (world != 0) {
        world->flags |= rpWORLDNORMALS | rpWORLDLIGHT;
        UnkRenderManagerSingleton_800289B0::Instance()->SetWorld(world);
    }
}

CameraRenderClose::CameraRenderClose(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    fn_80045A64(*this);
}

/* Requires UnkSingleton_8000DCC0 to hold a live camera (used without a null check). Ends the
 * camera's update before the world is checked, then removes the camera from the render manager's
 * world only when there is one. */
void CameraRenderClose::Update(float dt) {
    RwCameraEndUpdate(UnkSingleton_8000DCC0::Instance()->field_0x0);

    RpWorld *world = UnkRenderManagerSingleton_800289B0::Instance()->m_world;
    if (world != 0) {
        RpWorldRemoveCamera(world, UnkSingleton_8000DCC0::Instance()->field_0x0);
    }
}

RenderStart::RenderStart(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    lbl_805EF948 = 0;
}

extern "C" void fn_801CFFDC(int index) {
    lbl_80573B78[index].field_0x8 = fn_80051A94();
}

/* Yields the thread and, when a TMovieManager exists, waits for the next vertical sync; then clears
 * the image and Z buffer of UnkSingleton_8000DCC0's camera to the colour at the start of
 * lbl_8057D6A0 and records the time in record 0. */
void RenderStart::Update(float dt) {
    OSYieldThread();
    if (lbl_805EE0B0 != 0) {
        mwPlySwitchToIdle();
    }
    /* The colour record's byte names come from TFogSet's stores; the clear reads the same four
     * bytes as an RwRGBA. */
    RwCameraClear(UnkSingleton_8000DCC0::Instance()->field_0x0, (RwRGBA *)&lbl_8057D6A0.field_0x0,
                  rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
    fn_801CFFDC(0);
}

RenderStop::RenderStop(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

extern "C" void fn_801CFEEC(int index) {
    lbl_80573B78[index].field_0x0 = fn_80051A94() - lbl_80573B78[index].field_0x8;
}

/* Records in record 0 the time elapsed since RenderStart's update, then passes
 * UnkSingleton_8000DCC0's camera to fn_800519F0. */
void RenderStop::Update(float dt) {
    RwCamera *camera = UnkSingleton_8000DCC0::Instance()->field_0x0;

    fn_801CFEEC(0);
    fn_800519F0(camera);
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
        UnkSingleton_8000DCC0::Instance()->fn_80271A68();
    } else {
        UnkSingleton_8000DCC0::Instance()->fn_8027195C();
    }
}

CameraMatrixChangeFor2D::~CameraMatrixChangeFor2D() {}
