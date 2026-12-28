/* The SetParticle gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/SetParticle.h"
#include "Game/GadgetStageData.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/TaskManager.h"

using Effect::System::EffectElement;

const char *SetParticle::s_name = "SetParticle";

SetParticle::SetParticle(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SET_PARTICLE);
    /* The original passes the stored owner (m_owner), not the parameter. */
    CopyFromOwner(m_owner);

    Vector3 direction(0.0f, 1.0f, 0.0f);

    m_effect = PlayStageEffect(&m_charInfo->m_position, &direction, m_params.number);

    if (!m_effect.expired()) {
        /* Here and below a named local tested with get(), not an if-declaration: that form
         * converts to bool before lock()'s temporary is destroyed and keeps the result in a
         * saved register across that call, which the original does not do. */
        boost::shared_ptr<EffectElement> effect(m_effect.lock());

        if (effect.get() != 0) {
            effect->SetMatrixSource(&m_matrix);
        }
    }
}

SetParticle::~SetParticle() {
    if (!m_effect.expired()) {
        boost::shared_ptr<EffectElement> effect(m_effect.lock());

        if (effect.get() != 0) {
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        }

        m_effect.reset();
    }
}

void SetParticle::UpdateBody(float dt) {}

void SetParticle::ResetFromOwner(SetAdapter *owner) {
    s32 number = m_params.number;

    CopyFromOwner(owner);

    if (number != m_params.number) {
        if (!m_effect.expired()) {
            boost::shared_ptr<EffectElement> effect(m_effect.lock());

            if (effect.get() != 0) {
                effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
            }

            m_effect.reset();
        }

        Vector3 direction(0.0f, 1.0f, 0.0f);

        m_effect = PlayStageEffect(&m_charInfo->m_position, &direction, m_params.number);

        if (!m_effect.expired()) {
            boost::shared_ptr<EffectElement> effect(m_effect.lock());

            if (effect.get() != 0) {
                effect->SetMatrixSource(&m_matrix);
            }
        }
    }
}

void SetParticle::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));

    m_matrix.SetIdentity();
    m_matrix.Translate(m_charInfo->m_position);
    m_matrix.RotateY(m_charInfo->m_rotation.y);
    m_matrix.RotateX(m_charInfo->m_rotation.x);
    m_matrix.RotateZ(m_charInfo->m_rotation.z);
    m_matrix.Scale(m_params.scaleX, m_params.scaleY, m_params.scaleZ);
}

void SetParticle::Initialize() {}

void SetParticle::Finalize() {}

void SetParticle::Create(SetAdapter *owner) {
    new SetParticle(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "number", 0, -65536, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale X", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Y", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Z", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_setParticleGadgetTypeInfo = {
    "PARTICLE",
    SetParticle::Initialize,
    SetParticle::Finalize,
    SetParticle::Create,
    0,
    0,
    0x258A,
    1,
    0,
    10,
    s_paramInfo,
};
