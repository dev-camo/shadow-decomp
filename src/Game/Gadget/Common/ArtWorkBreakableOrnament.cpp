/* The ArtWork::BreakableOrnament gadget (class described in ArtWorkBreakableOrnament.h): the
 * descriptors "ART GADGET" (ARTISTGADGET.BIN) and "ART GADGET ZONE" (ARTGADGETZONE.BIN). The file
 * name is inferred from the class and its namespace: most files of this folder are linked in
 * alphabetical order, and this one stands in front of Balloon.cpp. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first).
 *
 * The model attack object's callback is a boost::function object built with
 * boost::bind(&BreakableOrnament::OnDamage, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Gadget/Common/ArtWorkBreakableOrnament.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetBuilderCrashInfoCtrl.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionEventId.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace ArtWork {

const char *BreakableOrnament::s_name = "BreakableOrnament";

BreakableOrnament::BreakableOrnament(Task *parent, SetAdapter *owner, const char *fileName)
    : Gadget(parent, owner), m_modelIndex(0) {
    m_name = s_name;
    owner->GetParams(&m_modelIndex, sizeof(m_modelIndex));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BREAKABLE_ORNAMENT, CharInfo::CATEGORY_GADGET);
    m_loadedModelIndex = m_modelIndex;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, fileName);
    m_gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, fileName));
    if (!GadgetBuilder::HasCrashInfo(m_gadgetData, m_modelIndex)) {
        MarkError();
        Deactivate();
        Finish();
        return;
    }

    m_crashInfo = GadgetBuilder::CreateCrashInfoCtrl(m_gadgetData, m_modelIndex);
    m_model->CreateModel(m_crashInfo->GetModelName(), 1);

    const char *modelName = m_crashInfo->GetModelName();
    const char *collisionName = m_crashInfo->GetCollisionName();
    bool attached = false;

    if (m_model->SetupMotion(modelName)) {
        m_model->EnableMotionYMove();
        m_model->RequestMotion(modelName, 1);
        m_stateFlags.Set(FLAG_HAS_MOTION);
        if (m_model->EnableCollisionSetting(collisionName, boost::weak_ptr<CharInfo>(m_charInfo),
                                            modelName)) {
            attached = true;
        }
    } else {
        m_stateFlags.Reset(FLAG_HAS_MOTION);
        if (m_model->EnableCollisionSetting(collisionName, boost::weak_ptr<CharInfo>(m_charInfo))) {
            attached = true;
        }
    }

    if (attached) {
        boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(collisionName);

        if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback =
                AttackCallback(boost::bind(&BreakableOrnament::OnDamage, this, _1));
        }
    }

    ReadOwner(m_owner);
    UpdateModelMatrix();
    SetName(m_model->GetModelName());
    m_health = m_crashInfo->GetHealth();
    m_model->FadeIn(-1.0f);
}

BreakableOrnament::~BreakableOrnament() {
    m_sound.Stop();
}

void BreakableOrnament::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }

    if (m_stateFlags.Test(FLAG_HAS_SWITCH)) {
        s32 comId;

        m_owner->GetComId(&comId);
        if (SwitchManager::Instance()->GetState(comId) == 1) {
            if (!m_model->IsHidden()) {
                m_model->Hide();
                if (m_particleCtrl) {
                    m_particleCtrl->Hide();
                }
            }
        } else if (m_model->IsHidden()) {
            m_model->Show();
            if (m_particleCtrl) {
                m_particleCtrl->Show();
            }
        }
    }

    switch (m_state) {
    case STATE_START: {
        m_state = STATE_INTACT;
        if (m_model) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl) {
            m_particleCtrl->PlayRefExternal(-1);
        }

        GadgetBuilder::SoundInfo *soundInfo =
            GadgetBuilder::FindSoundInfo(m_gadgetData, m_crashInfo->GetModelName());
        if (soundInfo) {
            Vector3 position(soundInfo->offset.x, soundInfo->offset.y, soundInfo->offset.z);

            position += m_charInfo->m_position;
            m_sound = PlayLoopAt(static_cast<u16>(soundInfo->soundId), &position, this);
        }
        break;
    }

    case STATE_INTACT:
        if (m_stateFlags.Test(FLAG_HAS_MOTION)) {
            boost::shared_ptr<_stMtnPlayWork> motion =
                m_model->GetMotionPlayWork(m_crashInfo->GetModelName()).lock();

            if (motion) {
                _stMtnPlayWork *control = motion.get();
                unsigned short eventId;
                void *payload;

                while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
                    if (eventId == MOTION_EVENT_SOUND_FRAME) {
                        u32 *sound = static_cast<u32 *>(payload);

                        AudioManager::Instance()->Play(static_cast<u16>(*sound),
                                                       &m_charInfo->m_position, 0,
                                                       SE_OPTION_POSITION);
                    }
                    control = 0;
                }
            }
        }
        break;

    case STATE_BREAKING:
        StartCrashEffect();
        m_particleCtrl.reset();
        m_sound.Stop();
        if (!ShowBrokenModel()) {
            Deactivate();
            Finish();
        }
        break;

    case STATE_WRECK_MOTION: {
        boost::shared_ptr<_stMtnPlayWork> motion =
            m_model->GetMotionPlayWork(m_crashInfo->GetWreckModelName()).lock();

        if (motion) {
            _stMtnPlayWork *control = motion.get();
            unsigned short eventId;
            void *payload;

            while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
                if (eventId == MOTION_EVENT_SOUND_FRAME) {
                    u32 *sound = static_cast<u32 *>(payload);

                    AudioManager::Instance()->Play(static_cast<u16>(*sound),
                                                   &m_charInfo->m_position, 0, SE_OPTION_POSITION);
                }
                control = 0;
            }

            if (!stMtnControlWorkFlag(motion.get(), 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_READ) &&
                stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                m_model->PauseMotion(m_crashInfo->GetWreckModelName());
                m_state = STATE_BROKEN;
            }
        }
        break;
    }

    case STATE_BROKEN:
        break;
    }

    UpdateModelMatrix();
}

void BreakableOrnament::ResetFromOwner(SetAdapter *owner) {
    /* The model parameter before ReadOwner rereads it. With a model, a change drops the crash info
     * and creates it again only when the data has one for the new parameter. The original compares
     * with this earlier value, not with m_loadedModelIndex. */
    s32 previousModelIndex = m_modelIndex;

    ReadOwner(owner);
    UpdateModelMatrix();
    if (m_model) {
        if (m_modelIndex != previousModelIndex) {
            m_particleCtrl.reset();
            m_sound.Stop();
            m_model->DisableAllCollisionSettings();
            m_model->ReleaseAllMotions();
            m_model->DeleteAllModels();
            m_crashInfo.reset();
            if (!GadgetBuilder::HasCrashInfo(m_gadgetData, m_modelIndex)) {
                return;
            }

            m_crashInfo = GadgetBuilder::CreateCrashInfoCtrl(m_gadgetData, m_modelIndex);
            m_loadedModelIndex = m_modelIndex;
            m_model->CreateModel(m_crashInfo->GetModelName(), 1);

            const char *modelName = m_crashInfo->GetModelName();
            const char *collisionName = m_crashInfo->GetCollisionName();
            bool attached = false;

            if (m_model->SetupMotion(modelName)) {
                m_model->EnableMotionYMove();
                m_model->RequestMotion(modelName, 1);
                if (m_model->EnableCollisionSetting(
                        collisionName, boost::weak_ptr<CharInfo>(m_charInfo), modelName)) {
                    attached = true;
                }
            } else if (m_model->EnableCollisionSetting(collisionName,
                                                       boost::weak_ptr<CharInfo>(m_charInfo))) {
                attached = true;
            }

            if (attached) {
                boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(collisionName);

                if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
                    attack->m_attackEnabled = false;
                    attack->m_damageEnabled = true;
                    attack->m_damageCallback =
                        AttackCallback(boost::bind(&BreakableOrnament::OnDamage, this, _1));
                }
            }

            m_health = m_crashInfo->GetHealth();
        }

        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void BreakableOrnament::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_modelIndex, sizeof(m_modelIndex));
    m_state = STATE_START;

    u32 ownerFlags;

    owner->GetInitialFlags(&ownerFlags);
    if (ownerFlags & SetAdapter::FLAG_TYPE_SPECIFIC) {
        m_stateFlags.Set(FLAG_PIECES_BOUNCE);
    } else {
        m_stateFlags.Reset(FLAG_PIECES_BOUNCE);
    }

    s32 comId;

    owner->GetComId(&comId);
    if (comId > 0) {
        m_stateFlags.Set(FLAG_HAS_SWITCH);
    } else {
        m_stateFlags.Reset(FLAG_HAS_SWITCH);
    }
    m_stateFlags.Reset(FLAG_FADING_OUT);
}

void BreakableOrnament::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }
}

void BreakableOrnament::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_INTACT) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags & ATTACK_KIND_JUMP) != 0) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }

            m_health -= param.m_damage;
            if (m_health <= 0.0f) {
                param.m_result = ATTACK_RESULT_DESTROYED;
                m_state = STATE_BREAKING;
                if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                    AddScore(attacker, SCORE_STAGE_BREAK_OBJ);
                }
            } else if (param.m_damage > 0.9f) {
                param.m_result = ATTACK_RESULT_DAMAGED;
                if (m_model) {
                    m_model->StartBlink(0.25f);
                }
            } else {
                param.m_result = ATTACK_RESULT_BLOCKED;
            }
            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

void BreakableOrnament::StartCrashEffect() {
    if (g_gameState.currentStage.IsTimeSlowed() && !g_gameState.currentStage.IsSlowMotionActive()) {
        return;
    }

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
                parameters.time = 90;
                if (m_stateFlags.Test(FLAG_PIECES_BOUNCE)) {
                    parameters.groundY = m_charInfo->m_position.y;
                    parameters.bounce = 1;
                }
                SetEffectCrash3D_R(&parameters);
            }
        }

        const GadgetBuilder::SoundInfo *soundInfo = m_crashInfo->GetCrashSound();

        if (soundInfo) {
            Vector3 position = m_charInfo->m_position;

            position.x += soundInfo->offset.x;
            position.y += soundInfo->offset.y;
            position.z += soundInfo->offset.z;
            AudioManager::Instance()->Play(soundInfo->soundId, &position, 0, SE_OPTION_POSITION);
        }
    }
}

bool BreakableOrnament::ShowBrokenModel() {
    if (m_crashInfo && m_crashInfo->GetWreckModelName()) {
        m_model->DisableAllCollisionSettings();
        m_model->ReleaseAllMotions();
        m_model->DeleteAllModels();
        m_model->CreateModel(m_crashInfo->GetWreckModelName(), 1);
        UpdateModelMatrix();
        if (m_model->SetupMotion(m_crashInfo->GetWreckModelName())) {
            m_model->EnableMotionYMove();
            m_model->EnableCollisionSetting(m_crashInfo->GetWreckCollisionName(),
                                            boost::weak_ptr<CharInfo>(m_charInfo),
                                            m_crashInfo->GetWreckModelName());
            m_model->RequestMotion(m_crashInfo->GetWreckModelName());
            UpdateModelMatrix();
            m_state = STATE_WRECK_MOTION;
        } else if (m_crashInfo->GetWreckCollisionName()) {
            m_model->EnableCollisionSetting(m_crashInfo->GetWreckCollisionName(),
                                            boost::weak_ptr<CharInfo>(m_charInfo));
            m_state = STATE_BROKEN;
        } else {
            m_state = STATE_BROKEN;
        }

        if (m_model) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        if (m_particleCtrl) {
            m_particleCtrl->PlayRefExternal(-1);
        }

        GadgetBuilder::SoundInfo *soundInfo =
            GadgetBuilder::FindSoundInfo(m_gadgetData, m_crashInfo->GetWreckModelName());
        if (soundInfo) {
            Vector3 position(soundInfo->offset.x, soundInfo->offset.y, soundInfo->offset.z);

            position += m_charInfo->m_position;
            m_sound = PlayLoopAt(static_cast<u16>(soundInfo->soundId), &position, this);
        }
        return true;
    }
    return false;
}

bool BreakableOrnament::IsFinished() {
    if (MustFinish()) {
        Finish();
        return true;
    }

    if (!m_stateFlags.Test(FLAG_FADING_OUT)) {
        if (IsOutOfRange()) {
            m_stateFlags.Set(FLAG_FADING_OUT);
            if (m_model) {
                m_model->FadeOut(-1.0f);
            }
        }
    } else if (m_model && m_model->IsFadedOut()) {
        Finish();
        return true;
    }
    return false;
}

} // namespace ArtWork

void ArtWork::BreakableOrnament::Initialize() {
    RequestResource("ARTISTGADGET.BIN", REQUEST_BIN);
}

void ArtWork::BreakableOrnament::Finalize() {}

void ArtWork::BreakableOrnament::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new ArtWork::BreakableOrnament(parent, owner, "ARTISTGADGET.BIN");
}

void ArtWork::BreakableOrnament::InitializeZone() {
    RequestResource("ARTGADGETZONE.BIN", REQUEST_BIN);
}

void ArtWork::BreakableOrnament::FinalizeZone() {}

void ArtWork::BreakableOrnament::CreateZone(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new ArtWork::BreakableOrnament(parent, owner, "ARTGADGETZONE.BIN");
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_breakableOrnamentGadgetTypeInfo = {
    "ART GADGET",
    ArtWork::BreakableOrnament::Initialize,
    ArtWork::BreakableOrnament::Finalize,
    ArtWork::BreakableOrnament::Create,
    0,
    0,
    0x2589,
    1,
    0,
    10,
    s_paramInfo,
};

GadgetTypeInfo g_breakableOrnamentZoneGadgetTypeInfo = {
    "ART GADGET ZONE",
    ArtWork::BreakableOrnament::InitializeZone,
    ArtWork::BreakableOrnament::FinalizeZone,
    ArtWork::BreakableOrnament::CreateZone,
    0,
    0,
    0x2591,
    1,
    0,
    10,
    s_paramInfo,
};
