#ifndef GAME_SYSTEM_RENDER_H
#define GAME_SYSTEM_RENDER_H

#include "Game/System/Callback.h"
#include "Game/Math/Geometry.h"
#include "Game/System/RenderLevel.h"
#include "Game/System/Singleton.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Render;

// RednerDrawArgs is the original spelling (from the RTTI name).
class RednerDrawArgs {
  public:
    /* 0x0 */ Render *render; /* name inferred */
    /* 0x4 */ float dt;       /* name inferred */
};
CHECK_SIZEOF(RednerDrawArgs, 0x8);

typedef boost::function1<void, RednerDrawArgs &> RenderDrawCallback;
CHECK_SIZEOF(RenderDrawCallback, 0xC);

class Task;

/* A draw layer. Its task stands under the task of a render level and calls, at every update, the
 * function and the callback that the user of the layer has set (class name from RTTI:
 * boost::detail::sp_counted_base_impl<Render *, boost::checked_deleter<Render>> at USA (GUPE8P)
 * 0x804ABD94; the member names are inferred). */
class Render {
  public:
    /* Leaves m_task unset: the only caller, CreateRenderWithFunction, sets it. */
    Render(Task *owner, void (*drawFunction)());
    /* Creates the layer's task under parent. */
    Render(Task *parent, Task *owner, void (*drawFunction)());
    /* Marks the layer's task finished. */
    ~Render();

    /* 0x00 */ Sonicteam::System::Geometry::Sphere m_sphere; /* not used */
    /* Called when the layer is drawn, before m_drawCallback. The functions that DebugDisp passes
     * read no arguments and return no value, so the signature is inferred. */
    /* 0x10 */ void (*m_drawFunction)();
    /* Called when the layer is drawn. */
    /* 0x14 */ CallbackSlot<void, RednerDrawArgs &> m_drawCallback;
    /* 0x20 */ Task *m_owner; /* set but not read */
    /* 0x24 */ Task *m_task;  /* the task that draws the layer, a RenderUnit */
};
CHECK_SIZEOF_GC(Render, 0x28);
CHECK_SIZEOF_PS2(Render, 0x40);

/* The tasks of the render levels and the four tasks that they stand under. The class has no RTTI;
 * its name is inferred from the names of the tasks, "RenderLevel_PreRender" and so on. Its
 * constructor and destructor are in RenderStatic.cpp. The member names are inferred. */
class RenderLevelManager : public Sonicteam::System::Singleton<RenderLevelManager> {
  public:
    RenderLevelManager();
    ~RenderLevelManager();

    /* The task of level (USA (GUPE8P) 0x8004616C, a copy that LandDispManager::CreateAll calls;
     * name inferred). */
    Task *GetLevel(RenderLevel level) {
        return m_levels[level];
    }

    /* 0x00 */ Task *m_levels[RenderLevel_Count];
    /* 0x5C */ Task *m_attach[RenderAttach_Count];
};
CHECK_SIZEOF(RenderLevelManager, 0x6C);

/* Creates a draw layer whose task stands under parent and is called name (names of the three
 * functions inferred). */
boost::shared_ptr<Render> CreateNamedRender(Task *parent, const char *name);
/* Creates a draw layer whose task stands under parent and keeps the name "RenderUnit". */
boost::shared_ptr<Render> CreateRender(Task *parent);
/* Creates a draw layer that calls drawFunction. The caller owns the layer
 * (SonicteamUSA::System::DebugDisp deletes its three). The type of owner is inferred from the only
 * caller, which passes itself. */
Render *CreateRenderWithFunction(Task *parent, Task *owner, void (*drawFunction)());

#endif
