/* The Magma gadget (class described in Magma.h; the gadget's descriptor is "MAGMA"). File
 * name inferred from the namespace. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Gadget/Base/Magma.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;

namespace Magma {

const char *SetMagma::s_name = "SetMagma";

SetMagma::SetMagma(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_MAGMA, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_modelEntry = m_params.model;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "MAGMA.BIN");
    m_model->CreateModel(m_modelEntry, 0);
    m_model->EnableCollisionSetting(m_modelEntry, m_charInfo);
    UpdateModelMatrix();
}

SetMagma::~SetMagma() {}

void SetMagma::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAIT;
        if (m_model) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl) {
            m_particleCtrl->PlayRefExternal(-1);
        }
        break;

    case STATE_WAIT:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_MOVE;
        }
        break;

    case STATE_MOVE:
        if (UpdateMove(dt)) {
            m_state = STATE_END;
        }
        UpdateModelMatrix();
        break;

    case STATE_END:
        break;
    }
}

void SetMagma::ResetFromOwner(SetAdapter *owner) {
    s32 previousModel = m_params.model;

    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model && previousModel != m_params.model) {
        m_particleCtrl.reset();
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();

        m_modelEntry = m_params.model;
        m_model->CreateModel(m_modelEntry, 0);
        m_model->EnableCollisionSetting(m_modelEntry, m_charInfo);
    }

    Vector3 start = m_charInfo->m_position;

    Vector3 end(0.0f, m_params.y, 0.0f);
    end += start;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);
}

void SetMagma::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_startPosition = m_charInfo->m_position;
    m_state = STATE_START;
}

void SetMagma::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
}

bool SetMagma::UpdateMove(float dt) {
    if (m_params.y < 0.0f) {
        float end = m_startPosition.y + m_params.y;

        m_charInfo->m_position.y -= m_params.speed * dt;
        if (m_charInfo->m_position.y < end) {
            m_charInfo->m_position.y = end;
            return true;
        }
    } else {
        float end = m_startPosition.y + m_params.y;

        m_charInfo->m_position.y += m_params.speed * dt;
        if (m_charInfo->m_position.y > end) {
            m_charInfo->m_position.y = end;
            return true;
        }
    }
    return false;
}

} // namespace Magma

void Magma::SetMagma::Initialize() {
    RequestResource("MAGMA.BIN", REQUEST_BIN);
}

void Magma::SetMagma::Finalize() {}

void Magma::SetMagma::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetMagma(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 9, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "speed", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_magmaGadgetTypeInfo = {
    "MAGMA",
    Magma::SetMagma::Initialize,
    Magma::SetMagma::Finalize,
    Magma::SetMagma::Create,
    0,
    0,
    0x1839,
    1,
    0,
    10,
    s_paramInfo,
};
