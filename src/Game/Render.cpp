/* Render layer and its RenderUnit task (class names from RTTI at USA (GUPE8P) 0x804ABD88 and
 * 0x804ABD94; USA .text 0x8004DFB0..0x8004E85C). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Render.h"
#include "Game/Task.h"

static const char *s_renderUnitName = "RenderUnit";

inline bool UnkRenderDrawCallback_80062CD0::Empty() const {
    return m_callback.empty();
}

inline void UnkRenderDrawCallback_80062CD0::operator()(RednerDrawArgs &args) {
    if (!m_callback.empty()) {
        m_callback(args);
    }
}

/* Task that drives a Render layer every frame (class name from RTTI). */
class RenderUnit : public Task {
  public:
    RenderUnit(Task *parent, Render *render);
    virtual ~RenderUnit();
    virtual void Update(float dt);

    /* 0x28 */ Render *m_render;
    /* 0x2C */ u32 field_0x2C;
};
CHECK_SIZEOF(RenderUnit, 0x30);

Render::Render(Task *owner, void (*callback)()) {
    field_0x20 = owner;
    field_0x10 = callback;
}

/* The game's linked copy of UnkSphere_80021C04::UnkSphere_80021C04() sits here at USA 0x8004E6CC
 * (kept here rather than inline in the header to avoid emitting extra weak copies in other
 * callers). */
UnkSphere_80021C04::UnkSphere_80021C04() {}

Render::Render(Task *parent, Task *owner, void (*callback)()) {
    field_0x20 = owner;
    field_0x10 = callback;
    field_0x24 = new RenderUnit(parent, this);
}

/* Matching workaround: auto_inline on prevents boost::checked_delete<Render> (USA 0x8004E1F4)
 * from being inlined into boost::checked_deleter<Render>::operator() (USA 0x8004E1D0), keeping
 * the original out-of-line call chain into ~Render (USA 0x8004E4B0). Revisit if a cleaner inline
 * trigger is found. */
#pragma auto_inline on
Render::~Render() {
    if (field_0x24 != 0) {
        field_0x24->Finish();
        field_0x24 = 0;
    }
}
#pragma auto_inline reset

RenderUnit::RenderUnit(Task *parent, Render *render) : Task(parent) {
    m_name = s_renderUnitName;
    SetUpdateWhilePaused();
    m_render = render;
}

RenderUnit::~RenderUnit() {}

void RenderUnit::Update(float dt) {
    if (m_render->field_0x10 != 0) {
        m_render->field_0x10();
    }
    if (!m_render->m_drawCallback.Empty()) {
        RednerDrawArgs args;
        args.render = m_render;
        args.dt = dt;
        m_render->m_drawCallback(args);
    }
}

extern "C" Render *fn_8004E2D4(Task *parent, Task *owner, void (*callback)()) {
    Render *render = new Render(owner, callback);
    render->field_0x24 = new RenderUnit(parent, render);
    return render;
}

extern "C" boost::shared_ptr<Render> fn_8004E24C(Task *parent) {
    boost::shared_ptr<Render> render = boost::shared_ptr<Render>(new Render(parent, 0, 0));
    return render;
}

extern "C" boost::shared_ptr<Render> fn_8004DFB0(Task *parent, const char *name) {
    boost::shared_ptr<Render> render = boost::shared_ptr<Render>(new Render(parent, 0, 0));
    render->field_0x24->m_name = name;
    return render;
}
