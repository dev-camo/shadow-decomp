/* The BAShield gadget (class name from RTTI; file name inferred from the class). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BAShield.h"
#include "Game/BASwitch.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"

static const char *s_modelFile = "BASHIELD.BIN";

namespace BAShield {

const char *BAShield::s_name = "BAShield";

BAShield::BAShield(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_type(0) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BA_SHIELD, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
    m_modelType = m_type;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(m_modelType, 0);
    m_model->EnableCollisionSetting(m_modelType, m_charInfo);
    CreateParticleCtrl();
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->PlayRefExternal(1);
    }
    UpdateModelMatrix();
}

BAShield::~BAShield() {}

void BAShield::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_RUN;
        break;
    case STATE_RUN:
        /* The original has its own copy of the flag and sound blocks in each branch. */
        if (m_type == 0) {
            if (BASwitch::IsSwitchOn(m_comId)) {
                if (!m_flags.Test(FLAG_OFF)) {
                    TurnOff();
                    m_flags.Set(FLAG_OFF);
                }
            } else {
                if (m_flags.Test(FLAG_OFF)) {
                    TurnOn();
                    m_flags.Reset(FLAG_OFF);
                }
                AudioManager::Instance()->Play(SE_Z9061_BASHIELD3_LP, &m_charInfo->m_position, this,
                                               SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
            }
        } else {
            if (BASwitch::IsSwitchOn(m_comId)) {
                if (m_flags.Test(FLAG_OFF)) {
                    TurnOn();
                    m_flags.Reset(FLAG_OFF);
                }
                AudioManager::Instance()->Play(SE_Z9061_BASHIELD3_LP, &m_charInfo->m_position, this,
                                               SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
            } else {
                if (!m_flags.Test(FLAG_OFF)) {
                    TurnOff();
                    m_flags.Set(FLAG_OFF);
                }
            }
        }
        break;
    case STATE_END:
        break;
    }
}

void BAShield::ResetFromOwner(SetAdapter *owner) {
    s32 previousType = m_type;

    CopyFromOwner(owner);
    UpdateModelMatrix();
    if (m_model.get() != 0) {
        if (previousType != m_type) {
            m_particleCtrl.reset();
            m_model->DisableAllCollisionSettings();
            m_model->DeleteAllModels();
            m_modelType = m_type;
            m_model->CreateModel(m_modelType, 0);
            m_model->EnableCollisionSetting(m_modelType, m_charInfo);
            CreateParticleCtrl();
            if (m_particleCtrl.get() != 0) {
                m_particleCtrl->PlayRefExternal(1);
            }
        }
        m_model->DrawDebug();
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(0.0f);
    }
}

void BAShield::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_type, sizeof(m_type));
    owner->GetComId(&m_comId);
    m_state = STATE_START;
    m_flags.Clear();
}

void BAShield::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void BAShield::TurnOff() {
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl.reset();
        CreateParticleCtrl();
        m_particleCtrl->Play(0);
    }
    if (m_model.get() != 0) {
        m_model->DisableCollision(m_modelType, -1);
    }
    AudioManager::Instance()->Play(SE_Z9060_BASHIELD2, &m_charInfo->m_position, 0,
                                   SE_OPTION_POSITION);
}

void BAShield::TurnOn() {
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl.reset();
        CreateParticleCtrl();
        m_particleCtrl->PlayRefExternal(1);
    }
    if (m_model.get() != 0) {
        m_model->EnableCollision(m_modelType, -1);
    }
    AudioManager::Instance()->Play(SE_Z9059_BASHIELD1, &m_charInfo->m_position, 0,
                                   SE_OPTION_POSITION);
}

void BAShield::CreateParticleCtrl() {
    if (m_model.get() != 0) {
        m_particleCtrl = CreateGadgetParticleCtrl();

        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }
}

void BAShield::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void BAShield::Finalize() {}

void BAShield::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new BAShield(parent, owner);
}

} // namespace BAShield

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "type", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

/* Descriptor for the "BA Shield" gadget type (name inferred). */
GadgetTypeInfo g_baShieldGadgetTypeInfo = {
    "BA Shield",
    BAShield::BAShield::Initialize,
    BAShield::BAShield::Finalize,
    BAShield::BAShield::Create,
    0,
    0,
    0x1901,
    1,
    0,
    10,
    s_paramInfo,
};
