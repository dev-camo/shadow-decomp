#ifndef GAME_RENDER_H
#define GAME_RENDER_H

#include "Game/UnkSphere_80021C04.h"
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

/* Wrapper around RenderDrawCallback at Render::m_drawCallback (placeholder name after
 * its assignment operator at USA (GUPE8P) 0x80062CD0, which forwards to
 * boost::function1::operator= at 0x80062D00 and returns *this). */
class UnkRenderDrawCallback_80062CD0 {
  public:
    /* Both empty definitions are required to preserve the original object code in all 29
     * includers. */
    UnkRenderDrawCallback_80062CD0() {}
    ~UnkRenderDrawCallback_80062CD0() {}

    UnkRenderDrawCallback_80062CD0 &operator=(const RenderDrawCallback &cb) {
        m_callback = cb;
        return *this;
    }

    /* Defined inline in Game/Render.cpp, the only file that calls them. */
    inline bool Empty() const;
    inline void operator()(RednerDrawArgs &args);

    /* 0x0 */ RenderDrawCallback m_callback;
};
CHECK_SIZEOF(UnkRenderDrawCallback_80062CD0, 0xC);

class Task;

/* The 0x28-byte draw layer that fn_8004DFB0 creates (class name from RTTI:
 * boost::detail::sp_counted_base_impl<Render *, boost::checked_deleter<Render>> at USA (GUPE8P)
 * 0x804ABD94; only the members the gadgets use are mapped). Both constructors construct the
 * UnkSphere_80021C04 at 0x0 (0x8004E6CC), and the 3-argument constructor (0x8004E618) creates
 * the layer's task at 0x24 with the parent that fn_8004DFB0 receives; fn_8004DFB0 then stores
 * its name argument as that task's name. */
class Render {
  public:
    /* Leaves field_0x24 unset (the only caller, fn_8004E2D4, initializes it right after
     * construction before ~Render can read it). */
    Render(Task *owner, void (*callback)());
    Render(Task *parent, Task *owner, void (*callback)());
    /* Marks the layer's task finished and clears it, then destroys the draw callback (0x8004E4B0;
     * behaviour from its body). */
    ~Render();

    /* 0x00 */ UnkSphere_80021C04 field_0x0;
    /* Called by the layer task's update when set (0x8004E368-7C). The functions that fn_8004E2D4
     * installs here (0x802E1534-74: DrawLevel14, DrawTranslucent and DrawOpaque in DebugDisp.cpp)
     * read no arguments and return no value, so the signature is inferred. */
    /* 0x10 */ void (*field_0x10)();
    /* 0x14 */ UnkRenderDrawCallback_80062CD0 m_drawCallback; /* called when the layer is drawn */
    /* 0x20 */ Task *field_0x20;
    /* The layer's task; the layer's destructor marks it finished and clears the pointer
     * (0x8004E4CC-E8). */
    /* 0x24 */ Task *field_0x24;
};
CHECK_SIZEOF(Render, 0x28);

/* The 0x6C-byte manager that fn_80046178 returns (placeholder; a static object constructed in
 * RenderStatic.cpp, which creates 23 render-level tasks in m_levels and 4 attach tasks in
 * m_attach). Member names are inferred from the constructor and destructor loops. */
class UnkLayerManager_80046178 {
  public:
    UnkLayerManager_80046178();
    ~UnkLayerManager_80046178();

    /* Returns m_levels[index], a render-level task (name inferred). Defined out of line in
     * Game/LandManager.cpp (USA (GUPE8P) 0x8004616C), whose LandDispManager::CreateAll is its
     * only caller; that it is a member rather than a free function taking the manager is
     * inferred. */
    Task *GetLevel(int index);

    /* 0x00 */ Task *m_levels[23];
    /* 0x5C */ Task *m_attach[4];
};
CHECK_SIZEOF(UnkLayerManager_80046178, 0x6C);

/* The pointer fn_80046178 caches (placeholder name; defined with the data of an earlier file, USA
 * (GUPE8P) 0x805EDFC0). */
extern UnkLayerManager_80046178 *lbl_805EDFC0;

extern "C" {
/* Returns the layer manager, which CreateStatic<UnkLayerManager_80046178>::Create
 * (Game/Singleton.h) constructs on the first call (defined in Game/LandManager.cpp). */
UnkLayerManager_80046178 *fn_80046178(void);
boost::shared_ptr<Render> fn_8004DFB0(Task *parent, const char *name);
/* Creates a draw layer under parent as fn_8004DFB0 does, without giving its task a name
 * (behaviour inferred from its body). */
boost::shared_ptr<Render> fn_8004E24C(Task *parent);
/* Creates a draw layer whose task is a child of parent, with owner stored at 0x20 and callback at
 * 0x10, and returns it; the caller owns the layer (SonicteamUSA::System::DebugDisp deletes its
 * three). Behaviour from its body; the owner type is inferred from the only caller, which passes
 * itself. */
Render *fn_8004E2D4(Task *parent, Task *owner, void (*callback)());
}

#endif
