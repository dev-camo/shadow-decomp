/* The MagmaGuard gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The model attack object's callback is a boost::function object built with
 * boost::bind(&SetMagmaGuard::OnDamage, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Gadget/Base/MagmaGuard.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The height of the mission target above the character info's position (name inferred). */
static const float s_missionTargetHeight = MetersToUnits(9.4f);

/* The health of an undamaged gadget (name inferred). */
static const float s_fullHealth = 12.0f;

namespace MagmaGuard {

const char *SetMagmaGuard::s_name = "SetMagmaGuard";

SetMagmaGuard::SetMagmaGuard(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_MAGMA_GUARD, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "MAGMAGUARD.BIN");
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo), 0);

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&SetMagmaGuard::OnDamage, this, _1));
    }

    m_missionTarget =
        GiMissionTarget::Create(Mission::Type::Dark, GiMissionTarget::ORIENTATION_UPRIGHT);
    m_missionTarget->SetVisible(true);
    UpdateModelMatrix();
}

SetMagmaGuard::~SetMagmaGuard() {}

void SetMagmaGuard::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }

    m_recoveryTime -= dt;
    if (m_recoveryTime < 0.0f) {
        m_recoveryTime = 0.0f;
    }

    switch (m_state) {
    case STATE_START: {
        if (m_model) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }

        u32 ownerFlags;

        m_owner->GetFlags(&ownerFlags);
        if (ownerFlags & SetAdapter::FLAG_TYPE_SPECIFIC) {
            /* The owner keeps the mark that STATE_ACTIVATING sets: start active (inferred). */
            SwitchManager::Instance()->SetState(m_comId, 1);
            m_model->RequestMotion(0, MOTION_SPIN);
            if (m_particleCtrl) {
                m_particleCtrl->PlayRefExternal(1);
                m_particleCtrl->PlayRefExternal(2);
                m_particleCtrl->PlayRefExternal(3);
            }
            m_state = STATE_ACTIVE;
            m_flags.Set(FLAG_ACTIVATED);
        } else {
            m_state = STATE_WAITING;
        }
        break;
    }
    case STATE_WAITING:
        break;
    case STATE_ACTIVATING:
        SwitchManager::Instance()->SetState(m_comId, 1);

        /* The inner scope releases the mission before the calls below. */
        {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();

            if (mission) {
                mission->AddCount(1, Mission::Counter::Success);
            }
        }

        m_model->RequestMotion(0, MOTION_SPIN);
        m_owner->SetFlags(SetAdapter::FLAG_TYPE_SPECIFIC);
        m_state = STATE_ACTIVE;
        m_owner->KeepState();
        break;
    case STATE_ACTIVE:
    case STATE_UNUSED_4:
        break;
    }

    UpdateModelMatrix();

    if (m_flags.Test(FLAG_ACTIVATED)) {
        AudioManager::Instance()->Play(SE_Z8076_DEFMACHINE3_LP, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
    }
}

void SetMagmaGuard::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    if (m_model) {
        m_model->UpdateMotion();
    }
}

void SetMagmaGuard::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    m_state = STATE_START;
    m_health = s_fullHealth;
    m_recoveryTime = 0.0f;
    m_flags.Clear();
}

void SetMagmaGuard::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
    if (m_missionTarget) {
        Vector3 missionTargetPosition = m_charInfo->m_position;
        missionTargetPosition.y += s_missionTargetHeight;
        m_missionTarget->SetPosition(missionTargetPosition);
    }
}

void SetMagmaGuard::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    if (m_recoveryTime > 0.0f) {
        return;
    }
    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags &
                 (ATTACK_KIND_BODY | ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_BULLET |
                  ATTACK_KIND_STICK | ATTACK_KIND_LASER | ATTACK_KIND_EXPLOSION)) == 0) {
                return;
            }

            param.m_result = ATTACK_RESULT_DAMAGED;
            m_health -= param.m_damage;
            if (m_health <= 0.0f) {
                m_state = STATE_ACTIVATING;
                m_flags.Set(FLAG_ACTIVATED);
                GadgetUtility::StartTimedVibrationWithPos(7, 2.0f, &m_charInfo->m_position);
            } else {
                m_model->RequestMotion(0, MOTION_SHAKE);
                m_recoveryTime = 0.5f;
            }
            AudioManager::Instance()->Play(SE_Z8074_DEFMACHINE1, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);

            /* The products are computed in single precision: the first is stored as 0x412CCCCC, one
             * unit below the nearest float to 10.8. */
            if (!m_flags.Test(FLAG_DAMAGE_1) && m_health <= s_fullHealth * 0.9f) {
                m_particleCtrl->PlayRefExternal(1);
                m_flags.Set(FLAG_DAMAGE_1);
            }
            if (!m_flags.Test(FLAG_DAMAGE_2) && m_health <= s_fullHealth * 0.5f) {
                m_particleCtrl->Deactivate(1);
                m_particleCtrl->PlayRefExternal(2);
                m_flags.Set(FLAG_DAMAGE_2);
            }
            if (!m_flags.Test(FLAG_DAMAGE_3) && m_health <= 0.0f) {
                m_particleCtrl->Deactivate(2);
                m_particleCtrl->PlayRefExternal(3);
                m_flags.Set(FLAG_DAMAGE_3);
            }
        }
    }
}

} // namespace MagmaGuard

void MagmaGuard::SetMagmaGuard::Initialize() {
    RequestResource("MAGMAGUARD.BIN", REQUEST_BIN);
}

void MagmaGuard::SetMagmaGuard::Finalize() {}

void MagmaGuard::SetMagmaGuard::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetMagmaGuard(parent, owner);
}

GadgetTypeInfo g_magmaGuardGadgetTypeInfo = {
    "MAGMA GUARD",
    MagmaGuard::SetMagmaGuard::Initialize,
    MagmaGuard::SetMagmaGuard::Finalize,
    MagmaGuard::SetMagmaGuard::Create,
    0,
    0,
    0x1838,
    1,
    0,
    10,
    0,
};
