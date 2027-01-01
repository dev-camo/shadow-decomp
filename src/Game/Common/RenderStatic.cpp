#include "Game/Camera/CameraRender.h"
#include "Game/System/Task.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Common/TaskManager.h"
#include <dolphin/types.h>
#include "layout_check.h"

using SonicteamUSA::System::Camera::CameraScreenManager;

namespace ScreenMode = SonicteamUSA::System::Camera::ScreenMode;
namespace ScreenType = SonicteamUSA::System::Camera::ScreenType;

/* Which CameraMatrixChangeFor2D task a level begins with (names inferred from the names of these
 * tasks). An enumeration: the PS2 release (SLUS-21261) keeps it in one byte (0x7E8A3C). */
enum Matrix2DChange { MATRIX_2D_KEEP, MATRIX_2D_SET, MATRIX_2D_RESET };

/* How RenderLevelManager's constructor makes a level (the names of the record and its members are
 * inferred). */
struct RenderLevelInfo {
    /* 0x00 */ const char *name; /* of the level's task */
    /* Whether the level gets a CameraRender, which sets the render states of renderFlags. */
    /* 0x04 */ bool hasCameraRender;
    /* 0x08 */ u32 renderFlags; /* RenderStateFlag */
    /* 0x0C */ Matrix2DChange matrix2DChange;
    /* 0x10 */ RenderAttach attach;
};
CHECK_SIZEOF_GC(RenderLevelInfo, 0x14);

static const RenderLevelInfo s_renderLevels[RenderLevel_Count] = {
    {"RenderLevel_PreRender", false, 0, MATRIX_2D_KEEP, RenderAttach_Start},
    {"RenderLevel_OpeqWorld", false, 0, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_Opeq", true, RENDER_STATE_OPEQ, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_PunchWorld", false, 0, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_Punch", true, RENDER_STATE_PUNCH, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_TransWorld", false, 0, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_Trans", true, RENDER_STATE_TRANS, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_AddWorld", false, 0, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_Add", true, RENDER_STATE_ADD, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_GlareWorld", false, 0, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_Glare", true, RENDER_STATE_ADD, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_PostGlare", false, 0, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_Sprite3D", true, RENDER_STATE_OPEQ, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_Last", false, 0, MATRIX_2D_KEEP, RenderAttach_Div},
    {"RenderLevel_Sprite", true,
     RENDER_STATE_SPRITE | RENDER_STATE_NO_CULL | RENDER_STATE_LINEAR_FILTER, MATRIX_2D_SET,
     RenderAttach_Static},
    {"RenderLevel_OnFade", true,
     RENDER_STATE_SPRITE | RENDER_STATE_NO_CULL | RENDER_STATE_LINEAR_FILTER, MATRIX_2D_KEEP,
     RenderAttach_Static},
    {"RenderLevel_Gindows", true,
     RENDER_STATE_SPRITE | RENDER_STATE_NO_CULL | RENDER_STATE_LINEAR_FILTER, MATRIX_2D_KEEP,
     RenderAttach_Static},
    {"RenderLevel_SpriteLast", false, 0, MATRIX_2D_RESET, RenderAttach_Static},
    {"RenderLevel_PostRender", false, 0, MATRIX_2D_KEEP, RenderAttach_End},
    {"RenderLevel_SpriteBack", false, 0, MATRIX_2D_KEEP, RenderAttach_None},
    {"RenderLevel_SpriteMiddle", false, 0, MATRIX_2D_KEEP, RenderAttach_None},
    {"RenderLevel_SpriteFront", false, 0, MATRIX_2D_KEEP, RenderAttach_None},
    {"RenderLevel_PostEffect", false, 0, MATRIX_2D_KEEP, RenderAttach_None},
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
    CameraScreenManager::Instance()->SetScreenMode(g_gameState.splitScreen.screenMode);
}

CameraEnd::CameraEnd(Task *parent) : Task(parent) {
    SetUpdateWhilePaused();
}

void CameraEnd::Update(float dt) {}

RenderDiv::RenderDiv(Task *parent) : Task(parent) {
    SetUpdateWhilePaused();
}

/* Chooses the screen and the camera unit that the tasks below this one draw with. When the screen
 * is divided, it does so for the first user and updates those tasks itself. Then it does so for the
 * second user, for whom they are updated after this function (Task::UpdateDescendants). */
void RenderDiv::Update(float dt) {
    CameraScreenManager *screenManager = CameraScreenManager::Instance();
    g_gameState.splitScreen.userId = 0;
    if (g_gameState.splitScreen.screenMode == ScreenMode::Single) {
        g_gameState.splitScreen.screenType = ScreenType::Full;
        screenManager->SetCurrentScreen(ScreenType::Full);
        screenManager->SetView(
            g_gameState.splitScreen.cameraUnitIndices[g_gameState.splitScreen.userId]);
    } else if (g_gameState.splitScreen.screenMode == ScreenMode::LeftRight) {
        g_gameState.splitScreen.screenType = ScreenType::Left;
        screenManager->SetCurrentScreen(ScreenType::Left);
        screenManager->SetView(
            g_gameState.splitScreen.cameraUnitIndices[g_gameState.splitScreen.userId]);
        UpdateDescendants(dt);
        g_gameState.splitScreen.screenType = ScreenType::Right;
        g_gameState.splitScreen.userId++;
        screenManager->SetCurrentScreen(ScreenType::Right);
        screenManager->SetView(
            g_gameState.splitScreen.cameraUnitIndices[g_gameState.splitScreen.userId]);
    } else if (g_gameState.splitScreen.screenMode == ScreenMode::UpperLower) {
        g_gameState.splitScreen.screenType = ScreenType::Upper;
        screenManager->SetCurrentScreen(ScreenType::Upper);
        screenManager->SetView(
            g_gameState.splitScreen.cameraUnitIndices[g_gameState.splitScreen.userId]);
        UpdateDescendants(dt);
        g_gameState.splitScreen.screenType = ScreenType::Lower;
        g_gameState.splitScreen.userId++;
        screenManager->SetCurrentScreen(ScreenType::Lower);
        screenManager->SetView(
            g_gameState.splitScreen.cameraUnitIndices[g_gameState.splitScreen.userId]);
    }
}

RenderStatic::RenderStatic(Task *parent) : Task(parent) {
    SetUpdateWhilePaused();
}

void RenderStatic::Update(float dt) {
    CameraScreenManager *screenManager = CameraScreenManager::Instance();
    g_gameState.splitScreen.userId = 0;
    g_gameState.splitScreen.screenType = ScreenType::Full;
    screenManager->SetCurrentScreen(ScreenType::Full);
    screenManager->SetView(
        g_gameState.splitScreen.cameraUnitIndices[g_gameState.splitScreen.userId]);
}

/* Creates the attach tasks under the Render root, the levels' tasks under these, and the tasks that
 * begin and end the drawing of a frame and of a level. The attach and level tasks are used without
 * a null check. */
RenderLevelManager::RenderLevelManager() {
    m_attach[RenderAttach_Start] =
        new CameraStart(TaskManager::Instance()->GetTaskRoot(TaskRoot::Render));
    m_attach[RenderAttach_Start]->m_name = "RenderAttach_Start";

    m_attach[RenderAttach_Div] =
        new RenderDiv(TaskManager::Instance()->GetTaskRoot(TaskRoot::Render));
    m_attach[RenderAttach_Div]->m_name = "RenderAttach_Div";

    m_attach[RenderAttach_Static] =
        new RenderStatic(TaskManager::Instance()->GetTaskRoot(TaskRoot::Render));
    m_attach[RenderAttach_Static]->m_name = "RenderAttach_Static";

    m_attach[RenderAttach_End] =
        new CameraEnd(TaskManager::Instance()->GetTaskRoot(TaskRoot::Render));
    m_attach[RenderAttach_End]->m_name = "RenderAttach_End";

    Task *staticAttach = m_attach[RenderAttach_Static];
    m_levels[RenderLevel_PostEffect] = new Task(staticAttach);
    m_levels[RenderLevel_PostEffect]->SetUpdateWhilePaused();
    m_levels[RenderLevel_PostEffect]->m_name = s_renderLevels[RenderLevel_PostEffect].name;

    for (int i = 0; i <= RenderLevel_PostRender; i++) {
        m_levels[i] = new Task(m_attach[s_renderLevels[i].attach]);
        m_levels[i]->SetUpdateWhilePaused();
        m_levels[i]->m_name = s_renderLevels[i].name;
    }

    new RenderStart(m_levels[RenderLevel_PreRender]);

    for (int i = RenderLevel_OpeqWorld; i < RenderLevel_PostRender; i++) {
        switch (s_renderLevels[i].matrix2DChange) {
        case MATRIX_2D_KEEP:
            break;
        case MATRIX_2D_SET:
            new CameraMatrixChangeFor2D(m_levels[i], true);
            break;
        case MATRIX_2D_RESET:
            new CameraMatrixChangeFor2D(m_levels[i], false);
            break;
        }
        if (s_renderLevels[i].hasCameraRender) {
            new CameraRender(m_levels[i], s_renderLevels[i].renderFlags);
            new CameraRenderClose(m_levels[i + 1]);
        }
    }

    new RenderStop(m_levels[RenderLevel_PostRender]);

    for (int i = RenderLevel_SpriteBack; i <= RenderLevel_SpriteFront; i++) {
        Task *spriteLevel = m_levels[RenderLevel_Sprite];
        m_levels[i] = new Task(spriteLevel);
        m_levels[i]->SetUpdateWhilePaused();
        m_levels[i]->m_name = s_renderLevels[i].name;
    }
}

RenderLevelManager::~RenderLevelManager() {
    for (int i = 0; i < RenderLevel_Count; i++) {
        m_levels[i] = 0;
    }
}

RenderStatic::~RenderStatic() {}
