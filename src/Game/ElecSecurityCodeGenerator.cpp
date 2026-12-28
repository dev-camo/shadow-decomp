/* ElecSecurityCodeGenerator (class name from RTTI; the gadget's descriptor is "ELEC_SECURITY"): the
 * gadget that starts the ElecSecurityCode objects of the electric circuit area. File name inferred
 * from the class. Method names marked "(name inferred)" are not original. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/ElecSecurityCodeGenerator.h"
#include "Game/DebugDisp.h"
#include "Game/ElecSecurityCode.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GameState.h"
#include "Game/SwitchManager.h"
#include "Game/UnkOwnerSet_80260E48.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/weak_ptr.hpp"

const char *ElecSecurityCodeGenerator::s_name = "ElecSecurityCodeGenerator";

/* The owners whose kind is 0x7D4, the ELEC_SECURITY descriptor's id (inferred: the stage's
 * gadgets of this type), created when the gadget type is loaded. */
static UnkOwnerSet_80260E48 *s_ownerSet;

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

            if (field_0x3C.get() != 0) {
                if (g_gameState.currentStage.stageNumber == 200) {
                    AddScore(field_0x3C, SCORE_ELEC_GUN_SECURITY);
                } else {
                    AddScore(field_0x3C, SCORE_ELEC_EGG_SECURITY);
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

    if (m_model != 0) {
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
    if (m_model == 0) {
        m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "SECURITY.BIN");
        m_loadedType = m_params.type;
        m_model->CreateModel(m_loadedType, 0);
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    DrawDebugSphere(m_charInfo->m_position, g_defaultDebugColor, m_params.range);
}

void ElecSecurityCodeGenerator::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
}

void ElecSecurityCodeGenerator::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        m_model->SetMatrix(&matrix);
    }
}

bool ElecSecurityCodeGenerator::IsCharInfoInRange() {
    boost::shared_ptr<CharInfo> nearest =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();

    if (nearest.get() != 0) {
        float rangeSquared = m_params.range * m_params.range;

        const Vector3 &offset = m_charInfo->m_position - nearest->m_position;
        return offset.LengthSquared() <= rangeSquared;
    }

    return false;
}

/* The descriptor's first hook: queues SECURITY.BIN for loading and creates the owner set for the
 * kind 0x7D4, the descriptor's id. */
extern "C" void fn_80157C2C(void) {
    RequestResource("SECURITY.BIN", REQUEST_BIN);
    s_ownerSet = new UnkOwnerSet_80260E48(0x7D4);
}

/* The descriptor's second hook: destroys the set. */
extern "C" void fn_80157C04(void) {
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

GadgetTypeInfo lbl_8052AAF0 = {
    "ELEC_SECURITY",
    fn_80157C2C,
    fn_80157C04,
    ElecSecurityCodeGenerator::Create,
    0,
    0,
    0x7D4,
    1,
    0,
    10,
    s_paramInfo,
};
