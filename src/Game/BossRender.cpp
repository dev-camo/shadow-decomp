/* BossRender (class name from RTTI): a task that BossCtrl's object creates for a boss, with its
 * object UnkBossRenderImpl_8017AB18 (placeholder name). File name inferred from the class. Method
 * and member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BossRender.h"
#include "Game/BossVarParam.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_80027D5C.h"
#include "Game/fn_80038198.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

/* The boss's clump. The constructor clones it from the boss resource when
 * UnkResourceManager_800122D4::GetData finds one; only when the clone succeeds does it put the
 * clump in the world that fn_80169350 selects, take the clump's frame, allocate the material
 * parameters and set the variables' field_0x38 to 1 (configuring the parameters only when that
 * allocation succeeded). It then always stores the clump and the parameters, null when their step
 * failed, in the variables' field_0x2C and field_0x30. Update sets the frame's matrix from the
 * character info only while the variables have no motion (field_0x3C) and the clump has a frame,
 * and fades only while it has its parameters, through the variables' field_0x38: it takes the clump
 * out of its world when fading out takes the value below 0 (which it then sets to 0), and while
 * fading in it puts the clump back in the world that fn_80169350 selects when it is in none
 * (behaviour inferred). The variables' field_0x30 only borrows the parameters: the destructor
 * clears field_0x2C when it destroys the clump (USA (GUPE8P) 0x8017A850) but deletes the parameters
 * (0x8017A860) without clearing field_0x30, which then still holds the freed pointer. */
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
        if (m_parameters != 0) {
            delete m_parameters;
        }
    }
    void Update(float arg);

    /* 0x0 */ RpClump *m_clump;
    /* 0x4 */ RwFrame *m_frame; /* the clump's frame */
    /* 0x8 */ Unk801A35ACParameters *m_parameters;
    /* 0xC */ BossVarParam *m_param;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the destructor destroys the clump (RpClumpDestroy) and deletes the parameters,
     * so a memberwise copy would release both twice. Declared and not defined. */
    UnkBossRenderImpl_8017AB18(const UnkBossRenderImpl_8017AB18 &);
    UnkBossRenderImpl_8017AB18 &operator=(const UnkBossRenderImpl_8017AB18 &);
};
CHECK_SIZEOF(UnkBossRenderImpl_8017AB18, 0x10);

/* The boss's resource is registered under key 0x16 (for example by HeavyDog0410's descriptor
 * hook). */
UnkBossRenderImpl_8017AB18::UnkBossRenderImpl_8017AB18(BossVarParam *param)
    : m_clump(0), m_frame(0), m_parameters(0), m_param(param) {
    RpClump *source = static_cast<RpClump *>(UnkResourceManager_800122D4::Instance()->GetData(
        RESOURCE_BOSS, m_param->field_0x4->field_0x0));
    if (source != 0) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump != 0) {
        int index = fn_80169350(fn_80169364(m_clump));
        RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);

        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        m_parameters = new Unk801A35ACParameters;
        m_param->field_0x38 = 1.0f;
        if (m_parameters != 0) {
            m_parameters->field_0x24 = 8;
            m_parameters->SetAlpha(m_param->field_0x38);
            fn_80038198(m_clump, m_parameters);
        }
    }
    m_param->field_0x2C = m_clump;
    m_param->field_0x30 = m_parameters;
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
        modelling->right.x = matrix.values[0][0];
        modelling->right.y = matrix.values[1][0];
        modelling->right.z = matrix.values[2][0];
        modelling->up.x = matrix.values[0][1];
        modelling->up.y = matrix.values[1][1];
        modelling->up.z = matrix.values[2][1];
        modelling->at.x = matrix.values[0][2];
        modelling->at.y = matrix.values[1][2];
        modelling->at.z = matrix.values[2][2];
        modelling->pos.x = matrix.values[0][3];
        modelling->pos.y = matrix.values[1][3];
        modelling->pos.z = matrix.values[2][3];
        modelling->pad3 = 0;
        modelling->pad2 = 0;
        modelling->pad1 = 0;
        modelling->flags = 0;
        RwMatrixUpdate(modelling);
        RwFrameUpdateObjects(m_frame);
    }
    if (m_parameters != 0) {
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
                int index = fn_80169350(fn_80169364(m_clump));
                RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
                SetClumpWorld(world, m_clump);
            }
        }
        m_parameters->SetAlpha(m_param->field_0x38);
    }
}

BossRender::BossRender(Task *parent, BossVarParam *param)
    : Task(parent), m_impl(new UnkBossRenderImpl_8017AB18(param)) {
    m_name = "Render";
}

BossRender::~BossRender() {}

void BossRender::Update(float dt) {
    m_impl->Update(lbl_8057D6A0.field_0xC.field_0x14);
}
