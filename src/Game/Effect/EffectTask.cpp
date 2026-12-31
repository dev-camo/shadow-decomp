/* Effect::PJS::EffectTask and its 17 render/resource tasks (file name inferred from EffectTask).
 * The task classes are in the original's order: the PS2 release (SLUS-21261) has the texts of their
 * inline constructors from the last class (0x808110) to the first (0x8082A0). */
#include "Game/Effect/EffectTask.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Effect/EffectSystem.h"
#include "Game/Effect/EffectKage.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/System/AllocateMemory.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/System/DiscError.h"
#include "Game/Effect/EffectGlobalLensFlareRW3.h"
#include "Game/Common/TaskManager.h"

namespace Effect {
namespace PJS {

static RW3::GlobalLensFlareItem s_lensFlareItems[] = {
    {"ef_lensf", 128, 128, 1.0f, {0.0f, 0.5f}, {0.0f, 0.5f}, {0xFF, 0xFF, 0xFF, 0xFF}, false},
    {"ef_lensf", 128, 128, 0.6f, {0.5f, 1.0f}, {0.0f, 0.5f}, {0xFF, 0xFF, 0xFF, 0x80}, false},
    {"ef_lensf", 64, 64, 0.4f, {0.0f, 0.25f}, {0.5f, 0.75f}, {0xFF, 0xFF, 0xFF, 0x80}, false},
    {"ef_lensf", 64, 64, 0.2f, {0.25f, 0.5f}, {0.5f, 0.75f}, {0xFF, 0xFF, 0xFF, 0x80}, false},
    {"ef_lensf", 64, 64, -0.2f, {0.25f, 0.5f}, {0.5f, 0.75f}, {0xFF, 0xFF, 0xFF, 0x80}, false},
    {"ef_lensf", 64, 64, -0.4f, {0.0f, 0.25f}, {0.75f, 1.0f}, {0xFF, 0xFF, 0xFF, 0x80}, false},
    {"ef_lensf", 128, 128, -0.6f, {0.5f, 1.0f}, {0.5f, 1.0f}, {0xFF, 0xFF, 0xFF, 0x80}, false},
};

class EffectDrawOpaqTask : public Task {
  public:
    EffectDrawOpaqTask() : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq)) {
        m_name = "EffectDrawOpaq";
        SetUpdateWhilePaused();
    }
    virtual ~EffectDrawOpaqTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawOpaq();
    }
};
CHECK_SIZEOF(EffectDrawOpaqTask, 0x28);

class EffectDrawPunchTask : public Task {
  public:
    EffectDrawPunchTask() : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_Punch)) {
        m_name = "EffectDrawPunch";
        SetUpdateWhilePaused();
    }
    virtual ~EffectDrawPunchTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawPunch();
    }
};
CHECK_SIZEOF(EffectDrawPunchTask, 0x28);

class EffectDrawTransTask : public Task {
  public:
    EffectDrawTransTask() : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_Trans)) {
        m_name = "EffectDrawTrans";
        SetUpdateWhilePaused();
    }
    virtual ~EffectDrawTransTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawTrans();
    }
};
CHECK_SIZEOF(EffectDrawTransTask, 0x28);

class EffectDrawAddTask : public Task {
  public:
    EffectDrawAddTask() : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_Add)) {
        m_name = "EffectDrawAdd";
        SetUpdateWhilePaused();
    }
    virtual ~EffectDrawAddTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawAdd();
    }
};
CHECK_SIZEOF(EffectDrawAddTask, 0x28);

class EffectDrawSubTask : public Task {
  public:
    EffectDrawSubTask() : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_Add)) {
        m_name = "EffectDrawSub";
        SetUpdateWhilePaused();
    }
    virtual ~EffectDrawSubTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawSub();
    }
};
CHECK_SIZEOF(EffectDrawSubTask, 0x28);

class EffectDrawGlareTask : public Task {
  public:
    EffectDrawGlareTask() : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_GlareWorld)) {
        m_name = "EffectDrawGlare";
        SetUpdateWhilePaused();
    }
    virtual ~EffectDrawGlareTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawGlare();
    }
};
CHECK_SIZEOF(EffectDrawGlareTask, 0x28);

class EffectDrawShimmerTask : public Task {
  public:
    EffectDrawShimmerTask()
        : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_PostGlare)) {
        m_name = "EffectDrawShimmer";
        SetUpdateWhilePaused();
    }
    virtual ~EffectDrawShimmerTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawShimmer();
    }
};
CHECK_SIZEOF(EffectDrawShimmerTask, 0x28);

class EffectPreGlareTask : public Task {
  public:
    EffectPreGlareTask() : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_GlareWorld)) {
        m_name = "PreGlare";
        SetUpdateWhilePaused();
    }
    virtual ~EffectPreGlareTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->PreGlare();
    }
};
CHECK_SIZEOF(EffectPreGlareTask, 0x28);

class EffectPostGlareTask : public Task {
  public:
    EffectPostGlareTask() : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_PostGlare)) {
        m_name = "PostGlare";
        SetUpdateWhilePaused();
    }
    virtual ~EffectPostGlareTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->PostGlare();
    }
};
CHECK_SIZEOF(EffectPostGlareTask, 0x28);

class EffectSaveScreenTask : public Task {
  public:
    EffectSaveScreenTask()
        : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_PostEffect)) {
        m_name = "SaveScreen";
        SetUpdateWhilePaused();
    }
    virtual ~EffectSaveScreenTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->SaveScreen();
    }
};
CHECK_SIZEOF(EffectSaveScreenTask, 0x28);

class EffectDrawBlurTask : public Task {
  public:
    EffectDrawBlurTask() : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_PostGlare)) {
        m_name = "DrawBlur";
        SetUpdateWhilePaused();
        m_saveScreenTask = new EffectSaveScreenTask();
    }
    virtual ~EffectDrawBlurTask() {
        if (m_saveScreenTask) {
            m_saveScreenTask->Finish();
        }
    }
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawBlur();
    }

    /* 0x28 */ EffectSaveScreenTask *m_saveScreenTask;
};
CHECK_SIZEOF(EffectDrawBlurTask, 0x30);

class EffectDrawScreenColorTask : public Task {
  public:
    EffectDrawScreenColorTask()
        : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_PostEffect)) {
        m_name = "DrawScreenColor";
        SetUpdateWhilePaused();
    }
    virtual ~EffectDrawScreenColorTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawScreenColor();
    }
};
CHECK_SIZEOF(EffectDrawScreenColorTask, 0x28);

class EffectDrawGlobalLensFlareAnotherTask : public Task {
  public:
    EffectDrawGlobalLensFlareAnotherTask()
        : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_GlareWorld)) {
        m_name = "DrawGlobalLensFlare(another)";
        SetUpdateWhilePaused();
    }
    virtual ~EffectDrawGlobalLensFlareAnotherTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawGlobalLensFlare(false);
    }
};
CHECK_SIZEOF(EffectDrawGlobalLensFlareAnotherTask, 0x28);

class EffectDrawGlobalLensFlareTask : public Task {
  public:
    EffectDrawGlobalLensFlareTask()
        : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_GlareWorld)) {
        m_name = "DrawGlobalLensFlare";
        SetUpdateWhilePaused();
        m_txd = 0;
        m_resource = new ResourceOneFile("common/LensFlare.one", false);
        m_resourceKey = ResourceManager::Instance()->Register(m_resource);
    }
    virtual ~EffectDrawGlobalLensFlareTask() {
        if (m_resource) {
            ResourceManager::Instance()->Remove(m_resourceKey);
        }
        if (m_anotherTask) {
            m_anotherTask->Finish();
        }
    }
    virtual void Update(float dt) {
        if (!m_txd) {
            if (ResourceManager::Instance()->GetLoadState(m_resourceKey) !=
                Resource::LOAD_FINISHED) {
                return;
            }
            /* Original precondition: assumes m_resource is non-null once the resource status is
             * 3. */
            m_txd = static_cast<RwTexDictionary *>(m_resource->GetData("LENSFLARE.TXD"));
            EffectManagerPJS::Instance()->SetGlobalLensFlareItems(m_txd, s_lensFlareItems, 7);
            m_anotherTask = new EffectDrawGlobalLensFlareAnotherTask();
        }
        EffectManagerPJS::Instance()->UpdateGlobalLensFlare();
        EffectManagerPJS::Instance()->DrawGlobalLensFlare(true);
    }

    /* 0x28 */ int m_resourceKey;
    /* 0x2C */ ResourceOneFile *m_resource;
    /* 0x30 */ RwTexDictionary *m_txd;
    /* 0x34 */ Task *m_anotherTask;
};
CHECK_SIZEOF(EffectDrawGlobalLensFlareTask, 0x38);

class EffectDrawFullScreenShimmerSubTask : public Task {
  public:
    EffectDrawFullScreenShimmerSubTask()
        : Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::Particle)) {
        m_name = "FullScreenShimmerDrawSub";
    }
    virtual ~EffectDrawFullScreenShimmerSubTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->UpdateFullScreenShimmer(dt);
    }
};
CHECK_SIZEOF(EffectDrawFullScreenShimmerSubTask, 0x28);

class EffectDrawFullScreenShimmerTask : public Task {
  public:
    EffectDrawFullScreenShimmerTask(Task *parent) : Task(parent) {
        m_name = "FullScreenShimmerDraw";
        SetUpdateWhilePaused();
        m_subTask = new EffectDrawFullScreenShimmerSubTask();
    }
    virtual ~EffectDrawFullScreenShimmerTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->DrawFullScreenShimmer();
    }

    /* 0x28 */ EffectDrawFullScreenShimmerSubTask *m_subTask;
};
CHECK_SIZEOF(EffectDrawFullScreenShimmerTask, 0x30);

class EffectDeleteResourceTask : public Task {
  public:
    EffectDeleteResourceTask()
        : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_PreRender)) {
        m_name = "EffectDeleteResourceTask";
        SetUpdateWhilePaused();
    }
    virtual ~EffectDeleteResourceTask() {}
    virtual void Update(float dt) {
        EffectManagerPJS::Instance()->UpdatePTankCache();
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

/* Original precondition: assumes g_gameState.refreshRate is non-zero. */
void EffectTask::Update(float dt) {
    s32 step = g_gameState.frameTime.frameCount;
    if (step > g_gameState.frameTime.maxFrameCount) {
        step = g_gameState.frameTime.maxFrameCount;
    }
    float scale = 60.0f / static_cast<float>(g_gameState.refreshRate);
    EffectManagerPJS::Instance()->Update(scale * static_cast<float>(step));
}

EffectDrawFullScreenShimmerTask *CreateEffectDrawFullScreenShimmerTask(Task *parent) {
    return new EffectDrawFullScreenShimmerTask(parent);
}

EffectTask::Impl::Impl(Task *parent, u32 poolSize) {
    void *buffer = AllocateMemory(poolSize, HEAP_EVENT);
    g_effectPoolBuffer = buffer;
    System::EffectSystem::GetInstance()->Init(buffer, poolSize);
    EffectManagerPJS::Instance()->CreateScreenRasters();
    EffectManagerPJS::Instance()->CreateGlare(0);
    EffectManagerPJS::Instance()->CreateBlur(0);
    EffectManagerPJS::Instance()->CreateScreenColor(0);
    EffectManagerPJS::Instance()->CreateGlobalLensFlare(0);
    EffectManagerPJS::Instance()->CreateFullScreenShimmer(0);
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
    CreateShadowTask();
}

/* Original precondition: assumes all 13 task pointers allocated by Impl::Impl are non-null. */
EffectTask::Impl::~Impl() {
    FinishShadowTask();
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
    EffectManagerPJS::Instance()->ClearPTankCache();
    EffectManagerPJS::Instance()->DestroyGlare();
    EffectManagerPJS::Instance()->DestroyBlur();
    EffectManagerPJS::Instance()->DestroyScreenColor();
    EffectManagerPJS::Instance()->DestroyGlobalLensFlare();
    EffectManagerPJS::Instance()->DestroyFullScreenShimmer();
    EffectManagerPJS::Instance()->DestroyScreenRasters();
    FreeMemory(System::EffectSystem::GetInstance()->Finish());
}

} // namespace PJS
} // namespace Effect
