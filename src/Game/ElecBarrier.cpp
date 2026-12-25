/* ElecBarrier (class name from RTTI; the gadget's descriptor is "ELEC_BARRIER"): a barrier of the
 * electric circuit area. It shows the part of BARRIER.BIN selected by its parameter "BarrierType"
 * and, once the state of its com id becomes 1, plays a sound, fades the colour of that part over a
 * second and finishes (behaviour inferred). File name inferred from the class. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/ElecBarrier.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkModelAtomicState.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"

using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The three colours of the fade (names inferred). */
static UnkDebugColor_802E0E84 s_fadeColorStart(0xFF, 0x4C, 0x47, 0x00);
static UnkDebugColor_802E0E84 s_fadeColorMiddle(0xFF, 0xFF, 0xFF, 0xFF);
static UnkDebugColor_802E0E84 s_fadeColorEnd(0xFF, 0x00, 0x00, 0x00);

const char *ElecBarrier::s_name = "ElecBarrier";

ElecBarrier::ElecBarrier(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_barrierType, sizeof(m_barrierType));
    m_charInfo = fn_8015CB88(0x56, 4, "ElecBarrier");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "BARRIER.BIN");
    m_modelType = m_barrierType;
    m_model->CreateModel(m_modelType, 0);
    m_model->EnableMaterialSetting(m_modelType);
    ReadOwner(m_owner);
    m_model->EnableCollisionSetting(m_modelType, m_charInfo);

    boost::weak_ptr<CharaColliBase> probe = m_model->fn_80161614(m_modelType);

    if (!probe.expired()) {
        boost::shared_ptr<CharaColliBase> target = probe.lock();

        switch (m_modelType) {
        case 0:
        case 1:
            target->UnkSlot20(0x30302, -1);
            break;
        case 2:
        default:
            target->UnkSlot20(0x30301, -1);
            break;
        }
    }

    if (fn_8016904C(UnkManager_800CB69C::Instance(), m_comId) == 1) {
        Finish();
        return;
    }

    m_state = 0;
    UpdateModelMatrix();
}

ElecBarrier::~ElecBarrier() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void ElecBarrier::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->fn_80162FB0(dt);
    }

    switch (m_state) {
    case 0:
        if (fn_8016904C(UnkManager_800CB69C::Instance(), m_comId) == 1) {
            m_state = 1;
            m_timer = 0.0f;
            AudioManager::Instance()->Play(0x7242, 0, 0);
        }
        break;
    case 1: {
        m_timer += dt;
        if (m_timer > 1.0f) {
            Deactivate();
            Finish();
            return;
        }

        UnkModelAtomicState *state = m_model->fn_80162298(m_modelType);

        if (state != 0) {
            if (m_timer < 0.1f) {
                fn_80154C6C(state, m_timer, 0.0f, 0.1f, s_fadeColorStart, s_fadeColorMiddle);
            } else {
                fn_80154C6C(state, m_timer, 0.1f, 1.0f, s_fadeColorMiddle, s_fadeColorEnd);
            }
        }
        break;
    }
    }

    UpdateModelMatrix();
}

void ElecBarrier::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    m_state = 0;
    UpdateModelMatrix();
    if (m_model != 0) {
        m_model->fn_80162EF4();
        if (m_barrierType != m_modelType) {
            m_model->fn_80161880();
            m_model->fn_8016232C();
            m_model->fn_80162804();
            m_modelType = m_barrierType;
            m_model->CreateModel(m_modelType, 0);
            m_model->EnableMaterialSetting(m_modelType);
            m_model->EnableCollisionSetting(m_modelType, m_charInfo);
            m_barrierType = m_modelType;
            owner->SetParams(&m_barrierType, sizeof(m_barrierType));
        }
        m_model->fn_8016108C();
    }
}

void ElecBarrier::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    owner->GetParams(&m_barrierType, sizeof(m_barrierType));
}

void ElecBarrier::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;

        matrix = lbl_805E0720;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->fn_801633DC(&matrix);
    }
}

void ElecBarrier::Initialize() {
    RequestResource("BARRIER.BIN", REQUEST_BIN);
}

void ElecBarrier::Finalize() {}

void ElecBarrier::Create(SetAdapter *owner) {
    new ElecBarrier(TaskManager::Instance()->GetTaskRoot(11), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {1, "BarrierType", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {0},
};

GadgetTypeInfo g_elecBarrierGadgetTypeInfo = {
    "ELEC_BARRIER",
    ElecBarrier::Initialize,
    ElecBarrier::Finalize,
    ElecBarrier::Create,
    0,
    0,
    0x7D8,
    1,
    0,
    10,
    s_paramInfo,
};
