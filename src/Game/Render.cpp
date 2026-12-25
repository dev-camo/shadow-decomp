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

Render::Render(Task *owner, void (*drawFunction)()) {
    m_owner = owner;
    m_drawFunction = drawFunction;
}

/* The game's linked copy of UnkSphere_80021C04::UnkSphere_80021C04() sits here at USA 0x8004E6CC
 * (kept here rather than inline in the header to avoid emitting extra weak copies in other
 * callers). */
UnkSphere_80021C04::UnkSphere_80021C04() {}

Render::Render(Task *parent, Task *owner, void (*drawFunction)()) {
    m_owner = owner;
    m_drawFunction = drawFunction;
    m_task = new RenderUnit(parent, this);
}

Render::~Render() {
    if (m_task != NULL) {
        m_task->Finish();
        m_task = NULL;
    }
}

RenderUnit::RenderUnit(Task *parent, Render *render) : Task(parent) {
    m_name = s_renderUnitName;
    SetUpdateWhilePaused();
    m_render = render;
}

RenderUnit::~RenderUnit() {}

void RenderUnit::Update(float dt) {
    if (m_render->m_drawFunction != NULL) {
        m_render->m_drawFunction();
    }
    if (!m_render->m_drawCallback.Empty()) {
        RednerDrawArgs args;
        args.render = m_render;
        args.dt = dt;
        m_render->m_drawCallback(args);
    }
}

Render *CreateRenderWithFunction(Task *parent, Task *owner, void (*drawFunction)()) {
    Render *render = new Render(owner, drawFunction);
    render->m_task = new RenderUnit(parent, render);
    return render;
}

boost::shared_ptr<Render> CreateRender(Task *parent) {
    boost::shared_ptr<Render> render = boost::shared_ptr<Render>(new Render(parent, NULL, NULL));
    return render;
}

boost::shared_ptr<Render> CreateNamedRender(Task *parent, const char *name) {
    boost::shared_ptr<Render> render = boost::shared_ptr<Render>(new Render(parent, NULL, NULL));
    render->m_task->m_name = name;
    return render;
}
