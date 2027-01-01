/* ElecBarrier (class name from RTTI; the gadget's descriptor is "ELEC_BARRIER"): a barrier of the
 * electric circuit area. It shows the part of BARRIER.BIN selected by its parameter "BarrierType"
 * and, once the state of its com id becomes 1, plays a sound, fades the colour of that part over a
 * second and finishes (behaviour inferred). File name inferred from the class. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Gadget/Cyber/ElecBarrier.h"
#include "Game/Math/ColorARGB.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/System/MaterialState.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"

using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The three colours of the fade (names inferred). */
static const ColorARGB s_fadeColorStart(0xFF, 0x4C, 0x47, 0x00);
static const ColorARGB s_fadeColorMiddle(0xFF, 0xFF, 0xFF, 0xFF);
static const ColorARGB s_fadeColorEnd(0xFF, 0x00, 0x00, 0x00);

const char *ElecBarrier::s_name = "ElecBarrier";

ElecBarrier::ElecBarrier(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_barrierType, sizeof(m_barrierType));
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_BARRIER, CharInfo::CATEGORY_GADGET, "ElecBarrier");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "BARRIER.BIN");
    m_modelType = m_barrierType;
    m_model->CreateModel(m_modelType, 0);
    m_model->EnableMaterialSetting(m_modelType);
    ReadOwner(m_owner);
    m_model->EnableCollisionSetting(m_modelType, m_charInfo);

    boost::weak_ptr<CharaColliBase> colli = m_model->GetCollision(m_modelType);

    if (!colli.expired()) {
        boost::shared_ptr<CharaColliBase> target = colli.lock();

        switch (m_modelType) {
        case 0:
        case 1:
            target->SetRangeFlags(0x30302, -1);
            break;
        case 2:
        default:
            target->SetRangeFlags(0x30301, -1);
            break;
        }
    }

    if (SwitchManager::Instance()->GetState(m_comId) == 1) {
        Finish();
        return;
    }

    m_state = STATE_WAITING;
    UpdateModelMatrix();
}

ElecBarrier::~ElecBarrier() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void ElecBarrier::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_WAITING:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_FADING;
            m_timer = 0.0f;
            AudioManager::Instance()->Play(SE_Z2066_BARRIER_OFF, 0, 0);
        }
        break;
    case STATE_FADING: {
        m_timer += dt;
        if (m_timer > 1.0f) {
            Deactivate();
            Finish();
            return;
        }

        MaterialState *material = m_model->GetMaterialState(m_modelType);

        if (material) {
            if (m_timer < 0.1f) {
                InterpolateMaterialColor(material, m_timer, 0.0f, 0.1f, s_fadeColorStart,
                                         s_fadeColorMiddle);
            } else {
                InterpolateMaterialColor(material, m_timer, 0.1f, 1.0f, s_fadeColorMiddle,
                                         s_fadeColorEnd);
            }
        }
        break;
    }
    }

    UpdateModelMatrix();
}

void ElecBarrier::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    m_state = STATE_WAITING;
    UpdateModelMatrix();
    if (m_model) {
        m_model->UpdateMotion();
        if (m_barrierType != m_modelType) {
            m_model->DisableAllCollisionSettings();
            m_model->DisableAllMaterialSettings();
            m_model->DeleteAllModels();
            m_modelType = m_barrierType;
            m_model->CreateModel(m_modelType, 0);
            m_model->EnableMaterialSetting(m_modelType);
            m_model->EnableCollisionSetting(m_modelType, m_charInfo);
            m_barrierType = m_modelType;
            owner->SetParams(&m_barrierType, sizeof(m_barrierType));
        }
        m_model->DrawDebug();
    }
}

void ElecBarrier::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    owner->GetParams(&m_barrierType, sizeof(m_barrierType));
}

void ElecBarrier::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }
}

void ElecBarrier::Initialize() {
    RequestResource("BARRIER.BIN", REQUEST_BIN);
}

void ElecBarrier::Finalize() {}

void ElecBarrier::Create(SetAdapter *owner) {
    new ElecBarrier(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "BarrierType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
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
