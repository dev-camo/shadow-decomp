/* The SuperComputer gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The model attack object's callback is a boost::function object built with
 * boost::bind(&SetSuperComputer::OnDamage, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Gadget/Base/SuperComputer.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Gadget/GadgetSwitchManager.h"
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

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

static const char *s_modelFile = "SUPERCOMPUTER.BIN";

/* The heights of the mission target and of the Target above the character info's position (names
 * inferred). */
static const float s_missionTargetHeight = MetersToUnits(10.0f);
static const float s_targetHeight = MetersToUnits(5.0f);

namespace SuperComputer {

const char *SetSuperComputer::s_name = "SetSuperComputer";

SetSuperComputer::SetSuperComputer(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SUPER_COMPUTER, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, s_modelFile));
    m_crashInfo = GadgetBuilder::CreateCrashInfoCtrl(m_gadgetData, 0);
    m_model->CreateModel(m_crashInfo->GetModelName(), 0);
    m_model->EnableCollisionSetting(m_crashInfo->GetCollisionName(),
                                    boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack =
        m_model->CreateAttack(m_crashInfo->GetCollisionName());
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback =
            AttackCallback(boost::bind(&SetSuperComputer::OnDamage, this, _1));
    }

    m_missionTarget =
        GiMissionTarget::Create(Mission::Type::Dark, GiMissionTarget::ORIENTATION_UPRIGHT);
    m_missionTarget->SetVisible(true);
    m_target = Target::Create(Target::Status::Weapon);
    UpdateModelMatrix();
}

SetSuperComputer::~SetSuperComputer() {
    Target::Release(m_target);
}

void SetSuperComputer::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    m_recoveryTime -= dt;
    if (m_recoveryTime <= 0.0f) {
        m_recoveryTime = 0.0f;
    }

    if (m_flags.Test(FLAG_DAMAGED_SOUND)) {
        AudioManager::Instance()->Play(SE_Z8069_SPCOMPUTER5_LP, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
    }
    if (!m_flags.Test(FLAG_DESTROYED)) {
        AudioManager::Instance()->Play(SE_Z8095_SPCOMPUTER, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_INTACT;
        break;
    case STATE_INTACT:
        if (m_health < 37.5f) {
            EnterDamageStage(DAMAGE_STAGE_1);
            m_state = STATE_DAMAGED_1;
        }
        break;
    case STATE_DAMAGED_1:
        if (m_health < 25.0f) {
            EnterDamageStage(DAMAGE_STAGE_2);
            m_state = STATE_DAMAGED_2;
        }
        break;
    case STATE_DAMAGED_2:
        if (m_health < 12.5f) {
            EnterDamageStage(DAMAGE_STAGE_3);
            m_state = STATE_DAMAGED_3;
        }
        break;
    case STATE_DAMAGED_3:
        if (m_health <= 0.0f) {
            EnterDamageStage(DAMAGE_STAGE_WRECK);
            m_state = STATE_DESTROYING;
        }
        break;
    case STATE_DESTROYING: {
        /* The inner scope releases the mission before the calls below. */
        {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();

            if (mission) {
                mission->AddCount(1, Mission::Counter::Success);
            }
        }

        s32 comId;

        m_owner->GetComId(&comId);
        SwitchManager::Instance()->SetStateAndKeep(comId, 1);
        DeactivateAndKeepState();
        m_state = STATE_FINISHED;
        m_flags.Reset(FLAG_DAMAGED_SOUND);
        m_flags.Set(FLAG_DESTROYED);
        Target::Release(m_target);
        break;
    }
    case STATE_FINISHED:
        break;
    }

    UpdateModelMatrix();
}

void SetSuperComputer::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
}

void SetSuperComputer::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_state = STATE_START;
    m_health = 50.0f;
    m_recoveryTime = 0.0f;
}

void SetSuperComputer::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
    if (m_missionTarget) {
        Vector3 missionTargetPosition = m_charInfo->m_position;
        missionTargetPosition.y += s_missionTargetHeight;
        m_missionTarget->SetPosition(missionTargetPosition);
    }
    if (m_target) {
        Vector3 targetPosition = m_charInfo->m_position;
        targetPosition.y += s_targetHeight;
        m_target->SetPosition(targetPosition);
    }
}

/* The if/return form: returning the condition directly compiles to a different compare
 * sequence. */
inline bool SetSuperComputer::IsDamageable() const {
    if (m_state == STATE_INTACT || m_state == STATE_DAMAGED_1 || m_state == STATE_DAMAGED_2 ||
        m_state == STATE_DAMAGED_3) {
        return true;
    }
    return false;
}

void SetSuperComputer::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    if (m_recoveryTime > 0.0f) {
        return;
    }
    if (IsDamageable()) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags &
                 (ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_BULLET | ATTACK_KIND_STICK |
                  ATTACK_KIND_LASER | ATTACK_KIND_EXPLOSION)) == 0) {
                return;
            }

            m_health -= param.m_damage;
            m_recoveryTime = 0.2f;
            if (m_health <= 0.0f) {
                if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                    AddScore(attacker, SCORE_RING);
                }
                param.m_result = ATTACK_RESULT_DESTROYED;
            } else {
                AudioManager::Instance()->Play(SE_Z8065_SPCOMPUTER1, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                param.m_result = ATTACK_RESULT_DAMAGED;
            }
        }
    }
}

void SetSuperComputer::EnterDamageStage(DamageStage stage) {
    /* The original has its own copy of the particle control's setup in DAMAGE_STAGE_1 and
     * DAMAGE_STAGE_WRECK and of the sound call in every stage; an inline helper for the setup is
     * emitted out of line instead. */
    switch (stage) {
    case DAMAGE_STAGE_1:
        if (m_model) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl) {
            m_particleCtrl->PlayExternal(25);
        }
        AudioManager::Instance()->Play(SE_Z8067_SPCOMPUTER3, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    case DAMAGE_STAGE_2:
        if (m_particleCtrl) {
            m_particleCtrl->Deactivate(25);
            m_particleCtrl->PlayExternal(50);
        }
        AudioManager::Instance()->Play(SE_Z8067_SPCOMPUTER3, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    case DAMAGE_STAGE_3:
        if (m_particleCtrl) {
            m_particleCtrl->Deactivate(50);
            m_particleCtrl->PlayExternal(75);
        }
        AudioManager::Instance()->Play(SE_Z8067_SPCOMPUTER3, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    case DAMAGE_STAGE_WRECK:
        StartCrashEffect();
        m_particleCtrl.reset();
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        m_model->CreateModel(m_crashInfo->GetWreckModelName(), 0);
        if (m_model) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl) {
            m_particleCtrl->PlayExternal(-1);
        }
        UpdateModelMatrix();
        AudioManager::Instance()->Play(SE_Z8067_SPCOMPUTER3, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    }

    m_flags.Set(FLAG_DAMAGED_SOUND);
}

void SetSuperComputer::StartCrashEffect() {
    if (m_crashInfo) {
        const GadgetBuilder::ModelPartInfo *partInfo = m_crashInfo->GetCrashPart();

        if (partInfo) {
            RpClump *clump = static_cast<RpClump *>(
                ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));

            if (clump) {
                EffectCrash3DRParams parameters(m_charInfo, 0);

                parameters.position.x += partInfo->position.x;
                parameters.position.y += partInfo->position.y;
                parameters.position.z += partInfo->position.z;
                parameters.speed = 1.3f;
                parameters.clump = clump;
                parameters.playsEffects = 1;
                parameters.time = 150;
                SetEffectCrash3D_R(&parameters);
            }
        }
    }
}

} // namespace SuperComputer

/* Uses the literal: the original takes the string's address here instead of loading s_modelFile. */
void SuperComputer::SetSuperComputer::Initialize() {
    RequestResource("SUPERCOMPUTER.BIN", REQUEST_BIN);
}

void SuperComputer::SetSuperComputer::Finalize() {}

void SuperComputer::SetSuperComputer::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetSuperComputer(parent, owner);
}

GadgetTypeInfo g_superComputerGadgetTypeInfo = {
    "SUPER COMPUTER",
    SuperComputer::SetSuperComputer::Initialize,
    SuperComputer::SetSuperComputer::Finalize,
    SuperComputer::SetSuperComputer::Create,
    0,
    0,
    0x1771,
    1,
    0,
    10,
    0,
};
