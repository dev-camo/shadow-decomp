/* The BreakObj gadget (class described in BreakObj.h), descriptor "BRK_OBJ". File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The damage callback is a boost::function object built with boost::bind(&BreakObj::OnDamage, this,
 * _1); its manager, invoker and copy functions come from the boost headers. */
#include "Game/Gadget/Common/BreakObj.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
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
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&BreakObj::OnDamage, this, _1));
        }
    }

    m_state = STATE_START;
    ReadOwner(m_owner);
    UpdateModelMatrix();
}

BreakObj::~BreakObj() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void BreakObj::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAITING;
        break;
    case STATE_WAITING:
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

    if (m_model) {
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
                    attack->m_attackEnabled = false;
                    attack->m_damageEnabled = true;
                    attack->m_damageCallback =
                        AttackCallback(boost::bind(&BreakObj::OnDamage, this, _1));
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
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void BreakObj::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags & ATTACK_KIND_JUMP) != 0) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }

            if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                switch (m_kind) {
                case KIND_GUN:
                    AddScore(attacker, SCORE_BREAK_OBJ_GUN);
                    break;
                case KIND_BK:
                    AddScore(attacker, SCORE_BREAK_OBJ_BK);
                    break;
                }
            }

            param.m_result = ATTACK_RESULT_DESTROYED;
            m_state = STATE_HIT;
            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

void BreakObj::StartBreakEffect() {
    if (m_model) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(m_kind + 1000);

        if (partInfo) {
            EffectCrash3DRParams parameters(m_charInfo, 0);

            parameters.speed = 1.3f;
            parameters.clump = static_cast<RpClump *>(
                ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, partInfo->clumpFile));
            SetEffectCrash3D_R(&parameters);

            if (strcmp(partInfo->clumpFile, "BRKOBJGUNCRSH.DFF") == 0) {
                AudioManager::Instance()->Play(SE_CN28_BREAKGUN, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            } else {
                AudioManager::Instance()->Play(SE_CN29_BREAKBK, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);

                Vector3 position = m_charInfo->m_position;

                position.y += 10.0f;
                PlayCommonEffect(&position, COMMON_EFFECT_BKBROBJ);
            }
        }
    }
}

void BreakObj::Initialize() {
    RequestResource("BREAKOBJ.BIN", REQUEST_BIN);
}

void BreakObj::Finalize() {}

void BreakObj::Create(SetAdapter *owner) {
    new BreakObj(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "kind", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_breakObjGadgetTypeInfo = {
    "BRK_OBJ", BreakObj::Initialize, BreakObj::Finalize, BreakObj::Create, 0, 0, 0x1B, 1, 0,
    10,        s_paramInfo,
};
