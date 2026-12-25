/* BossRender (class name from RTTI): a task that BossCtrl's object creates for a boss, with its
 * object UnkBossRenderImpl_8017AB18 (placeholder name). File name inferred from the class. Method
 * and member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BossRender.h"
#include "Game/BossVarParam.h"
#include "Game/SetClumpWorld.h"
#include "Game/ToRwMatrix.h"
#include "Game/GameState.h"
#include "Game/ResourceManager.h"
#include "Game/MaterialParam.h"
#include "Game/ClumpUtility.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

/* The boss's clump. The constructor clones it from the boss resource when
 * ResourceManager::GetData finds one; only when the clone succeeds does it put the
 * clump in the world that GetWorldIndex selects, take the clump's frame, allocate the material
 * parameters and set the variables' field_0x38 to 1 (configuring the parameters only when that
 * allocation succeeded). It then always stores the clump and the parameters, null when their step
 * failed, in the variables' field_0x2C and m_materialParam. Update sets the frame's matrix from the
 * character info only while the variables have no motion (field_0x3C) and the clump has a frame,
 * and fades only while it has its parameters, through the variables' field_0x38: it takes the clump
 * out of its world when fading out takes the value below 0 (which it then sets to 0), and while
 * fading in it puts the clump back in the world that GetWorldIndex selects when it is in none
 * (behaviour inferred). The variables' m_materialParam only borrows the parameters: the destructor
 * clears field_0x2C when it destroys the clump (USA (GUPE8P) 0x8017A850) but deletes the parameters
 * (0x8017A860) without clearing the variables' pointer, which then still holds the freed
 * pointer. */
class UnkBossRenderImpl_8017AB18 {
  public:
    UnkBossRenderImpl_8017AB18(BossVarParam *param);
    /* Inline: checked_delete expands it (0x8017A800). */
    ~UnkBossRenderImpl_8017AB18() {
        if (m_clump != 0) {
            RpWorld *world = RpClumpGetWorld(m_clump);
            if (world != 0) {
                RpWorldRemoveClump(world, m_clump);
            }
            RpClumpDestroy(m_clump);
            m_clump = 0;
            m_frame = 0;
            m_param->field_0x2C = 0;
        }
        if (m_materialParam != 0) {
            delete m_materialParam;
        }
    }
    void Update(float arg);

    /* 0x0 */ RpClump *m_clump;
    /* 0x4 */ RwFrame *m_frame; /* the clump's frame */
    /* 0x8 */ MaterialParam *m_materialParam;
    /* 0xC */ BossVarParam *m_param;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the destructor destroys the clump (RpClumpDestroy) and deletes the parameters,
     * so a memberwise copy would release both twice. Declared and not defined. */
    UnkBossRenderImpl_8017AB18(const UnkBossRenderImpl_8017AB18 &);
    UnkBossRenderImpl_8017AB18 &operator=(const UnkBossRenderImpl_8017AB18 &);
};
CHECK_SIZEOF(UnkBossRenderImpl_8017AB18, 0x10);

/* The boss's resource is registered under key RESOURCE_BOSS (for example by HeavyDog0410's
 * descriptor hook). */
UnkBossRenderImpl_8017AB18::UnkBossRenderImpl_8017AB18(BossVarParam *param)
    : m_clump(0), m_frame(0), m_materialParam(0), m_param(param) {
    RpClump *source = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_BOSS, m_param->field_0x4->field_0x0));
    if (source != 0) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump != 0) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);

        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        m_materialParam = new MaterialParam;
        m_param->field_0x38 = 1.0f;
        if (m_materialParam != 0) {
            m_materialParam->lightNum = 8;
            m_materialParam->SetAlpha(m_param->field_0x38);
            SetClumpMaterialParam(m_clump, m_materialParam);
        }
    }
    m_param->field_0x2C = m_clump;
    m_param->m_materialParam = m_materialParam;
}

void UnkBossRenderImpl_8017AB18::Update(float arg) {
    if (m_param->field_0x3C == 0 && m_frame != 0) {
        Matrix34 matrix;

        matrix = lbl_805E0720;
        matrix.Translate(m_param->m_charInfo->m_position);
        matrix.RotateZ(m_param->m_charInfo->m_rotation.z);
        matrix.RotateY(m_param->m_charInfo->m_rotation.y);
        matrix.RotateX(m_param->m_charInfo->m_rotation.x);

        RwMatrix *modelling = &m_frame->modelling;
        ToRwMatrix(modelling, matrix);
        RwMatrixUpdate(modelling);
        RwFrameUpdateObjects(m_frame);
    }
    if (m_materialParam != 0) {
        if (m_param->field_0x1B != 0) {
            m_param->field_0x38 -= arg;
            if (m_param->field_0x38 < 0.0f) {
                m_param->field_0x38 = 0.0f;
                RpWorld *world = RpClumpGetWorld(m_clump);
                if (world != 0) {
                    RpWorldRemoveClump(world, m_clump);
                }
            }
        } else {
            m_param->field_0x38 += arg;
            if (m_param->field_0x38 > 1.0f) {
                m_param->field_0x38 = 1.0f;
            }
            if (RpClumpGetWorld(m_clump) == 0) {
                WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
                RpWorld *world = LandManager::Instance()->GetWorld(index);
                SetClumpWorld(world, m_clump);
            }
        }
        m_materialParam->SetAlpha(m_param->field_0x38);
    }
}

BossRender::BossRender(Task *parent, BossVarParam *param)
    : Task(parent), m_impl(new UnkBossRenderImpl_8017AB18(param)) {
    m_name = "Render";
}

BossRender::~BossRender() {}

void BossRender::Update(float dt) {
    m_impl->Update(g_gameState.frameTime.characterFrameTime);
}
