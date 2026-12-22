/* Game/EffectKage.cpp (file name from the RTTI string of its anonymous-namespace KageTask): the
 * task that draws queued shadows ("kage"), and the functions that queue them. Callers queue one
 * transform per shadow during a frame; the task's draw callback renders the shadow model once with
 * each transform, and its update empties the queue. A shadow transform places the model just
 * above the ground point, turns it to the ground's normal and flattens it (y scale 0).
 * Definitions are in reverse address order (the compiler emits functions last-defined first). */
#include "Game/EffectKage.h"
#include "Game/PlayerBase.h"
#include "Game/Render.h"
#include "Game/Task.h"
#include "Game/UnkManager_80078C88.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80015D68.h"
#include "Game/fn_8005AE20.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <list>
#include <rw/rpworld.h>
#include "layout_check.h"

namespace {

/* The UnkManager_80078C88 entry whose resource 8 is the shadow model (placeholder name). */
static const int kModelEntry = 0xC;

/* One queued shadow (placeholder name): the model's transform. The wrapper is inferred from two
 * out-of-line copies of the same body (copy the matrix, return this): USA (GUPE8P) 0x80357148,
 * which both queue functions call with their matrix, and 0x80357484, which the list's allocator
 * calls to copy an element; the bare matrix type would need neither. */
struct KageEntry {
    KageEntry(const Fn8040Matrix34 &matrix_);

    /* 0x00 */ Fn8040Matrix34 matrix;
};
CHECK_SIZEOF(KageEntry, 0x30);

/* The shadow task (class name from RTTI). It exists between fn_803566D4 and fn_803566B0, and s_task
 * points to it. Add and Draw are inferred names. */
class KageTask : public Task {
  public:
    KageTask();
    virtual ~KageTask();
    /* State 0: once the model's entry is loaded, takes the model and, if there is one, attaches
     * Draw to a new layer under level 6 and moves to state 1. Every update then empties the queue,
     * so a shadow is drawn only in the frame it was queued in. */
    virtual void Update(float dt);

    void Add(const KageEntry &shadow);
    /* Renders the model once per queued transform. Only attached once m_clump is set. */
    void Draw(RednerDrawArgs &args);

  private:
    /* 0x28 */ RpClump *m_clump;
    /* 0x2C */ boost::shared_ptr<Render> m_layer;
    /* 0x34 */ std::list<KageEntry> m_shadows;
    /* 0x40 */ int m_state; /* 0 = waiting for the model, 1 = drawing */
};
/* 0x48 with the tail padding of Task's 8-byte alignment (the constructor's allocation size). */
CHECK_SIZEOF(KageTask, 0x48);

KageTask *s_task;

KageEntry::KageEntry(const Fn8040Matrix34 &matrix_) : matrix(matrix_) {}

KageTask::KageTask() : Task(UnkTaskManager_8001C4F8::Instance()->GetLayer(6)) {
    m_name = "Kage";
    m_clump = 0;
    m_state = 0;
}

KageTask::~KageTask() {
    s_task = 0;
}

void KageTask::Update(float) {
    switch (m_state) {
    case 0:
        if (UnkManager_80078C88Singleton::Instance()->IsLoaded(kModelEntry)) {
            UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
            int key = UnkManager_80078C88Singleton::Instance()->GetResourceKey(kModelEntry);
            m_clump = static_cast<RpClump *>(resources->GetData(key, 8));
            if (m_clump) {
                m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(6));
                m_layer->m_drawCallback =
                    RenderDrawCallback(boost::bind(&KageTask::Draw, this, _1));
                m_state++;
            }
        }
        break;
    }
    m_shadows.clear();
}

void KageTask::Add(const KageEntry &shadow) {
    m_shadows.push_back(shadow);
}

void KageTask::Draw(RednerDrawArgs &) {
    RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);
    for (std::list<KageEntry>::iterator it = m_shadows.begin(); it != m_shadows.end(); it++) {
        frame->modelling = fn_800591F0(it->matrix);
        fn_8048722C(frame);
        fn_80456BC4(m_clump);
    }
}

} // namespace

void fn_803566D4(void) {
    if (!s_task) {
        s_task = new KageTask;
    }
}

/* Marks the task finished (bit 0 of m_flags) for its manager to destroy, and forgets it. */
void fn_803566B0(void) {
    if (s_task) {
        s_task->m_flags |= 1;
        s_task = 0;
    }
}

/* up must be a unit vector that is not parallel to direction: the forward axis is the normalised
 * (fn_8040CEE8) cross product of their cross product and up. The model is raised 0.02 m
 * (fn_8005AE20 converts metres) along up, turned to the frame of up and direction, and scaled by
 * size across and size * ratio along. */
void fn_80356544(const Fn8040Vector3 &position, const Fn8040Vector3 &up,
                 const Fn8040Vector3 &direction, float ratio, float size) {
    if (s_task) {
        Fn8040Matrix34 matrix = fn_8040B034(position + up * fn_8005AE20(0.02f));
        Fn8040Vector3 side(fn_8040CFB8(up, direction));
        Fn8040Vector3 forward(fn_8040CEE8(fn_8040CFB8(side, up)));
        UnkRotation3 rotation = fn_8040F364(forward, up);
        fn_8040B848(&matrix, rotation.y);
        fn_8040B884(&matrix, rotation.x);
        fn_8040B80C(&matrix, rotation.z);
        fn_8040B720(&matrix, size, 0.0f, size * ratio);
        s_task->Add(KageEntry(matrix));
    }
}

/* direction (the ground normal) must be a unit vector: its dot product with the y axis is used
 * as the cosine of the tilt angle. Within about 1.8 degrees of vertical the model is not
 * tilted. */
void fn_80356400(const Fn8040Vector3 &position, const Fn8040Vector3 &direction, float size) {
    if (s_task) {
        Fn8040Matrix34 matrix = fn_8040B034(position + direction * fn_8005AE20(0.02f));
        Fn8040Vector3 up(0.0f, 1.0f, 0.0f);
        float cosine = fn_8040CF90(up, direction);
        if (cosine < 0.9995f) {
            /* Assigned after a separate declaration: the original calls the vector's assignment
             * operator here, not its copy constructor. */
            Fn8040Vector3 axis;
            axis = fn_8040CFB8(up, direction);
            float angle = fn_80015D68(cosine);
            matrix *= fn_8040FD8C(fn_8040CEE8(axis), angle);
        }
        fn_8040B720(&matrix, size, 0.0f, size);
        s_task->Add(KageEntry(matrix));
    }
}

/* object must be non-null. */
void fn_803563D0(UnkPlayerRecord_800A2FC8 *object, float value) {
    if (object->field_0x24) {
        fn_80356400(object->field_0x0, object->field_0xC, value);
    }
}
