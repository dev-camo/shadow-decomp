/* Effect::PJS::EffectTask and its 17 render/resource tasks (file name inferred from EffectTask). */
/* Matching workaround: inline_max_size(24) keeps EffectDrawGlobalLensFlareAnotherTask's inline
 * constructor out of line at USA (GUPE8P) 0x801D2638 (right after
 * EffectDrawGlobalLensFlareTask::Update) while still inlining
 * boost::scoped_ptr<Impl>::scoped_ptr(Impl *) into EffectTask::EffectTask. Measured alternatives
 * (USA): default limit expands EffectDrawGlobalLensFlareAnotherTask's constructor into Update;
 * -inline off,deferred leaves scoped_ptr's constructor out of line; -inline auto,deferred,level=1
 * inlines 25/59 functions differently. A tooling constraint, not a claim about the original source;
 * revisit if another compiler setting reproduces both without the pragma. */
#pragma inline_max_size(24)
#include "Game/EffectTask.h"
#include "Game/EffectManagerPJS.h"
#include "Game/EffectSystem.h"
#include "Game/EffectKage.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_8032BAE0.h"
#include "Game/fn_8042A444.h"
#include "Game/fn_80430A54.h"
#include "Game/UnkTaskManager_8001C4F8.h"

namespace Effect {
namespace PJS {

static RW3::UnkEffectManagerRW3Data50Item s_lensFlareItems[] = {
    {"ef_lensf", 128, 128, 1.0f, {0.0f, 0.5f}, {0.0f, 0.5f}, {0xFF, 0xFF, 0xFF, 0xFF}, 0},
    {"ef_lensf", 128, 128, 0.6f, {0.5f, 1.0f}, {0.0f, 0.5f}, {0xFF, 0xFF, 0xFF, 0x80}, 0},
    {"ef_lensf", 64, 64, 0.4f, {0.0f, 0.25f}, {0.5f, 0.75f}, {0xFF, 0xFF, 0xFF, 0x80}, 0},
    {"ef_lensf", 64, 64, 0.2f, {0.25f, 0.5f}, {0.5f, 0.75f}, {0xFF, 0xFF, 0xFF, 0x80}, 0},
    {"ef_lensf", 64, 64, -0.2f, {0.25f, 0.5f}, {0.5f, 0.75f}, {0xFF, 0xFF, 0xFF, 0x80}, 0},
    {"ef_lensf", 64, 64, -0.4f, {0.0f, 0.25f}, {0.75f, 1.0f}, {0xFF, 0xFF, 0xFF, 0x80}, 0},
    {"ef_lensf", 128, 128, -0.6f, {0.5f, 1.0f}, {0.5f, 1.0f}, {0xFF, 0xFF, 0xFF, 0x80}, 0},
};

class EffectDrawFullScreenShimmerSubTask : public Task {
  public:
    EffectDrawFullScreenShimmerSubTask();
    virtual ~EffectDrawFullScreenShimmerSubTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->fn_80437018(dt);
    }
};
CHECK_SIZEOF(EffectDrawFullScreenShimmerSubTask, 0x28);

class EffectDrawFullScreenShimmerTask : public Task {
  public:
    EffectDrawFullScreenShimmerTask(Task *parent);
    virtual ~EffectDrawFullScreenShimmerTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->fn_80436FEC();
    }

    /* 0x28 */ EffectDrawFullScreenShimmerSubTask *m_subTask;
};
CHECK_SIZEOF(EffectDrawFullScreenShimmerTask, 0x30);

class EffectPreGlareTask : public Task {
  public:
    EffectPreGlareTask();
    virtual ~EffectPreGlareTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->fn_80430918();
    }
};
CHECK_SIZEOF(EffectPreGlareTask, 0x28);

class EffectPostGlareTask : public Task {
  public:
    EffectPostGlareTask();
    virtual ~EffectPostGlareTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->fn_804308EC();
    }
};
CHECK_SIZEOF(EffectPostGlareTask, 0x28);

class EffectSaveScreenTask : public Task {
  public:
    EffectSaveScreenTask();
    virtual ~EffectSaveScreenTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->fn_8042E0F0();
    }
};
CHECK_SIZEOF(EffectSaveScreenTask, 0x28);

class EffectDrawBlurTask : public Task {
  public:
    EffectDrawBlurTask();
    virtual ~EffectDrawBlurTask() {
        if (m_saveScreenTask != 0) {
            m_saveScreenTask->Finish();
        }
    }
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->fn_8042E11C();
    }

    /* 0x28 */ EffectSaveScreenTask *m_saveScreenTask;
};
CHECK_SIZEOF(EffectDrawBlurTask, 0x30);

class EffectDrawScreenColorTask : public Task {
  public:
    EffectDrawScreenColorTask();
    virtual ~EffectDrawScreenColorTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->fn_80438948();
    }
};
CHECK_SIZEOF(EffectDrawScreenColorTask, 0x28);

class EffectDrawGlobalLensFlareAnotherTask;

class EffectDrawGlobalLensFlareTask : public Task {
  public:
    EffectDrawGlobalLensFlareTask();
    virtual ~EffectDrawGlobalLensFlareTask() {
        if (m_resource != 0) {
            UnkResourceManager_800122D4::Instance()->Remove(m_resourceKey);
        }
        if (m_anotherTask != 0) {
            m_anotherTask->Finish();
        }
    }
    virtual void Update(float dt);

    /* 0x28 */ int m_resourceKey;
    /* 0x2C */ ResourceOneFile *m_resource;
    /* 0x30 */ RwTexDictionary *m_txd;
    /* 0x34 */ Task *m_anotherTask;
};
CHECK_SIZEOF(EffectDrawGlobalLensFlareTask, 0x38);

class EffectDrawGlobalLensFlareAnotherTask : public Task {
  public:
    EffectDrawGlobalLensFlareAnotherTask()
        : Task(UnkLayerManager_80046178::Instance()->GetLevel(9)) {
        m_name = "DrawGlobalLensFlare(another)";
        SetUpdateWhilePaused();
    }
    virtual ~EffectDrawGlobalLensFlareAnotherTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->fn_80432220(0);
    }
};
CHECK_SIZEOF(EffectDrawGlobalLensFlareAnotherTask, 0x28);

inline void EffectDrawGlobalLensFlareTask::Update(float dt) {
    if (m_txd == 0) {
        if (UnkResourceManager_800122D4::Instance()->GetLoadState(m_resourceKey) != 3) {
            return;
        }
        /* Original precondition: assumes m_resource is non-null once the resource status is 3. */
        m_txd = static_cast<RwTexDictionary *>(m_resource->UnkSlot5("LENSFLARE.TXD"));
        EffectManagerPJS::Instance()->fn_80432148(m_txd, s_lensFlareItems, 7);
        m_anotherTask = new EffectDrawGlobalLensFlareAnotherTask();
    }
    EffectManagerPJS::Instance()->fn_8043224C();
    EffectManagerPJS::Instance()->fn_80432220(1);
}

class EffectDrawOpaqTask : public Task {
  public:
    EffectDrawOpaqTask();
    virtual ~EffectDrawOpaqTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawOpaq();
    }
};
CHECK_SIZEOF(EffectDrawOpaqTask, 0x28);

class EffectDrawPunchTask : public Task {
  public:
    EffectDrawPunchTask();
    virtual ~EffectDrawPunchTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawPunch();
    }
};
CHECK_SIZEOF(EffectDrawPunchTask, 0x28);

class EffectDrawTransTask : public Task {
  public:
    EffectDrawTransTask();
    virtual ~EffectDrawTransTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawTrans();
    }
};
CHECK_SIZEOF(EffectDrawTransTask, 0x28);

class EffectDrawAddTask : public Task {
  public:
    EffectDrawAddTask();
    virtual ~EffectDrawAddTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawAdd();
    }
};
CHECK_SIZEOF(EffectDrawAddTask, 0x28);

class EffectDrawSubTask : public Task {
  public:
    EffectDrawSubTask();
    virtual ~EffectDrawSubTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawSub();
    }
};
CHECK_SIZEOF(EffectDrawSubTask, 0x28);

class EffectDrawGlareTask : public Task {
  public:
    EffectDrawGlareTask();
    virtual ~EffectDrawGlareTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawGlare();
    }
};
CHECK_SIZEOF(EffectDrawGlareTask, 0x28);

class EffectDrawShimmerTask : public Task {
  public:
    EffectDrawShimmerTask();
    virtual ~EffectDrawShimmerTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawShimmer();
    }
};
CHECK_SIZEOF(EffectDrawShimmerTask, 0x28);

class EffectDeleteResourceTask : public Task {
  public:
    EffectDeleteResourceTask();
    virtual ~EffectDeleteResourceTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->fn_804323F8();
    }
};
CHECK_SIZEOF(EffectDeleteResourceTask, 0x28);

/* Private implementation of EffectTask (0x34 bytes from the native new allocation in
 * EffectTask::EffectTask). */
class EffectTask::Impl {
  public:
    Impl(Task *parent, u32 poolSize);
    ~Impl();

    /* 0x00 */ EffectDrawOpaqTask *m_opaqTask;
    /* 0x04 */ EffectDrawPunchTask *m_punchTask;
    /* 0x08 */ EffectDrawTransTask *m_transTask;
    /* 0x0C */ EffectDrawAddTask *m_addTask;
    /* 0x10 */ EffectDrawSubTask *m_subTask;
    /* 0x14 */ EffectDrawGlareTask *m_glareTask;
    /* 0x18 */ EffectDrawShimmerTask *m_shimmerTask;
    /* 0x1C */ EffectPreGlareTask *m_preGlareTask;
    /* 0x20 */ EffectPostGlareTask *m_postGlareTask;
    /* 0x24 */ EffectDrawBlurTask *m_blurTask;
    /* 0x28 */ EffectDrawScreenColorTask *m_screenColorTask;
    /* 0x2C */ EffectDrawGlobalLensFlareTask *m_lensFlareTask;
    /* 0x30 */ EffectDeleteResourceTask *m_deleteResourceTask;
};

EffectTask::EffectTask(Task *parent, u32 poolSize)
    : Task(parent), m_impl(new Impl(parent, poolSize)) {
    m_name = "EffectManageTask";
}

EffectTask::~EffectTask() {}

/* Original precondition: assumes lbl_8057D6A0.field_0x50 is non-zero. */
void EffectTask::Update(float dt) {
    s32 step = lbl_8057D6A0.field_0xC.field_0x0;
    if (step > lbl_8057D6A0.field_0xC.field_0x28) {
        step = lbl_8057D6A0.field_0xC.field_0x28;
    }
    float scale = 60.0f / static_cast<float>(lbl_8057D6A0.field_0x50);
    EffectManagerPJS::Instance()->Update(scale * static_cast<float>(step));
}

EffectDrawFullScreenShimmerSubTask::EffectDrawFullScreenShimmerSubTask()
    : Task(UnkTaskManager_8001C4F8::Instance()->GetLayer(16)) {
    m_name = "FullScreenShimmerDrawSub";
}

EffectDrawFullScreenShimmerTask::EffectDrawFullScreenShimmerTask(Task *parent) : Task(parent) {
    m_name = "FullScreenShimmerDraw";
    SetUpdateWhilePaused();
    m_subTask = new EffectDrawFullScreenShimmerSubTask();
}

extern "C" EffectDrawFullScreenShimmerTask *fn_801D1E64(Task *parent) {
    return new EffectDrawFullScreenShimmerTask(parent);
}

EffectPreGlareTask::EffectPreGlareTask() : Task(UnkLayerManager_80046178::Instance()->GetLevel(9)) {
    m_name = "PreGlare";
    SetUpdateWhilePaused();
}

EffectPostGlareTask::EffectPostGlareTask()
    : Task(UnkLayerManager_80046178::Instance()->GetLevel(11)) {
    m_name = "PostGlare";
    SetUpdateWhilePaused();
}

EffectSaveScreenTask::EffectSaveScreenTask()
    : Task(UnkLayerManager_80046178::Instance()->GetLevel(22)) {
    m_name = "SaveScreen";
    SetUpdateWhilePaused();
}

EffectDrawBlurTask::EffectDrawBlurTask()
    : Task(UnkLayerManager_80046178::Instance()->GetLevel(11)) {
    m_name = "DrawBlur";
    SetUpdateWhilePaused();
    m_saveScreenTask = new EffectSaveScreenTask();
}

EffectDrawScreenColorTask::EffectDrawScreenColorTask()
    : Task(UnkLayerManager_80046178::Instance()->GetLevel(22)) {
    m_name = "DrawScreenColor";
    SetUpdateWhilePaused();
}

EffectDrawGlobalLensFlareTask::EffectDrawGlobalLensFlareTask()
    : Task(UnkLayerManager_80046178::Instance()->GetLevel(9)) {
    m_name = "DrawGlobalLensFlare";
    SetUpdateWhilePaused();
    m_txd = 0;
    m_resource = new ResourceOneFile("common/LensFlare.one", false);
    m_resourceKey = UnkResourceManager_800122D4::Instance()->Register(m_resource);
}

EffectDrawOpaqTask::EffectDrawOpaqTask() : Task(UnkLayerManager_80046178::Instance()->GetLevel(2)) {
    m_name = "EffectDrawOpaq";
    SetUpdateWhilePaused();
}

EffectDrawPunchTask::EffectDrawPunchTask()
    : Task(UnkLayerManager_80046178::Instance()->GetLevel(4)) {
    m_name = "EffectDrawPunch";
    SetUpdateWhilePaused();
}

EffectDrawTransTask::EffectDrawTransTask()
    : Task(UnkLayerManager_80046178::Instance()->GetLevel(6)) {
    m_name = "EffectDrawTrans";
    SetUpdateWhilePaused();
}

EffectDrawAddTask::EffectDrawAddTask() : Task(UnkLayerManager_80046178::Instance()->GetLevel(8)) {
    m_name = "EffectDrawAdd";
    SetUpdateWhilePaused();
}

EffectDrawSubTask::EffectDrawSubTask() : Task(UnkLayerManager_80046178::Instance()->GetLevel(8)) {
    m_name = "EffectDrawSub";
    SetUpdateWhilePaused();
}

EffectDrawGlareTask::EffectDrawGlareTask()
    : Task(UnkLayerManager_80046178::Instance()->GetLevel(9)) {
    m_name = "EffectDrawGlare";
    SetUpdateWhilePaused();
}

EffectDrawShimmerTask::EffectDrawShimmerTask()
    : Task(UnkLayerManager_80046178::Instance()->GetLevel(11)) {
    m_name = "EffectDrawShimmer";
    SetUpdateWhilePaused();
}

EffectDeleteResourceTask::EffectDeleteResourceTask()
    : Task(UnkLayerManager_80046178::Instance()->GetLevel(0)) {
    m_name = "EffectDeleteResourceTask";
    SetUpdateWhilePaused();
}

EffectTask::Impl::Impl(Task *parent, u32 poolSize) {
    void *buffer = fn_80049B90(poolSize, 1);
    g_unk805F0B88 = buffer;
    fn_8042A5D0()->Init(buffer, poolSize);
    EffectManagerPJS::Instance()->fn_804325E8();
    EffectManagerPJS::Instance()->fn_80430A08(0);
    EffectManagerPJS::Instance()->fn_8042E1BC(0);
    EffectManagerPJS::Instance()->fn_804389F0(0);
    EffectManagerPJS::Instance()->fn_804322E0(0);
    EffectManagerPJS::Instance()->fn_80437088(0);
    m_preGlareTask = new EffectPreGlareTask();
    m_postGlareTask = new EffectPostGlareTask();
    m_blurTask = new EffectDrawBlurTask();
    m_screenColorTask = new EffectDrawScreenColorTask();
    m_lensFlareTask = new EffectDrawGlobalLensFlareTask();
    m_opaqTask = new EffectDrawOpaqTask();
    m_punchTask = new EffectDrawPunchTask();
    m_transTask = new EffectDrawTransTask();
    m_addTask = new EffectDrawAddTask();
    m_subTask = new EffectDrawSubTask();
    m_glareTask = new EffectDrawGlareTask();
    m_shimmerTask = new EffectDrawShimmerTask();
    m_deleteResourceTask = new EffectDeleteResourceTask();
    fn_803566D4();
}

/* Matching workaround: auto_inline around this destructor. The original keeps
 * boost::checked_delete<EffectTask::Impl> out of line (USA (GUPE8P) 0x801D20D4, called by
 * scoped_ptr's destructor at 0x801D2088); measured without the pragma under GC/2.7 -inline noauto,
 * checked_delete<Impl> is expanded into scoped_ptr's destructor and not emitted out of line. Same
 * checked_delete-chain pattern as Game/TGiHPGaugeBoss.cpp and Game/PlayerEffect.cpp. A tooling
 * constraint, not a claim about the original source; revisit if another compiler build or global
 * inline setting reproduces this without the pragma. */
/* Original precondition: assumes all 13 task pointers allocated by Impl::Impl are non-null. */
#pragma auto_inline on
EffectTask::Impl::~Impl() {
    fn_803566B0();
    m_opaqTask->Finish();
    m_punchTask->Finish();
    m_transTask->Finish();
    m_addTask->Finish();
    m_subTask->Finish();
    m_glareTask->Finish();
    m_shimmerTask->Finish();
    m_preGlareTask->Finish();
    m_postGlareTask->Finish();
    m_blurTask->Finish();
    m_screenColorTask->Finish();
    m_lensFlareTask->Finish();
    m_deleteResourceTask->Finish();
    EffectManagerPJS::Instance()->Clear();
    EffectManagerPJS::Instance()->fn_8043237C();
    EffectManagerPJS::Instance()->fn_80430944();
    EffectManagerPJS::Instance()->fn_8042E148();
    EffectManagerPJS::Instance()->fn_80438974();
    EffectManagerPJS::Instance()->fn_80432278();
    EffectManagerPJS::Instance()->fn_80437044();
    EffectManagerPJS::Instance()->fn_80432578();
    fn_80049B34(fn_8042A5D0()->Finish());
}
#pragma auto_inline reset

} // namespace PJS
} // namespace Effect
