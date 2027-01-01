/* DefenseShield (class name from RTTI): the DEFENSE_SHIELD gadget, a shield (model file
 * DEFENSESHIELD.BIN) whose health attacks use up; the health is kept in a DefenseShieldSetState
 * (class name from RTTI) that the owner remembers (behaviour inferred). File name inferred from
 * the class. Method and member names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/Ark/DefenseShield.h"

#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/NearZero.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

const char *DefenseShield::s_name = "DefenseShield";

DefenseShield::DefenseShield(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_setState(0), m_state(STATE_NONE), m_flags(0), m_comId(0) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_DEFENSE_SHIELD, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);
    m_target =
        Target::Create(Target::Status::Weapon | Target::Status::LookAt | Target::Status::GroupNone);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "DEFENSESHIELD.BIN");

    if (owner->m_adapterState == 0) {
        owner->SetState(new DefenseShieldSetState);
    }

    m_setState = dynamic_cast<DefenseShieldSetState *>(owner->m_adapterState);

    if (SwitchManager::Instance()->GetState(m_comId) == 1 || m_setState->m_health < 0.0f ||
        IsNearZero(m_setState->m_health)) {
        ChangeState(m_state, STATE_BROKEN);
        m_target->ClearFlags(Target::Status::Enabled);
    } else if (m_setState->m_health < 5.0f || IsNearEqual(m_setState->m_health, 5.0f)) {
        ChangeState(m_state, STATE_DAMAGED);
    } else {
        ChangeState(m_state, STATE_INTACT);
    }
}

DefenseShield::~DefenseShield() {}

void DefenseShield::Initialize() {
    RequestResource("DEFENSESHIELD.BIN", REQUEST_BIN);
}

void DefenseShield::Finalize() {}

void DefenseShield::Create(SetAdapter *owner) {
    new DefenseShield(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void DefenseShield::UpdateBody(float dt) {
    if (m_state != STATE_BROKEN && SwitchManager::Instance()->GetState(m_comId) == 1) {
        m_flags.Set(FLAG_REQUEST_BROKEN);
    }

    if (m_flags.Test(FLAG_REQUEST_BROKEN)) {
        AudioManager::Instance()->Play(SE_Z7052_BARRIER2, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        ChangeState(m_state, STATE_BROKEN);
        m_flags.Reset(FLAG_REQUEST_BROKEN);
        m_flags.Reset(FLAG_REQUEST_DAMAGED);
    } else if (m_flags.Test(FLAG_REQUEST_DAMAGED)) {
        ChangeState(m_state, STATE_DAMAGED);
        m_flags.Reset(FLAG_REQUEST_DAMAGED);
    }

    UpdateModelMatrix();
    m_model->Update(dt);

    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
}

void DefenseShield::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void DefenseShield::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
}

void DefenseShield::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_model->SetMatrix(&matrix);
    m_target->SetPosition(m_charInfo->m_position);
}

void DefenseShield::ChangeState(State previousState, State state) {
    switch (previousState) {
    case STATE_INTACT:
    case STATE_DAMAGED:
    case STATE_BROKEN:
        if (m_particleCtrl) {
            m_particleCtrl->Stop();
            m_particleCtrl.reset();
        }

        m_model->DeleteAllModels();
        m_model->DisableAllCollisionSettings();
        break;
    }

    switch (state) {
    case STATE_INTACT: {
        m_model->CreateModel(0, 0);
        UpdateModelMatrix();
        m_particleCtrl = CreateGadgetParticleCtrl();

        {
            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->PlayRefExternal(-1);
        }

        m_model->EnableCollisionSetting(0, m_charInfo);

        boost::shared_ptr<CharaColliAttack> attack = m_model->CreateAttack(0).lock();

        if (attack) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&DefenseShield::OnDamage, this, _1)));
        }
        break;
    }

    /* The original repeats STATE_INTACT's setup here, with its own copy of each call and of the
     * member pointer constant that the binding uses. */
    case STATE_DAMAGED: {
        m_model->CreateModel(1, 0);
        UpdateModelMatrix();
        m_particleCtrl = CreateGadgetParticleCtrl();

        {
            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->PlayRefExternal(-1);
        }

        m_model->EnableCollisionSetting(0, m_charInfo);

        boost::shared_ptr<CharaColliAttack> attack = m_model->CreateAttack(0).lock();

        if (attack) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&DefenseShield::OnDamage, this, _1)));
        }
        break;
    }

    case STATE_BROKEN:
        m_model->CreateModel(2, 0);
        UpdateModelMatrix();
        m_model->EnableCollisionSetting(1, m_charInfo);
        m_target->ClearFlags(Target::Status::Enabled);
        break;
    }

    m_state = state;
}

void DefenseShield::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;

    if (m_state != STATE_BROKEN) {
        m_setState->m_health -= param.m_damage;

        if (m_setState->m_health < 0.0f || IsNearZero(m_setState->m_health)) {
            param.m_result = ATTACK_RESULT_DESTROYED;

            boost::shared_ptr<CharInfo> attacker = GetAttacker(param);

            if (attacker) {
                AddScore(attacker, SCORE_ARK_DEFENSE_SHIELD);
            }

            m_flags.Set(FLAG_REQUEST_BROKEN);
        } else if (m_state == STATE_INTACT && !m_flags.Test(FLAG_REQUEST_BROKEN)) {
            if (m_setState->m_health < 5.0f || IsNearEqual(m_setState->m_health, 5.0f)) {
                m_flags.Set(FLAG_REQUEST_DAMAGED);
            }

            if (param.m_damage >= 1.0f) {
                AudioManager::Instance()->Play(SE_Z7051_BARRIER1, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        }
    }
}

GadgetTypeInfo g_defenseShieldGadgetTypeInfo = {
    "DEFENSE_SHIELD",
    DefenseShield::Initialize,
    DefenseShield::Finalize,
    DefenseShield::Create,
    0,
    0,
    0x1389,
    1,
    0,
    10,
    0,
};
