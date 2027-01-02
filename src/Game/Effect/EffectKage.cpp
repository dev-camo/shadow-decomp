/* EffectKage.cpp (file name from the RTTI string of its anonymous-namespace KageTask): the
 * task that draws queued shadows ("kage"), and the functions that queue them. Callers queue one
 * transform per shadow during a frame; the task's draw callback renders the shadow model once with
 * each transform, and its update empties the queue. A shadow transform places the model just
 * above the ground point, turns it to the ground's normal and flattens it (y scale 0).
 * Definitions are in reverse address order (the compiler emits functions last-defined first). */
#include "Game/Effect/EffectKage.h"
#include "Game/Common/CharacterFile.h"
#include "Game/Player/GroundRecord.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/PlayerBase.h"
#include "Game/System/Render.h"
#include "Game/System/Task.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/Player/PlayerResourceManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Math/SafeAcos.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <list>
#include <rw/rpworld.h>
#include "layout_check.h"

namespace {

/* The character whose archive has the model of the shadows (name inferred). */
static const CharacterResourceManager::Kind kModelEntry = CharacterResourceManager::KIND_SHADOW;

/* One queued shadow (placeholder name): the model's transform. The wrapper is inferred from two
 * out-of-line copies of the same body (copy the matrix, return this): USA (GUPE8P) 0x80357148,
 * which both queue functions call with their matrix, and 0x80357484, which the list's allocator
 * calls to copy an element; the bare matrix type would need neither. */
struct KageEntry {
    KageEntry(const Matrix34 &matrix_);

    /* 0x00 */ Matrix34 matrix;
};
CHECK_SIZEOF_GC(KageEntry, 0x30);

/* The shadow task (class name from RTTI). s_task points to the active instance between
 * CreateShadowTask and FinishShadowTask (or ~KageTask); FinishShadowTask marks the task finished
 * and clears s_task, while the task object itself stays alive until the task tree deletes it on
 * an unpaused update. Add and Draw are inferred names. */
class KageTask : public Task {
  public:
    KageTask();
    virtual ~KageTask();
    /* State 0: once the model's entry is loaded, takes the model and, if there is one, attaches
     * Draw to a new layer in RenderLevel_Trans and moves to state 1. Every update then empties the
     * queue, so a shadow is drawn only in the frame it was queued in. */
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

KageEntry::KageEntry(const Matrix34 &matrix_) : matrix(matrix_) {}

KageTask::KageTask() : Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::Manager)) {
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
        if (CharacterResourceManagerSingleton::Instance()->IsLoaded(kModelEntry)) {
            ResourceManager *resources = ResourceManager::Instance();
            int key = CharacterResourceManagerSingleton::Instance()->GetResourceKey(kModelEntry);
            m_clump = static_cast<RpClump *>(resources->GetData(key, ShadowFile::SDW_ALL_DFF));
            if (m_clump) {
                m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Trans));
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
    RwMatrix *matrix = &frame->modelling;
    for (std::list<KageEntry>::iterator it = m_shadows.begin(); it != m_shadows.end(); it++) {
        *matrix = ToRwMatrix(it->matrix);
        RwFrameUpdateObjects(frame);
        RpClumpRender(m_clump);
    }
}

} // namespace

void CreateShadowTask() {
    if (!s_task) {
        s_task = new KageTask;
    }
}

/* Finishes the task and forgets it. */
void FinishShadowTask() {
    if (s_task) {
        s_task->Finish();
        s_task = 0;
    }
}

/* up must be a unit vector that is not parallel to direction: the forward axis is the normalised
 * (Vector3::Normalized) cross product of their cross product and up. The model is raised 0.02
 * metres along up, turned to the frame of up and direction, and scaled by size across and
 * size * ratio along. */
void AddShadow(const Vector3 &position, const Vector3 &up, const Vector3 &direction, float ratio,
               float size) {
    if (s_task) {
        Matrix34 matrix = Matrix34::Translation(position + up * MetersToUnits(0.02f));
        Vector3 side(Cross(up, direction));
        Vector3 forward(Cross(side, up).Normalized());
        Angle3 rotation = ForwardUpToRotationZXY(forward, up);
        matrix.RotateY(rotation.y);
        matrix.RotateX(rotation.x);
        matrix.RotateZ(rotation.z);
        matrix.Scale(size, 0.0f, size * ratio);
        s_task->Add(KageEntry(matrix));
    }
}

/* normal (the ground normal) must be a unit vector: its dot product with the y axis is used
 * as the cosine of the tilt angle. Within about 1.8 degrees of vertical the model is not
 * tilted. */
void AddShadow(const Vector3 &position, const Vector3 &normal, float size) {
    if (s_task) {
        Matrix34 matrix = Matrix34::Translation(position + normal * MetersToUnits(0.02f));
        Vector3 up(0.0f, 1.0f, 0.0f);
        float cosine = Dot(up, normal);
        if (cosine < 0.9995f) {
            /* Assigned after a separate declaration: the original calls the vector's assignment
             * operator here, not its copy constructor. */
            Vector3 axis;
            axis = Cross(up, normal);
            float angle = SafeAcos(cosine);
            matrix *= AxisAngleToMatrix(axis.Normalized(), angle);
        }
        matrix.Scale(size, 0.0f, size);
        s_task->Add(KageEntry(matrix));
    }
}

/* ground must be non-null. */
void AddShadow(GroundRecord *ground, float size) {
    if (ground->isFound) {
        AddShadow(ground->position, ground->normal, size);
    }
}
