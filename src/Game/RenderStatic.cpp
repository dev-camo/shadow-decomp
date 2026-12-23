#include "Game/CameraRender.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Layout of the 23-entry render-level descriptor table at 0x804D143C in the USA release
 * (placeholder struct and member names; fields come from UnkLayerManager_80046178's constructor). */
struct UnkRenderLevelInfo_804D143C {
    /* 0x00 */ const char *name;
    /* 0x04 */ u8 createCameraRender;
    /* 0x08 */ u32 cameraRenderFlags;
    /* 0x0C */ s32 matrix2DMode;
    /* 0x10 */ s32 attachIndex;
};
CHECK_SIZEOF(UnkRenderLevelInfo_804D143C, 0x14);

static const UnkRenderLevelInfo_804D143C s_renderLevels[23] = {
    {"RenderLevel_PreRender", 0, 0x00000000, 0, 0},
    {"RenderLevel_OpeqWorld", 0, 0x00000000, 0, 1},
    {"RenderLevel_Opeq", 1, 0x00000020, 0, 1},
    {"RenderLevel_PunchWorld", 0, 0x00000000, 0, 1},
    {"RenderLevel_Punch", 1, 0x00000800, 0, 1},
    {"RenderLevel_TransWorld", 0, 0x00000000, 0, 1},
    {"RenderLevel_Trans", 1, 0x00000040, 0, 1},
    {"RenderLevel_AddWorld", 0, 0x00000000, 0, 1},
    {"RenderLevel_Add", 1, 0x00000080, 0, 1},
    {"RenderLevel_GlareWorld", 0, 0x00000000, 0, 1},
    {"RenderLevel_Glare", 1, 0x00000080, 0, 1},
    {"RenderLevel_PostGlare", 0, 0x00000000, 0, 1},
    {"RenderLevel_Sprite3D", 1, 0x00000020, 0, 1},
    {"RenderLevel_Last", 0, 0x00000000, 0, 1},
    {"RenderLevel_Sprite", 1, 0x00000418, 1, 2},
    {"RenderLevel_OnFade", 1, 0x00000418, 0, 2},
    {"RenderLevel_Gindows", 1, 0x00000418, 0, 2},
    {"RenderLevel_SpriteLast", 0, 0x00000000, 2, 2},
    {"RenderLevel_PostRender", 0, 0x00000000, 0, 3},
    {"RenderLevel_SpriteBack", 0, 0x00000000, 0, -1},
    {"RenderLevel_SpriteMiddle", 0, 0x00000000, 0, -1},
    {"RenderLevel_SpriteFront", 0, 0x00000000, 0, -1},
    {"RenderLevel_PostEffect", 0, 0x00000000, 0, -1},
};

/* RenderStatic, RenderDiv, CameraEnd and CameraStart (class names and Task base from RTTI).
 * Function definitions are ordered for MWCC's -inline deferred reverse emission. */
class RenderStatic : public Task {
  public:
    RenderStatic(Task *parent);
    virtual ~RenderStatic();
    virtual void Update(float dt);
};
CHECK_SIZEOF(RenderStatic, 0x28);

class RenderDiv : public Task {
  public:
    RenderDiv(Task *parent);
    virtual void Update(float dt);
};
CHECK_SIZEOF(RenderDiv, 0x28);

class CameraEnd : public Task {
  public:
    CameraEnd(Task *parent);
    virtual void Update(float dt);
};
CHECK_SIZEOF(CameraEnd, 0x28);

class CameraStart : public Task {
  public:
    CameraStart(Task *parent);
    virtual void Update(float dt);
};
CHECK_SIZEOF(CameraStart, 0x28);

CameraStart::CameraStart(Task *parent) : Task(parent) {
    SetUpdateWhilePaused();
}

void CameraStart::Update(float dt) {
    fn_80271D84(UnkSingleton_8000DCC0::Instance(), lbl_8057D6A0.field_0x60.field_0x0);
}

CameraEnd::CameraEnd(Task *parent) : Task(parent) {
    SetUpdateWhilePaused();
}

void CameraEnd::Update(float dt) {}

RenderDiv::RenderDiv(Task *parent) : Task(parent) {
    SetUpdateWhilePaused();
}

/* Updates the active viewport and camera mode for single-screen (mode 0) or two-pass split-screen
 * (modes 1 and 2) rendering, calling fn_8004EC68 between the two passes; modes outside 0..2 are
 * ignored. */
void RenderDiv::Update(float dt) {
    UnkSingleton_8000DCC0 *singleton = UnkSingleton_8000DCC0::Instance();
    lbl_8057D6A0.field_0x60.field_0x10 = 0;
    if (lbl_8057D6A0.field_0x60.field_0x0 == 0) {
        lbl_8057D6A0.field_0x60.field_0xC = 0;
        fn_80271D28(singleton, 0);
        fn_80271BA8(singleton,
                    lbl_8057D6A0.field_0x60.field_0x4[lbl_8057D6A0.field_0x60.field_0x10]);
    } else if (lbl_8057D6A0.field_0x60.field_0x0 == 1) {
        lbl_8057D6A0.field_0x60.field_0xC = 1;
        fn_80271D28(singleton, 1);
        fn_80271BA8(singleton,
                    lbl_8057D6A0.field_0x60.field_0x4[lbl_8057D6A0.field_0x60.field_0x10]);
        fn_8004EC68(this, dt);
        lbl_8057D6A0.field_0x60.field_0xC = 2;
        lbl_8057D6A0.field_0x60.field_0x10++;
        fn_80271D28(singleton, 2);
        fn_80271BA8(singleton,
                    lbl_8057D6A0.field_0x60.field_0x4[lbl_8057D6A0.field_0x60.field_0x10]);
    } else if (lbl_8057D6A0.field_0x60.field_0x0 == 2) {
        lbl_8057D6A0.field_0x60.field_0xC = 3;
        fn_80271D28(singleton, 3);
        fn_80271BA8(singleton,
                    lbl_8057D6A0.field_0x60.field_0x4[lbl_8057D6A0.field_0x60.field_0x10]);
        fn_8004EC68(this, dt);
        lbl_8057D6A0.field_0x60.field_0xC = 4;
        lbl_8057D6A0.field_0x60.field_0x10++;
        fn_80271D28(singleton, 4);
        fn_80271BA8(singleton,
                    lbl_8057D6A0.field_0x60.field_0x4[lbl_8057D6A0.field_0x60.field_0x10]);
    }
}

RenderStatic::RenderStatic(Task *parent) : Task(parent) {
    SetUpdateWhilePaused();
}

void RenderStatic::Update(float dt) {
    UnkSingleton_8000DCC0 *singleton = UnkSingleton_8000DCC0::Instance();
    lbl_8057D6A0.field_0x60.field_0x10 = 0;
    lbl_8057D6A0.field_0x60.field_0xC = 0;
    fn_80271D28(singleton, 0);
    fn_80271BA8(singleton, lbl_8057D6A0.field_0x60.field_0x4[lbl_8057D6A0.field_0x60.field_0x10]);
}

/* Builds the four attach tasks and 23 render-level tasks under layer 5 of UnkTaskManager_8001C4F8,
 * plus the RenderStart, CameraMatrixChangeFor2D, CameraRender, CameraRenderClose and RenderStop
 * tasks. Dereferences each newly allocated attach and level task without a null check. */
UnkLayerManager_80046178::UnkLayerManager_80046178() {
    m_attach[0] = new CameraStart(UnkTaskManager_8001C4F8::Instance()->GetLayer(5));
    m_attach[0]->m_name = "RenderAttach_Start";

    m_attach[1] = new RenderDiv(UnkTaskManager_8001C4F8::Instance()->GetLayer(5));
    m_attach[1]->m_name = "RenderAttach_Div";

    m_attach[2] = new RenderStatic(UnkTaskManager_8001C4F8::Instance()->GetLayer(5));
    m_attach[2]->m_name = "RenderAttach_Static";

    m_attach[3] = new CameraEnd(UnkTaskManager_8001C4F8::Instance()->GetLayer(5));
    m_attach[3]->m_name = "RenderAttach_End";

    Task *staticAttach = m_attach[2];
    m_levels[22] = new Task(staticAttach);
    m_levels[22]->SetUpdateWhilePaused();
    m_levels[22]->m_name = s_renderLevels[22].name;

    for (int i = 0; i <= 18; i++) {
        m_levels[i] = new Task(m_attach[s_renderLevels[i].attachIndex]);
        m_levels[i]->SetUpdateWhilePaused();
        m_levels[i]->m_name = s_renderLevels[i].name;
    }

    new RenderStart(m_levels[0]);

    for (int i = 1; i < 18; i++) {
        switch (s_renderLevels[i].matrix2DMode) {
        case 0:
            break;
        case 1:
            new CameraMatrixChangeFor2D(m_levels[i], true);
            break;
        case 2:
            new CameraMatrixChangeFor2D(m_levels[i], false);
            break;
        }
        if (s_renderLevels[i].createCameraRender != 0) {
            new CameraRender(m_levels[i], s_renderLevels[i].cameraRenderFlags);
            new CameraRenderClose(m_levels[i + 1]);
        }
    }

    new RenderStop(m_levels[18]);

    for (int i = 19; i <= 21; i++) {
        Task *spriteLevel = m_levels[14];
        m_levels[i] = new Task(spriteLevel);
        m_levels[i]->SetUpdateWhilePaused();
        m_levels[i]->m_name = s_renderLevels[i].name;
    }
}

UnkLayerManager_80046178::~UnkLayerManager_80046178() {
    for (int i = 0; i < 23; i++) {
        m_levels[i] = 0;
    }
}

RenderStatic::~RenderStatic() {}
