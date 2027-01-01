/* The Stick gadget (class described in Stick.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The attack object's callback is a boost::function object built with boost::bind(&Stick::OnDamage,
 * this, _1); its manager, invoker and copy functions come from the boost headers. */
#include <cstring>
#include "Game/Gadget/Common/Stick.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Gadget/Common/SetWeapon.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionEventId.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The height added to the character info's position for WeaponTask::CreateOnGround (name
 * inferred). */
static const float s_weaponHeight = MetersToUnits(2.0f);

namespace Stick {

const char *Stick::s_name = "Stick";

Stick::Stick(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_STICK, CharInfo::CATEGORY_GADGET, "Stick");
    ReadOwner(m_owner);

    m_loadedModel = m_params.model;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "STICK.BIN");
    m_gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "STICK.BIN"));
    if (!GadgetBuilder::HasCrashInfo(m_gadgetData, m_params.model)) {
        Deactivate();
        Finish();
        return;
    }

    m_crashInfo = GadgetBuilder::CreateCrashInfoCtrl(m_gadgetData, m_params.model);
    m_model->CreateModel(m_crashInfo->GetModelName(), 0);

    const char *modelName = m_crashInfo->GetModelName();
    const char *collisionName = m_crashInfo->GetCollisionName();
    bool attached = false;

    if (m_model->SetupMotion(modelName)) {
        m_model->EnableMotionYMove();
        m_model->RequestMotion(modelName, 1);
        m_motionFlags.Set(0);
        if (m_model->EnableCollisionSetting(collisionName, boost::weak_ptr<CharInfo>(m_charInfo),
                                            modelName)) {
            attached = true;
        }
    } else {
        m_motionFlags.Reset(0);
        if (m_model->EnableCollisionSetting(collisionName, boost::weak_ptr<CharInfo>(m_charInfo))) {
            attached = true;
        }
    }

    if (attached) {
        boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(collisionName);

        if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&Stick::OnDamage, this, _1));
        }
    }

    UpdateModelMatrix();
}

Stick::~Stick() {
    m_sound.Stop();
}

void Stick::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_RESET: {
        m_state = STATE_INTACT;

        if (m_model) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }

        if (m_particleCtrl) {
            m_particleCtrl->PlayExternal(-1);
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
        if (m_motionFlags.Test(0)) {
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
    case STATE_HIT:
        StartCrashEffect();

        if (m_particleCtrl) {
            m_particleCtrl.reset();
        }

        m_sound.Stop();

        if (ShowBrokenModel()) {
            m_timer = 0.5f;
        } else {
            m_model.reset();
            Deactivate();
            m_timer = 0.5f;
            m_state = STATE_NO_MODEL;
        }
        break;
    case STATE_BREAK_MOTION: {
        boost::shared_ptr<_stMtnPlayWork> motion =
            m_model->GetMotionPlayWork(m_crashInfo->GetWreckModelName()).lock();

        if (motion &&
            stMtnControlWorkFlag(motion.get(), 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_READ) == 0 &&
            stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            m_model->PauseMotion(m_crashInfo->GetWreckModelName());
            m_state = STATE_DROP_WAIT;
        }
        break;
    }
    case STATE_DROP_WAIT:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            const Weapon::Kind::Id weaponKind = m_params.weapon;
            Vector3 position = m_charInfo->m_position;
            position.y += s_weaponHeight;
            SetWeapon::WeaponTask::CreateOnGround(weaponKind, &position, &m_charInfo->m_rotation);
            m_state = STATE_DROPPED;
        }
        break;
    case STATE_NO_MODEL:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            Finish();

            const Weapon::Kind::Id weaponKind = m_params.weapon;
            Vector3 position = m_charInfo->m_position;
            position.y += s_weaponHeight;
            SetWeapon::WeaponTask::CreateOnGround(weaponKind, &position, &m_charInfo->m_rotation);
        }
        break;
    }

    UpdateModelMatrix();
}

void Stick::ResetFromOwner(SetAdapter *owner) {
    s32 previousModel = m_params.model;

    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model) {
        if (m_params.model != previousModel) {
            m_model->DisableAllCollisionSettings();
            m_model->DeleteAllModels();
            m_crashInfo.reset();
            m_sound.Stop();
            if (!GadgetBuilder::HasCrashInfo(m_gadgetData, m_params.model)) {
                return;
            }

            m_crashInfo = GadgetBuilder::CreateCrashInfoCtrl(m_gadgetData, m_params.model);
            m_loadedModel = m_params.model;
            m_model->CreateModel(m_crashInfo->GetModelName(), 0);

            if (m_model->EnableCollisionSetting(m_crashInfo->GetCollisionName(),
                                                boost::weak_ptr<CharInfo>(m_charInfo))) {
                boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(m_loadedModel);

                if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
                    attack->m_attackEnabled = false;
                    attack->m_damageEnabled = true;
                    attack->m_damageCallback =
                        AttackCallback(boost::bind(&Stick::OnDamage, this, _1));
                }
            }
        }

        m_model->DrawDebug();
    }
}

void Stick::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_RESET;
    m_timer = 0.0f;
}

void Stick::UpdateModelMatrix() {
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

void Stick::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_INTACT) {
        boost::weak_ptr<CharInfo> attacker;

        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags & ATTACK_KIND_JUMP) != 0) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }
            attacker = attack->m_owner;
        }

        if (boost::shared_ptr<CharInfo> breaker = attacker.lock()) {
            AddScore(breaker, SCORE_STAGE_BREAK_OBJ);
        }

        param.m_result = ATTACK_RESULT_DESTROYED;
        m_state = STATE_HIT;
    } else {
        param.m_result = ATTACK_RESULT_BLOCKED;
    }
}

void Stick::StartCrashEffect() {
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

bool Stick::ShowBrokenModel() {
    if (m_crashInfo && m_crashInfo->GetWreckModelName()) {
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        m_model->CreateModel(m_crashInfo->GetWreckModelName(), 0);
        UpdateModelMatrix();

        if (m_model->SetupMotion(m_crashInfo->GetWreckModelName())) {
            m_model->EnableMotionYMove();
            m_model->EnableCollisionSetting(m_crashInfo->GetWreckCollisionName(),
                                            boost::weak_ptr<CharInfo>(m_charInfo),
                                            m_crashInfo->GetWreckModelName());
            m_model->RequestMotion(m_crashInfo->GetWreckModelName());
            UpdateModelMatrix();
            m_state = STATE_BREAK_MOTION;
        } else if (m_crashInfo->GetWreckCollisionName()) {
            m_model->EnableCollisionSetting(m_crashInfo->GetWreckCollisionName(),
                                            boost::weak_ptr<CharInfo>(m_charInfo));
            m_state = STATE_DROP_WAIT;
        } else {
            m_state = STATE_DROP_WAIT;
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

} // namespace Stick

void Stick::Stick::Initialize() {
    RequestResource("STICK.BIN", REQUEST_BIN);
}

void Stick::Stick::Finalize() {}

void Stick::Stick::Create(SetAdapter *owner) {
    new Stick(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

/* The label callback of the "weapon" parameter (name inferred): for the cursor's entry 1, the
 * weapon's name, or "Not Used" when that name is empty (the name is not checked for null); null for
 * any other entry. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static const char *s_notUsed = "Not Used";

    if (cursor->m_index == 1) {
        const char *name = Weapon::GetName(static_cast<Weapon::Kind::Id>(cursor->m_value));

        if (strcmp(name, "") == 0) {
            return s_notUsed;
        }
        return name;
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "weapon", Weapon::Kind::HandGun, Weapon::Kind::HandGun, Weapon::Kind::Count - 1,
     0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_stickGadgetTypeInfo = {
    "STICK",
    Stick::Stick::Initialize,
    Stick::Stick::Finalize,
    Stick::Stick::Create,
    0,
    0,
    0x12C,
    1,
    0,
    10,
    s_paramInfo,
};
