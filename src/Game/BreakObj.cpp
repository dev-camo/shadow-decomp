/* The BreakObj gadget (class described in Game/BreakObj.h), descriptor "BRK_OBJ". File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The attack callback is a boost::function object built with
 * boost::bind(&BreakObj::OnAttack, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/BreakObj.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetCommand.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkEffectParams_8015F0B8.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include <cstring>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

const char *BreakObj::s_name = "BreakObj";

BreakObj::BreakObj(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_kind, sizeof(m_kind));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BREAK_OBJ, CharInfo::CATEGORY_GADGET);
    m_model = new GadgetModelInfo(RESOURCE_COMMON_GADGET, "BREAKOBJ.BIN");
    m_loadedKind = m_kind;
    m_model->CreateModel(m_loadedKind, 0);

    if (m_model->EnableCollisionSetting(m_loadedKind, m_charInfo)) {
        boost::weak_ptr<CharaColliAttack> attackWeak = m_model->CreateAttack(m_loadedKind);

        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->field_0x54 = 0;
            attack->field_0x55 = 1;
            attack->field_0x1C = AttackCallback(boost::bind(&BreakObj::OnAttack, this, _1));
        }
    }

    m_state = STATE_RESET;
    ReadOwner(m_owner);
    UpdateModelMatrix();
}

BreakObj::~BreakObj() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
}

void BreakObj::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_RESET:
        m_state = STATE_WAITING;
        break;
    case STATE_HIT:
        StartBreakEffect();
        m_owner->Deactivate();
        Finish();
        break;
    }
}

void BreakObj::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model != 0) {
        if (m_kind != m_loadedKind) {
            if (!m_model->HasModel(m_kind)) {
                return;
            }

            m_loadedKind = m_kind;
            m_model->DisableAllCollisionSettings();
            m_model->DeleteAllModels();
            m_model->CreateModel(m_loadedKind, 0);

            if (m_model->EnableCollisionSetting(m_loadedKind, m_charInfo)) {
                boost::weak_ptr<CharaColliAttack> attackWeak = m_model->CreateAttack(m_loadedKind);

                if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
                    attack->field_0x54 = 0;
                    attack->field_0x55 = 1;
                    attack->field_0x1C = AttackCallback(boost::bind(&BreakObj::OnAttack, this, _1));
                }
            }
        }

        m_model->DrawDebug();
    }
}

void BreakObj::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_kind, sizeof(m_kind));
}

void BreakObj::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void BreakObj::OnAttack(AttackCallbackParam &param) {
    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock()) {
            if ((attack->field_0x40 & 2) != 0) {
                param.field_0x54 = 5;
                return;
            }

            if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                switch (m_kind) {
                case 0:
                    AddScore(attacker, SCORE_BREAK_OBJ_GUN);
                    break;
                case 1:
                    AddScore(attacker, SCORE_BREAK_OBJ_BK);
                    break;
                }
            }

            param.field_0x54 = 3;
            m_state = STATE_HIT;
            return;
        }
    }

    param.field_0x54 = 5;
}

void BreakObj::StartBreakEffect() {
    if (m_model != 0) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(m_kind + 1000);

        if (partInfo != 0) {
            UnkEffectParams_8015F0B8 parameters(m_charInfo, 0);

            parameters.field_0x34 = 1.3f;
            parameters.field_0x44 = static_cast<RpClump *>(
                ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, partInfo->clumpFile));
            fn_8015D93C(&parameters);

            if (strcmp(partInfo->clumpFile, "BRKOBJGUNCRSH.DFF") == 0) {
                AudioManager::Instance()->Play(0x101C, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            } else {
                AudioManager::Instance()->Play(0x101D, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);

                Vector3 position = m_charInfo->m_position;

                position.y += 10.0f;
                PlayCommonEffect(&position, 0xB9);
            }
        }
    }
}

extern "C" void fn_800F13A4(void) {
    RequestResource("BREAKOBJ.BIN", REQUEST_BIN);
}

extern "C" void fn_800F13A0(void) {}

void BreakObj::Create(SetAdapter *owner) {
    new BreakObj(TaskManager::Instance()->GetTaskRoot(11), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "kind", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_80524E90 = {
    "BRK_OBJ", fn_800F13A4, fn_800F13A0, BreakObj::Create, 0, 0, 0x1B, 1, 0, 10, s_paramInfo,
};
