/* ElecSecurityCodeGenerator (class name from RTTI; the gadget's descriptor is "ELEC_SECURITY"): the
 * gadget that starts the ElecSecurityCode objects of the electric circuit area. File name inferred
 * from the class. Method names marked "(name inferred)" are not original. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Cyber/ElecSecurityCodeGenerator.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/Cyber/ElecSecurityCode.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/SwitchManager.h"
#include "Game/Set/OwnerSet.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/weak_ptr.hpp"

const char *ElecSecurityCodeGenerator::s_name = "ElecSecurityCodeGenerator";

/* The owners whose kind is 0x7D4, the ELEC_SECURITY descriptor's id (inferred: the stage's
 * gadgets of this type), created when the gadget type is loaded. */
static OwnerSet *s_ownerSet;

ElecSecurityCodeGenerator::ElecSecurityCodeGenerator(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ELEC_SECURITY_CODE, CharInfo::CATEGORY_GADGET,
                                      "ElecSecurityCodeGenerator");
    m_loadedType = m_params.type;
    m_model = 0;
    CopyFromOwner(m_owner);
    UpdateModelMatrix();
    m_state = STATE_WAITING;
    s_ownerSet->AddOwner(owner);
}

ElecSecurityCodeGenerator::~ElecSecurityCodeGenerator() {
    std::list<ElecSecurityCode *>::iterator it;

    for (it = m_codes.begin(); it != m_codes.end(); it++) {
        delete *it;
    }

    s_ownerSet->RemoveOwner(m_owner);
}

void ElecSecurityCodeGenerator::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_WAITING:
        if (IsCharInfoInRange()) {
            boost::shared_ptr<CharInfo> nearest =
                PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();
            /* The second lookup must still return a live character. The original calls both
             * operator-> functions and operator- here. Naming the result of Vector3::Normalized
             * makes the compiler inline all three. */
            Angle2 rotation =
                ForwardToAngles((nearest->m_position - m_charInfo->m_position).Normalized());

            m_codes.push_back(new ElecSecurityCode(m_loadedType, m_charInfo->m_position, this,
                                                   rotation, ElecSecurityCode::SPLIT_SIDE_NONE));
            m_state = STATE_ACTIVE;
        }
        break;

    case STATE_ACTIVE:
        if (m_codes.size() == 0) {
            if (s_ownerSet->RemoveOwner(m_owner) && m_comId != 0) {
                SwitchManager::Instance()->SetState(m_comId, 1);
            }

            if (m_breaker) {
                if (g_gameState.currentStage.stageNumber == 200) {
                    AddScore(m_breaker, SCORE_ELEC_GUN_SECURITY);
                } else {
                    AddScore(m_breaker, SCORE_ELEC_EGG_SECURITY);
                }
            }

            Deactivate();
            Finish();
        } else {
            std::list<ElecSecurityCode *>::iterator it;

            //! @bug Incrementing the result of erase skips the next code. After the last
            //! element is erased, the original list's circular links lead back to the first.
            //! This can update a surviving code twice in the same frame.
            /* Matching workaround: the explicit wrap in portable builds avoids incrementing
             * end() and adds 14 instructions. Revisit if the list implementation changes. */
            it = m_codes.begin();
            while (it != m_codes.end()) {
                if (!(*it)->Update(dt)) {
                    delete *it;
                    it = m_codes.erase(it);
                }
#ifdef SHADOW_MATCHING
                it++;
#else
                if (it != m_codes.end()) {
                    it++;
                } else {
                    it = m_codes.begin();
                }
#endif
            }
        }
        break;
    }
}

void ElecSecurityCodeGenerator::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);

    if (m_model) {
        if (m_params.type != m_loadedType) {
            m_model->DeleteAllModels();
            m_loadedType = m_params.type;
            m_model->CreateModel(m_loadedType, 0);
            m_params.type = m_loadedType;
            owner->SetParams(&m_params, sizeof(m_params));
        }
    }
}

void ElecSecurityCodeGenerator::UpdateDebug(float) {
    if (!m_model) {
        m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "SECURITY.BIN");
        m_loadedType = m_params.type;
        m_model->CreateModel(m_loadedType, 0);
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    DrawDebugSphere(m_charInfo->m_position, m_params.range, g_defaultDebugColor);
}

void ElecSecurityCodeGenerator::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
}

void ElecSecurityCodeGenerator::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        m_model->SetMatrix(&matrix);
    }
}

bool ElecSecurityCodeGenerator::IsCharInfoInRange() {
    boost::shared_ptr<CharInfo> nearest =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();

    if (nearest) {
        float rangeSquared = m_params.range * m_params.range;

        const Vector3 &offset = m_charInfo->m_position - nearest->m_position;
        return offset.LengthSquared() <= rangeSquared;
    }

    return false;
}

void ElecSecurityCodeGenerator::Initialize() {
    RequestResource("SECURITY.BIN", REQUEST_BIN);
    s_ownerSet = new OwnerSet(0x7D4);
}

void ElecSecurityCodeGenerator::Finalize() {
    delete s_ownerSet;
}

void ElecSecurityCodeGenerator::Create(SetAdapter *owner) {
    new ElecSecurityCodeGenerator(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "type", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "range", 0, 0, 0, 50.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elecSecurityCodeGeneratorGadgetTypeInfo = {
    "ELEC_SECURITY",
    ElecSecurityCodeGenerator::Initialize,
    ElecSecurityCodeGenerator::Finalize,
    ElecSecurityCodeGenerator::Create,
    0,
    0,
    0x7D4,
    1,
    0,
    10,
    s_paramInfo,
};
