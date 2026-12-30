/* The BK_TANK gadget (classes described in Game/BKTank.h): BKTank::SetBKTank and the functions
 * that create and destroy it together with its BKTankController::Controller. File name inferred
 * from the namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The attack object's callbacks are boost::function objects built with
 * boost::bind(&SetBKTank::..., this, _1); their manager, invoker and copy functions come from the
 * boost headers.
 *
 * 149.98999f is the original's health threshold constant (0x4315FD70), the float just below
 * 149.99f (0x4315FD71). */
/* GadgetTypeInfo.h comes before CharaColliAttack.h: the RTTI data of TNumEdit.h, which it includes,
 * stands before that of CharaColliBase.h at the start of the unit's .data. */
#include "Game/BKTank.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/AngleConversion.h"
#include "Game/BKTankController.h"
#include "Game/CharInfo.h"
#include "Game/CharInfoTable.h"
#include "Game/CharaColliAttack.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetStageData.h"
#include "Game/StageEffectId.h"
#include "Game/Target.h"
#include "Game/GadgetCharCollision.h"
#include "Game/VibrationRequest.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/CharaColliManager.h"
#include "Game/MotionControl.h"
#include "Game/MotionUtility.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The model file of SetBKTank; the descriptor's load hook passes the same string. */
static const char *s_fileName = "BKTANK.BIN";

/* 0.05 degrees in radians, set by the file's static initialiser; nothing in this file reads it
 * (name inferred). */
static float s_angle = DegreesToRadians(0.05f);

namespace BKTank {

SetBKTank::SetBKTank() : m_health(350.0f) {}

SetBKTank::~SetBKTank() {}

void SetBKTank::Initialize() {
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BK_TANK, CharInfo::CATEGORY_GADGET, "SetBKTank");
    CharInfoTableSingleton::Instance()->Add(m_charInfo);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_fileName);
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionLoop(0);
    m_model->RequestMotion(0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliBase> colliRef = m_model->GetCollision(0);

    if (!colliRef.expired()) {
        boost::shared_ptr<CharaColliBase> colli = colliRef.lock();

        colli->SetRangeFlags(0x100000, -1);
    }

    boost::weak_ptr<CharaColliAttack> attackRef = m_model->CreateAttack(0);

    if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
        attack->SetAttack(ATTACK_LEVEL_1, 1.0f, ATTACK_KIND_BODY,
                          AttackCallback(boost::bind(&SetBKTank::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&SetBKTank::OnHitAfter, this, _1)));
    }

    boost::shared_ptr<CharaColliBase> probe = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo, 56.0f, 0x100000, CULLING_GROUP_ENEMY, 0, g_zeroVector);

    m_charCollision = CreateGadgetCharCollision(probe);
    m_charCollision->EnableCollisionCallbacks();

    attackRef = CharaColliManagerSingleton::Instance()->CreateAttack(m_charCollision->m_probe);

    if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
        attack->SetAttack(ATTACK_LEVEL_0, 1.0f, ATTACK_KIND_BODY,
                          AttackCallback(boost::bind(&SetBKTank::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&SetBKTank::OnHitAfter, this, _1)));
        attack->SetDamageCallback(ATTACK_LEVEL_1,
                                  AttackCallback(boost::bind(&SetBKTank::OnDamage, this, _1)));
    }

    UpdateModelMatrix();
    m_previousPosition = m_charInfo->m_position;
    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                              Target::Status::Homing | Target::Status::Weapon |
                                  Target::Status::LookAt | Target::Status::GroupBk);

    m_hitTimer = 0.0f;
    m_timer = 0.0f;
    m_damageTimer = 0.0f;
    m_barrierShown = false;
    m_stationary = true;
    m_moving = false;
    m_speedExceeded = false;
    m_state = STATE_START;
    m_flags.Clear();
}

void SetBKTank::UnkSlot3() {
    CharInfoTableSingleton::Instance()->Remove(m_charInfo);

    boost::shared_ptr<EffectElement> effect;

    for (int i = 0; i < EFFECT_COUNT; i++) {
        effect = m_effects[i].lock();
        if (effect.get() != 0) {
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
            effect.reset();
        }
    }
}

void SetBKTank::Update(float dt) {
    if (dt != 0.0f) {
        /* The copy of the difference is the argument (spelling inferred): the original calls
         * Vector3::Length with the pointer that the copy constructor returns (USA (GUPE8P) call at
         * 0x8031FA34). */
        m_speed = Vector3(m_previousPosition - m_charInfo->m_position).Length() / dt;
    }

    boost::shared_ptr<EffectElement> effect;

    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }

    m_hitTimer -= dt;
    if (m_hitTimer < 0.0f) {
        m_hitTimer = 0.0f;
    }

    m_timer -= dt;
    if (m_timer < 0.0f) {
        m_timer = 0.0f;
    }

    /* The constant-first comparisons here and in OnDamage give the original's code; written the
     * other way round, they compile to different instructions. */
    if (0.0f < m_damageTimer) {
        m_damageTimer -= dt;
        if (m_damageTimer < 0.0f) {
            m_damageTimer = 0.0f;

            effect = m_effects[EFFECT_BARRIER].lock();
            if (effect.get() != 0) {
                effect->RequestStop();
                effect.reset();
            }
            effect = m_effects[EFFECT_BARRIER_RED].lock();
            if (effect.get() != 0) {
                effect->RequestStop();
                effect.reset();
            }
            m_barrierShown = false;
        }
    }

    if (m_damageTimer == 0.0f) {
        m_target->SetFlags(Target::Status::Enabled);
        m_jumpHomingHits = 0;
    }

    effect = m_effects[EFFECT_ALWAYS].lock();
    if (effect.get() != 0) {
        effect->SetBaseMatrix(GetNodeMatrix());
    }
    effect = m_effects[EFFECT_HOVER].lock();
    if (effect.get() != 0) {
        effect->SetBaseMatrix(GetNodeMatrix());
    }
    effect = m_effects[EFFECT_MOVING].lock();
    if (effect.get() != 0) {
        effect->SetBaseMatrix(GetNodeMatrix());
    }
    effect = m_effects[EFFECT_BARRIER].lock();
    if (effect.get() != 0) {
        effect->SetBaseMatrix(GetNodeMatrix());
    }
    effect = m_effects[EFFECT_BARRIER_RED].lock();
    if (effect.get() != 0) {
        effect->SetBaseMatrix(GetNodeMatrix());
    }
    effect = m_effects[EFFECT_HIT].lock();
    if (effect.get() != 0) {
        effect->SetBaseMatrix(GetNodeMatrix());
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_BARRIER;
        break;

    case STATE_BARRIER:
        if (m_health <= 149.98999f) {
            m_state = STATE_BARRIER_RED;
        }
        break;

    case STATE_BARRIER_RED:
        if (m_health <= 50.0f) {
            SetStage(STAGE_BARRIER_BROKEN);
            m_state = STATE_NO_BARRIER;
        }
        break;

    case STATE_NO_BARRIER:
        if (m_health <= 0.0f) {
            SetStage(STAGE_DESTROYED);
            m_timer = 1.5f;
            m_state = STATE_COUNTDOWN;
        }
        break;

    case STATE_COUNTDOWN:
        if (m_timer <= 0.0f) {
            m_state = STATE_FINISHING;
        }
        break;

    case STATE_FINISHING:
        m_flags.Set(FLAG_FINISHED);
        m_state = STATE_FINISHED;
        break;

    case STATE_FINISHED:
        break;
    }

    if (m_speed >= 1800.0f) {
        m_speed = 0.0f;
        m_speedExceeded = true;

        /* Declared, then assigned: an initialised declaration here or in the stationary branch
         * below makes Update two instructions shorter than the original. */
        boost::shared_ptr<EffectElement> stopped;

        stopped = m_effects[EFFECT_ALWAYS].lock();
        if (stopped.get() != 0) {
            stopped->ClearFlags(Effect::System::ELEMENT_ACTIVE);
            stopped.reset();
        }
        stopped = m_effects[EFFECT_MOVING].lock();
        if (stopped.get() != 0) {
            stopped->ClearFlags(Effect::System::ELEMENT_ACTIVE);
            stopped.reset();
        }
    } else if (m_speedExceeded) {
        m_speedExceeded = false;

        if (m_effects[EFFECT_ALWAYS].expired()) {
            m_effects[EFFECT_ALWAYS] =
                PlayStageEffect(GetNodeMatrix(), STAGE_EFFECT_BK_TANK_ALWAYS_FX);
        }
        m_effects[EFFECT_QUICK_MOVE] = PlayStageEffect(GetNodeMatrix(), STAGE_EFFECT_QUICK_MOVE);
    }

    const Vector3 &position = m_charInfo->m_position;
    bool stationary = m_previousPosition.x == position.x && m_previousPosition.y == position.y &&
                      m_previousPosition.z == position.z;

    if (stationary) {
        if (!m_stationary) {
            if (m_effects[EFFECT_HOVER].expired()) {
                m_effects[EFFECT_HOVER] = PlayStageEffect(GetNodeMatrix(), STAGE_EFFECT_HOVER);
            }

            boost::shared_ptr<EffectElement> stopped;

            stopped = m_effects[EFFECT_ALWAYS].lock();
            if (stopped.get() != 0) {
                stopped->ClearFlags(Effect::System::ELEMENT_ACTIVE);
                stopped.reset();
            }
        }
        AudioManager::Instance()->Play(SE_Z1079_BKTANK3_LP, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 5);
    } else {
        if (m_stationary) {
            if (m_effects[EFFECT_ALWAYS].expired()) {
                m_effects[EFFECT_ALWAYS] =
                    PlayStageEffect(GetNodeMatrix(), STAGE_EFFECT_BK_TANK_ALWAYS_FX);
            }

            boost::shared_ptr<EffectElement> stopped = m_effects[EFFECT_HOVER].lock();

            if (stopped.get() != 0) {
                stopped->ClearFlags(Effect::System::ELEMENT_ACTIVE);
                stopped.reset();
            }
            AudioManager::Instance()->Play(SE_Z1090_WARPHOLE, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        AudioManager::Instance()->Play(SE_Z1077_BKTANK1_LP, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 5);
    }
    m_stationary = stationary;

    bool moving = m_speed >= 180.0f;
    if (!moving && m_moving) {
        boost::shared_ptr<EffectElement> stopped = m_effects[EFFECT_MOVING].lock();

        if (stopped.get() != 0) {
            stopped->ClearFlags(Effect::System::ELEMENT_ACTIVE);
            stopped.reset();
        }
    }
    m_moving = moving;

    m_previousPosition = m_charInfo->m_position;
}

void SetBKTank::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
    if (m_target.get() != 0) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

bool SetBKTank::IsFinished() {
    return m_flags.Test(FLAG_FINISHED);
}

void SetBKTank::UnkSlot7() {}

void SetBKTank::UnkSlot8() {}

void SetBKTank::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = Vector3(0.0f, 1.0f, 0.0f);
    param.m_speed = 1.0f;
    param.m_damage = 1.0f;
}

void SetBKTank::OnHitAfter(AttackCallbackParam &param) {}

void SetBKTank::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (m_hitTimer > 0.0f) {
        return;
    }

    if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
        if ((attack->m_kindFlags &
             (ATTACK_KIND_JUMP | ATTACK_KIND_HOMING_ATTACK | ATTACK_KIND_CHAOS_BLAST |
              ATTACK_KIND_VEHICLE | ATTACK_KIND_BULLET | ATTACK_KIND_STICK | ATTACK_KIND_LASER |
              ATTACK_KIND_EXPLOSION)) == 0) {
            return;
        }

        if (attack->m_kindFlags & (ATTACK_KIND_JUMP | ATTACK_KIND_HOMING_ATTACK)) {
            if (++m_jumpHomingHits >= 3) {
                m_target->ClearFlags(Target::Status::Enabled);
                return;
            }
        }

        float previousHealth = m_health;

        m_health -= param.m_damage;
        m_hitTimer = 0.05f;
        m_damageTimer = 2.0f;

        if (149.98999f < m_health) {
            m_effects[EFFECT_BARRIER_HIT] =
                PlayStageEffect(&param.m_point, &param.m_normal, STAGE_EFFECT_TANK_BARRIAR_BRK);
            /* The effect manager is fetched and not used. */
            Effect::PJS::EffectManagerPJS::Instance();
            AudioManager::Instance()->Play(SE_Z1080_BKTANK4, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else if (50.0f < m_health) {
            m_effects[EFFECT_BARRIER_HIT_RED] =
                PlayStageEffect(&param.m_point, &param.m_normal, STAGE_EFFECT_TANK_BARRIAR_BRK_RED);
            AudioManager::Instance()->Play(SE_Z1080_BKTANK4, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else {
            m_effects[EFFECT_HIT] =
                PlayStageEffect(&param.m_point, &param.m_normal, STAGE_EFFECT_BREAK_EFFECT_1);
            AudioManager::Instance()->Play(SE_Z1082_BKTANK6, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }

        if (!m_barrierShown) {
            if (149.98999f < m_health) {
                m_barrierShown = true;
                m_effects[EFFECT_BARRIER] = PlayStageEffect(GetNodeMatrix(), STAGE_EFFECT_BARIIAR);
            } else if (50.0f < m_health) {
                m_barrierShown = true;
                m_effects[EFFECT_BARRIER_RED] =
                    PlayStageEffect(GetNodeMatrix(), STAGE_EFFECT_BARIIAR_RED);
            }
        } else if (149.98999f < previousHealth && m_health <= 149.98999f) {
            boost::shared_ptr<EffectElement> effect = m_effects[EFFECT_BARRIER].lock();

            if (effect.get() != 0) {
                effect->RequestStop();
                effect.reset();
            }
            m_effects[EFFECT_BARRIER_RED] =
                PlayStageEffect(GetNodeMatrix(), STAGE_EFFECT_BARIIAR_RED);
        } else if (50.0f < previousHealth && m_health <= 50.0f) {
            boost::shared_ptr<EffectElement> effect = m_effects[EFFECT_BARRIER_RED].lock();

            if (effect.get() != 0) {
                effect->RequestStop();
                effect.reset();
            }
            m_effects[EFFECT_BARRIER_BREAK] =
                PlayStageEffect(GetNodeMatrix(), STAGE_EFFECT_TANK_BARRIAR_BRK_BIG);
            AudioManager::Instance()->Play(SE_Z1081_BKTANK5, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }

        if (m_health > 0.0f) {
            param.m_result = ATTACK_RESULT_DAMAGED;
        } else {
            param.m_result = ATTACK_RESULT_DESTROYED;
        }
    }
}

void SetBKTank::StartCrashEffect() {
    if (m_model.get() != 0) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(1);

        if (partInfo != 0) {
            ResourceManager *resources = ResourceManager::Instance();
            EffectCrash3DRParams parameters(m_charInfo, 0);

            parameters.speed = 2.0f;
            parameters.clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            parameters.playsEffects = 1;
            parameters.time = 150;
            SetEffectCrash3D_R(&parameters);
        }
    }
    AudioManager::Instance()->Play(SE_Z1083_BKTANK7, &m_charInfo->m_position, 0,
                                   SE_OPTION_POSITION);
}

void SetBKTank::SetStage(Stage stage) {
    switch (stage) {
    case STAGE_BARRIER_BROKEN: {
        m_charCollision.reset();

        boost::weak_ptr<CharaColliBase> colliRef = m_model->GetCollision(0);
        boost::shared_ptr<CharaColliBase> colli = colliRef.lock();

        if (colli.get() != 0) {
            boost::weak_ptr<CharaColliAttack> attackRef =
                CharaColliManagerSingleton::Instance()->GetAttack(colli);

            if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
                attack->SetDamageCallback(
                    ATTACK_LEVEL_1, AttackCallback(boost::bind(&SetBKTank::OnDamage, this, _1)));
            }
        }
        Vibration::StartWithPos(8, &m_charInfo->m_position, Vibration::PAD_ALL);
        break;
    }

    case STAGE_DESTROYED: {
        boost::shared_ptr<EffectElement> effect;

        StartCrashEffect();
        m_model->ReleaseAllMotions();
        m_model->DeleteAllModels();

        effect = m_effects[EFFECT_MOVING].lock();
        if (effect.get() != 0) {
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
            effect.reset();
        }
        effect = m_effects[EFFECT_HOVER].lock();
        if (effect.get() != 0) {
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
            effect.reset();
        }
        effect = m_effects[EFFECT_ALWAYS].lock();
        if (effect.get() != 0) {
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
            effect.reset();
        }
        Vibration::StartWithPos(8, &m_charInfo->m_position, Vibration::PAD_ALL);
        break;
    }
    }
}

void SetBKTank::OnCommand(CharCommand &command) {}

} // namespace BKTank

/* The controller of the current SetBKTank (name inferred).
 * Matching workaround: defined here rather than at the top of the file. The original's .sbss has
 * it (USA (GUPE8P) 0x805F0B24) after the three one-byte objects that the boost function code
 * emitted for Initialize uses (0x805F0B18-0x805F0B20) and before the one of the shared_ptr
 * constructor that CreateController uses (0x805F0B28); defined at the top it comes before them.
 * Revisit if the original order of the file's definitions is found. */
static BKTankController::Controller *s_controller;

namespace BKTank {

void CreateController() {
    boost::shared_ptr<PathObject> object = boost::shared_ptr<PathObject>(new SetBKTank());

    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::CharaColli);

    s_controller = new BKTankController::Controller(parent, object);
}

void DestroyController() {
    if (s_controller != 0) {
        delete s_controller;
        s_controller = 0;
    }
}

void ResumeController() {}

void RestartController() {
    if (s_controller != 0) {
        delete s_controller;
        s_controller = 0;
    }
    CreateController();
}

Matrix34 SetBKTank::GetNodeMatrix() {
    boost::weak_ptr<_stMtnPlayWork> motion = m_model->GetMotionPlayWork(0);

    if (!motion.expired()) {
        /* The locked pointer is released before the call, as in the original. */
        _stMtnPlayWork *work = motion.lock().get();
        MotionTransform *transform = stMtnGetNodeTransform(work, 10);
        Matrix34 matrix;

        MotionMatrixToMatrix34(&matrix, &transform->matrix);
        return matrix;
    }
    return g_identityMatrix;
}

/* The descriptor's load hook: adds the model file to the list of resources to load (name and
 * namespace placement inferred). */
void Initialize() {
    RequestResource("BKTANK.BIN", REQUEST_BIN);
}

/* The descriptor's unload hook (name and namespace placement inferred). */
void Finalize() {}

boost::weak_ptr<CharInfo> SetBKTank::GetCharInfo() {
    return m_charInfo;
}

} // namespace BKTank

GadgetTypeInfo g_bkTankGadgetTypeInfo = {
    "BK_TANK", BKTank::Initialize, BKTank::Finalize, 0, 0, 0, 0x898, 1, 0x80, 10, 0,
};
