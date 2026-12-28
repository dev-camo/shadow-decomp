/* The DamageBlock gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/DamageBlock.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/weak_ptr.hpp"

const char *DamageBlock::s_name = "DamageBlock";

DamageBlock::DamageBlock(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_kind, sizeof(m_kind));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_DAMAGE_BLOCK, CharInfo::CATEGORY_GADGET);
    m_modelIndex = m_kind;

    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "DAMAGEBLOCK.BIN");
    m_model->CreateModel(m_modelIndex, 0);
    m_model->EnableCollisionSetting(m_modelIndex, boost::weak_ptr<CharInfo>(m_charInfo));

    ReadOwner(m_owner);
    UpdateModelMatrix();
}

DamageBlock::~DamageBlock() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void DamageBlock::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->Update(dt);
    }
}

void DamageBlock::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);

    if (m_model != 0) {
        if (m_kind != m_modelIndex) {
            int count = m_model->GetModelCount();

            m_modelIndex = m_kind;
            if (m_modelIndex < 0) {
                m_modelIndex = 0;
            }
            if (m_modelIndex > count - 1) {
                m_modelIndex = count - 1;
            }

            m_model->DisableAllCollisionSettings();
            m_model->DeleteAllModels();
            m_model->CreateModel(m_modelIndex, 0);
            m_model->EnableCollisionSetting(m_modelIndex, boost::weak_ptr<CharInfo>(m_charInfo));

            m_kind = m_modelIndex;
            owner->SetParams(&m_kind, sizeof(m_kind));
        }

        UpdateModelMatrix();
        m_model->DrawDebug();
    }
}

void DamageBlock::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_kind, sizeof(m_kind));
}

void DamageBlock::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void DamageBlock::Initialize() {
    RequestResource("DAMAGEBLOCK.BIN", REQUEST_BIN);
}

void DamageBlock::Finalize() {}

void DamageBlock::Create(SetAdapter *owner) {
    new DamageBlock(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "kind", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_damageBlockGadgetTypeInfo = {
    "DAMAGE BLOCK",
    DamageBlock::Initialize,
    DamageBlock::Finalize,
    DamageBlock::Create,
    0,
    0,
    0x1134,
    1,
    0,
    10,
    s_paramInfo,
};
