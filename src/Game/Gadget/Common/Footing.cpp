/* The FOOTING gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/Common/Footing.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/weak_ptr.hpp"

const char *Footing::s_name = "Footing";

Footing::Footing(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_modelParam, sizeof(m_modelParam));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CONTAINER, CharInfo::CATEGORY_GADGET);
    m_modelIndex = m_modelParam;

    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "FOOTING.BIN");
    m_model->CreateModel(m_modelIndex, 0);
    m_model->EnableCollisionSetting(m_modelIndex, boost::weak_ptr<CharInfo>(m_charInfo));

    ReadOwner(m_owner);
    UpdateModelMatrix();
}

Footing::~Footing() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void Footing::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
}

void Footing::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        if (m_modelParam != m_modelIndex) {
            int count = m_model->GetModelCount();

            m_modelIndex = m_modelParam;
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

            m_modelParam = m_modelIndex;
            owner->SetParams(&m_modelParam, sizeof(m_modelParam));
        }

        m_model->DrawDebug();
    }
}

void Footing::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_modelParam, sizeof(m_modelParam));
}

void Footing::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void Footing::Initialize() {
    RequestResource("FOOTING.BIN", REQUEST_BIN);
}

void Footing::Finalize() {}

void Footing::Create(SetAdapter *owner) {
    new Footing(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_footingGadgetTypeInfo = {
    "FOOTING", Footing::Initialize, Footing::Finalize, Footing::Create, 0, 0, 0x1130, 1, 0,
    10,        s_paramInfo,
};
