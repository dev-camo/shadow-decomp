/* The BreakWall gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The character info's command handler and the model attack object's callback are boost::function
 * objects built with boost::bind(&BreakWall::OnCommand, this, _1) and
 * boost::bind(&BreakWall::OnDamage, this, _1); their managers, invokers and copy functions come
 * from the boost headers. */
#include <cstdio>
/* TNumEdit.h comes before CharaColliBaseCharInfo.h, in the order their names appear in the unit's
 * .rodata (alphabetical order would reverse them).
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/BreakWall.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/CharCommonCommand.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

static const char *s_modelFile = "BREAKWALL.BIN";
/* Behind the name of the intact model: the name of the cracked one and of its sound. */
static const char *s_crackSuffix = "_crack";

namespace BreakWall {

const char *BreakWall::s_name = "BreakWall";

/* The cracked model's part callback: creates a particle control for the part's clump and calls its
 * Play with -1 (name inferred). */
static GadgetModelPart *CrackedPartCallback(GadgetModelPart *part, void *userData) {
    if (part->clump != 0) {
        boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> target =
            CreateGadgetParticleCtrl(part->clump);

        target->Play(-1);
    }
    return part;
}

BreakWall::BreakWall(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_modelIndex(0) {
    m_name = s_name;
    owner->GetParams(&m_modelIndex, sizeof(m_modelIndex));

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BREAK_WALL, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&BreakWall::OnCommand, this, _1));

    m_loadedModelIndex = m_modelIndex;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, s_modelFile));
    if (!GadgetBuilder::HasCrashInfo(m_gadgetData, m_modelIndex)) {
        Deactivate();
        Finish();
        return;
    } else {
        /* The original destroys weakAttack and attack before it calls ReadOwner: they live in
         * this block. */
        m_crashInfo = GadgetBuilder::CreateCrashInfoCtrl(m_gadgetData, m_modelIndex);
        m_model->CreateModel(m_crashInfo->GetModelName(), 0);

        const char *collisionName = m_crashInfo->GetCollisionName();

        m_model->EnableCollisionSetting(collisionName, boost::weak_ptr<CharInfo>(m_charInfo));

        boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(collisionName);
        if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&BreakWall::OnDamage, this, _1));
        }
    }

    ReadOwner(owner);
    UpdateModelMatrix();
}

BreakWall::~BreakWall() {}

void BreakWall::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        if (m_model.get() != 0) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->PlayRefExternal(-1);
        }
        m_state = STATE_INTACT;
        break;

    case STATE_INTACT:
    case STATE_CRACKED:
        break;

    case STATE_BREAKING:
        StartCrashEffect();
        if (boost::shared_ptr<CharInfo> breaker = m_breaker.lock()) {
            AddScore(breaker, SCORE_STAGE_BREAK_OBJ);
        }
        if (!ShowBrokenModel()) {
            Deactivate();
            Finish();
        }
        break;
    }
}

void BreakWall::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    if (m_model.get() == 0) {
        return;
    }

    if (m_modelIndex != m_loadedModelIndex) {
        m_particleCtrl.reset();
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        m_crashInfo.reset();
        if (!GadgetBuilder::HasCrashInfo(m_gadgetData, m_modelIndex)) {
            return;
        }

        m_crashInfo = GadgetBuilder::CreateCrashInfoCtrl(m_gadgetData, m_modelIndex);
        m_loadedModelIndex = m_modelIndex;
        m_model->CreateModel(m_crashInfo->GetModelName(), 0);

        const char *collisionName = m_crashInfo->GetCollisionName();

        m_model->EnableCollisionSetting(collisionName, boost::weak_ptr<CharInfo>(m_charInfo));

        boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(collisionName);
        if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&BreakWall::OnDamage, this, _1));
        }
    }

    UpdateModelMatrix();
    m_model->DrawDebug();
}

void BreakWall::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_modelIndex, sizeof(m_modelIndex));
    m_state = STATE_START;
    m_health = 3.0f;
}

void BreakWall::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void BreakWall::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_RIDE:
        if (m_state == STATE_INTACT) {
            ShowCrackedModel();
            m_state = STATE_CRACKED;
        }
        break;
    case CharCommand::TYPE_WALL_JUMP:
        if (m_state == STATE_CRACKED) {
            m_breaker = static_cast<WallJumpCommand &>(command).m_jumper;
            m_state = STATE_BREAKING;
        }
        break;
    }
}

void BreakWall::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_INTACT || m_state == STATE_CRACKED) {
        boost::weak_ptr<CharInfo> attacker;

        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags &
                 (ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_BULLET | ATTACK_KIND_EXPLOSION)) == 0) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }
            attacker = attack->m_owner;
        }

        m_health -= param.m_damage;
        if (m_health <= 0.0f) {
            m_state = STATE_BREAKING;
            param.m_result = ATTACK_RESULT_DESTROYED;
            m_breaker = attacker;
        } else {
            if (m_state == STATE_INTACT) {
                ShowCrackedModel();
                m_state = STATE_CRACKED;
            }
            param.m_result = ATTACK_RESULT_DAMAGED;
        }
    } else {
        param.m_result = ATTACK_RESULT_BLOCKED;
    }
}

void BreakWall::StartCrashEffect() {
    if (m_crashInfo.get() != 0) {
        const GadgetBuilder::ModelPartInfo *partInfo = m_crashInfo->GetCrashPart();

        if (partInfo != 0) {
            RpClump *clump = static_cast<RpClump *>(
                ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));

            if (clump != 0) {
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

        const GadgetBuilder::SoundInfo *soundInfo = m_crashInfo->GetCrashSound();

        if (soundInfo != 0) {
            Vector3 position = m_charInfo->m_position;
            position.x += soundInfo->offset.x;
            position.y += soundInfo->offset.y;
            position.z += soundInfo->offset.z;
            AudioManager::Instance()->Play(soundInfo->soundId, &position, 0, SE_OPTION_POSITION);
        }
    }
}

bool BreakWall::ShowBrokenModel() {
    if (m_crashInfo.get() != 0 && m_crashInfo->GetWreckModelName() != 0) {
        m_particleCtrl.reset();
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        m_model->CreateModel(m_crashInfo->GetWreckModelName(), 0);
        UpdateModelMatrix();
        if (m_crashInfo->GetWreckCollisionName() != 0) {
            m_model->EnableCollisionSetting(m_crashInfo->GetWreckCollisionName(),
                                            boost::weak_ptr<CharInfo>(m_charInfo));
        }
        m_state = STATE_BROKEN;
        return true;
    }
    return false;
}

bool BreakWall::ShowCrackedModel() {
    if (m_model.get() == 0) {
        return false;
    }

    m_particleCtrl.reset();

    bool cracked = false;
    char name[64];

    sprintf(name, "%s%s", m_crashInfo->GetModelName(), s_crackSuffix);

    GadgetBuilder::ModelInfo *modelInfo = GadgetBuilder::FindModelInfo(m_gadgetData, name);
    if (modelInfo != 0) {
        m_model->DeleteAllModels();
        m_model->CreateModel(modelInfo->id, 0);
        UpdateModelMatrix();
        m_model->ForAllParts(CrackedPartCallback, 0);
        cracked = true;
    }

    if (cracked) {
        GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(m_gadgetData, name);

        if (soundInfo != 0) {
            Vector3 position = m_charInfo->m_position;
            position.x += soundInfo->offset.x;
            position.y += soundInfo->offset.y;
            position.z += soundInfo->offset.z;
            AudioManager::Instance()->Play(soundInfo->soundId, &position, 0, SE_OPTION_POSITION);
        }
    }
    return cracked;
}

} // namespace BreakWall

/* Uses the literal: the original takes the string's address here instead of loading s_modelFile. */
void BreakWall::BreakWall::Initialize() {
    RequestResource("BREAKWALL.BIN", REQUEST_BIN);
}

void BreakWall::BreakWall::Finalize() {}

void BreakWall::BreakWall::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new BreakWall(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_breakWallGadgetTypeInfo = {
    "BREAKWALL",
    BreakWall::BreakWall::Initialize,
    BreakWall::BreakWall::Finalize,
    BreakWall::BreakWall::Create,
    0,
    0,
    0x1135,
    1,
    0,
    10,
    s_paramInfo,
};
