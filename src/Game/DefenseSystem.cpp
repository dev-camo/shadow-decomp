/* DefenseSystem (class name from RTTI; the gadget's descriptor is "DEFENSE_SYSTEM"). File name
 * inferred from the class. Method names marked "(name inferred)" in the header are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
/* The unit's .rodata starts with what these headers produce, in this order: the type names of
 * TNumEdit.h, the zero templates of ToRwV3d.h (USA (GUPE8P) 0x804F0EE4), which
 * CharaColliBaseCharInfo.h includes through RangeBase.h, the type names of the latter and the zero
 * template of EffectLauncher.h (0x804F0F70), which GadgetCrash3D.h includes. The first two also add
 * RTTI records and base lists of TNumEdit and CharaColliBase to .data and .sdata, which the linker
 * drops.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI data;
 * revisit when the original inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/DefenseSystem.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCollision.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/AngleConversion.h"
#include "Game/MetersToUnits.h"
#include "Game/SetAdapter.h"
#include "Game/GameState.h"
#include "Game/SwitchManager.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/MissionManager.h"
#include "Game/NearZero.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The mission that UpdateBody counts the gadget for and the two break models; the load hook selects
 * the A10500 files in Stage::ARKRuins1 and the A10503 files otherwise (member names inferred, the
 * file members' from the file names). */
struct DefenseSystemBreakModels {
    /* 0x0 */ Mission::Type::Id missionType;
    /* 0x4 */ const char *brkFile;    /* shown on entering the damaged state */
    /* 0x8 */ const char *aftBrkFile; /* shown on destruction */
};
CHECK_SIZEOF(DefenseSystemBreakModels, 0xC);

static const DefenseSystemBreakModels s_breakModelsA10500 = {
    Mission::Type::Dark, "A10500SHIELDCONT_BRK.DFF", "A10500SHIELDCONTAFT_BRK.DFF"};
static const DefenseSystemBreakModels s_breakModelsA10503 = {
    Mission::Type::Dark, "A10503SHIELDCONT_BRK.DFF", "A10503SHIELDCONTAFT_BRK.DFF"};

/* The setting in use, chosen when the gadget type loads (name inferred). */
static const DefenseSystemBreakModels *s_breakModels = &s_breakModelsA10500;

/* The number of Targets around the gadget (name inferred). */
static const u32 kTargetCount = 4;

const char *DefenseSystem::s_name = "DefenseSystem";

/* The distance of the Targets from the gadget, the height of the mission target above it and the
 * depth beyond which it is not drawn (names inferred from their uses). */
static const float s_objectDistance = MetersToUnits(1.5f);
static const float s_object2Height = MetersToUnits(6.0f);
static const float s_object2FarDistance = MetersToUnits(80.0f);

DefenseSystemSetState::DefenseSystemSetState() {
    Reset();
}

DefenseSystem::DefenseSystem(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_setState(0), m_attackFlags(0), m_comId(0), m_angle(0.0f) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_DEFENSE_SYSTEM, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_target = Target::Create(m_charInfo, Target::Status::Homing | Target::Status::LookAt |
                                              Target::Status::GroupNone);
    m_targets.reserve(kTargetCount);
    for (u32 i = 0; i < kTargetCount; i++) {
        m_targets.push_back(
            Target::Create(m_charInfo, Target::Status::Weapon | Target::Status::GroupNone));
    }

    m_missionTarget = GiMissionTarget::Create(Mission::Type::Dark, 0);
    m_missionTarget->SetFarDistance(s_object2FarDistance);
    m_missionTarget->SetVisible(true);

    Vector3 above(0.0f, s_object2Height, 0.0f);

    const Vector3 &missionTargetPosition = above + m_charInfo->m_position;
    m_missionTarget->SetPosition(missionTargetPosition);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "DEFENSESYSTEM.BIN");

    if (owner->m_adapterState == 0) {
        owner->SetState(new DefenseSystemSetState);
    }
    m_setState = dynamic_cast<DefenseSystemSetState *>(owner->m_adapterState);

    m_sound = PlayLoopAt(SE_Z7048_DEFSYSTEM1_LP, &m_charInfo->m_position, this);
    ChangeState(DefenseSystemSetState::STATE_NONE, m_setState->m_state);
}

DefenseSystem::~DefenseSystem() {
    m_sound.Stop();
}

void DefenseSystem::Initialize() {
    if (g_gameState.currentStage.stage == Stage::ARKRuins1) {
        s_breakModels = &s_breakModelsA10500;
    } else {
        s_breakModels = &s_breakModelsA10503;
    }
    RequestResource("DEFENSESYSTEM.BIN", REQUEST_BIN);
}

void DefenseSystem::Finalize() {}

void DefenseSystem::Create(SetAdapter *owner) {
    new DefenseSystem(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void DefenseSystem::UpdateBody(float dt) {
    if (m_attackFlags.Test(FLAG_REQUEST_DESTROYED)) {
        EffectCrash3DRParams effect(m_charInfo, 0);

        effect.clump = static_cast<RpClump *>(
            ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, s_breakModels->aftBrkFile));
        effect.speed = 1.0f;
        effect.bounce = 0;
        effect.playsEffects = 1;
        SetEffectCrash3D_R(&effect);

        SwitchManager::Instance()->SetStateAndKeep(m_comId, 1);

        {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(s_breakModels->missionType).lock();

            if (mission.get() != 0) {
                mission->AddCount(1, Mission::Counter::Success);
            }
        }

        m_missionTarget->SetVisible(false);
        AudioManager::Instance()->Play(SE_Z7050_DEFSYSTEM3, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        m_owner->DeactivateAndKeepState();
        ChangeState(m_setState->m_state, DefenseSystemSetState::STATE_DESTROYED);
        m_attackFlags.Reset(FLAG_REQUEST_DESTROYED);
        m_attackFlags.Reset(FLAG_REQUEST_DAMAGED);
        Finish();
        return;
    }

    if (m_attackFlags.Test(FLAG_REQUEST_DAMAGED)) {
        EffectCrash3DRParams effect(m_charInfo, 0);

        effect.clump = static_cast<RpClump *>(
            ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, s_breakModels->brkFile));
        effect.speed = 1.0f;
        effect.bounce = 0;
        effect.playsEffects = 1;
        SetEffectCrash3D_R(&effect);

        AudioManager::Instance()->Play(SE_Z7050_DEFSYSTEM3, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        ChangeState(m_setState->m_state, DefenseSystemSetState::STATE_DAMAGED);
        m_attackFlags.Reset(FLAG_REQUEST_DAMAGED);
    }

    m_angle += dt * DegreesToRadians(12.0f);
    UpdateModelMatrix();
    m_model->Update(dt);

    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }
}

void DefenseSystem::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);

    if (m_setState->m_state == DefenseSystemSetState::STATE_DESTROYED) {
        m_setState->Reset();
        ChangeState(DefenseSystemSetState::STATE_DESTROYED, m_setState->m_state);
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void DefenseSystem::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
}

void DefenseSystem::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    matrix.RotateZ(m_angle);
    m_model->SetMatrix(&matrix);
    m_target->SetPosition(m_charInfo->m_position);

    /* The Targets stand around the gadget at even angles. */
    std::vector<boost::shared_ptr<Target> >::iterator it = m_targets.begin();
    const float step = DegreesToRadians(360.0f) / kTargetCount;

    for (u32 i = 0; it != m_targets.end(); ++i, ++it) {
        Vector3 offset(0.0f, s_objectDistance, 0.0f);

        offset = RotateZ(offset, step * i);
        offset = matrix * offset;
        (*it)->SetPosition(offset);
    }
}

void DefenseSystem::ChangeState(DefenseSystemSetState::State previous,
                                DefenseSystemSetState::State next) {
    switch (previous) {
    case DefenseSystemSetState::STATE_INTACT:
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->Stop();
            m_particleCtrl.reset();
        }
        m_model->ReleaseAllMotions();
        m_model->DeleteAllModels();
        m_model->DisableAllCollisionSettings();
        break;

    case DefenseSystemSetState::STATE_DAMAGED:
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->Stop();
            m_particleCtrl.reset();
        }
        m_model->DeleteAllModels();
        m_model->DisableAllCollisionSettings();
        break;
    }

    switch (next) {
    case DefenseSystemSetState::STATE_INTACT: {
        m_model->CreateModel(0, 0);
        m_model->SetupMotion(0);
        m_model->EnableMotionLoop(0);
        m_model->EnableMotionYMove();
        m_model->RequestMotion(0);
        UpdateModelMatrix();

        m_particleCtrl = CreateGadgetParticleCtrl();
        {
            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->PlayExternal(-1);
        }

        m_model->EnableCollisionSetting(0, m_charInfo);

        boost::shared_ptr<CharaColliAttack> attack = m_model->CreateAttack(0).lock();

        if (attack.get() != 0) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&DefenseSystem::OnDamage, this, _1)));
        }
        break;
    }

    case DefenseSystemSetState::STATE_DAMAGED: {
        m_model->CreateModel(1, 0);
        UpdateModelMatrix();

        m_particleCtrl = CreateGadgetParticleCtrl();
        {
            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->PlayExternal(-1);
        }

        m_model->EnableCollisionSetting(1, m_charInfo);

        boost::shared_ptr<CharaColliAttack> attack = m_model->CreateAttack(1).lock();

        if (attack.get() != 0) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&DefenseSystem::OnDamage, this, _1)));
        }
        break;
    }
    }

    m_setState->m_state = next;
}

void DefenseSystem::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;

    if (m_setState->m_state == DefenseSystemSetState::STATE_DESTROYED) {
        return;
    }

    m_setState->m_health -= param.m_damage;

    if (m_setState->m_health < 0.0f || IsNearZero(m_setState->m_health)) {
        param.m_result = ATTACK_RESULT_DESTROYED;

        boost::shared_ptr<CharInfo> attacker = GetAttacker(param);

        if (attacker.get() != 0) {
            AddScore(attacker, SCORE_ARK_DEFENSE_SYSTEM);
        }
        m_attackFlags.Set(FLAG_REQUEST_DESTROYED);
    } else if (m_setState->m_state == DefenseSystemSetState::STATE_INTACT &&
               !m_attackFlags.Test(FLAG_REQUEST_DESTROYED)) {
        if (m_setState->m_health < 10.0f || IsNearEqual(m_setState->m_health, 10.0f)) {
            m_attackFlags.Set(FLAG_REQUEST_DAMAGED);
        }
    }

    if (param.m_damage >= 1.0f) {
        AudioManager::Instance()->Play(SE_Z7049_DEFSYSTEM2, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
    }
}

GadgetTypeInfo g_defenseSystemGadgetTypeInfo = {
    "DEFENSE_SYSTEM",
    DefenseSystem::Initialize,
    DefenseSystem::Finalize,
    DefenseSystem::Create,
    0,
    0,
    0x1388,
    1,
    0,
    10,
    0,
};

#if defined(__MWERKS__)
/* The two layers under the gadget's target vector: the implementation's constructor (0x802248B0
 * in the USA release) constructs the capacity pair at 0x0 and writes the size and the data at 0x4
 * and 0x8. Checked here, after every function of the file, so that no instantiation moves; the
 * types are named first because the macro would split their template arguments at the comma. */
typedef std::__vector_obj_imp<boost::shared_ptr<Target>,
                              std::allocator<boost::shared_ptr<Target> > >
    DefenseSystemTargetVectorImp;
typedef std::__vector_obj<boost::shared_ptr<Target>, std::allocator<boost::shared_ptr<Target> > >
    DefenseSystemTargetVectorLayer;
CHECK_SIZEOF(DefenseSystemTargetVectorImp, 0xC);
CHECK_SIZEOF(DefenseSystemTargetVectorLayer, 0xC);
#endif
