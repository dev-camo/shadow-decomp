/* The BAGunShip gadget (class described in Game/BAGunShip.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to the attack object and to the probe are boost::function objects built
 * with boost::bind(&BAGunShip::method, this, _1); their manager, invoker and copy functions come
 * from the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/BAGunShip.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/GadgetUtility.h"
#include "Game/SwitchManager.h"
#include "Game/Bullet.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/ScatteringWeapon.h"
#include "Game/MotionControl.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

static const char *s_modelFile = "BAGUNSHIP.BIN";
static const char *s_crashFile = "DM0000GUNSHIPBRK.DFF";

/* Nothing in this file reads this value. That it is a length is inferred: the BDHologram file has
 * the same one as the default of its parameter "distance". */
static const float s_unusedValue = MetersToUnits(50.0f);

namespace BAGunShip {

const char *BAGunShip::s_name = "BAGunShip";

BAGunShip::BAGunShip(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BA_GUN_SHIP, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();
    m_motion = m_model->GetMotionPlayWork(0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo), 0);
    m_model->DisableCollision(0, -1);

    boost::weak_ptr<CharaColliAttack> attackWeak = m_model->CreateAttack(0);

    if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&BAGunShip::OnDamage, this, _1));
    }

    {
        Vector3 offset(0.0f, 0.0f, 0.0f);
        Angle3 rotation(ToRadians(90.0f), 0.0f, 0.0f);
        boost::shared_ptr<CharaColliBase> probe =
            CharaColliManagerSingleton::Instance()->CreateCylinder(
                m_charInfo, m_params.height, m_params.radius, 0x40100, CULLING_GROUP_TRIGGER, 0,
                offset, rotation, ROTATE_ORDER_XYZ);

        m_charCollision = CreateGadgetCharCollision(probe);
        m_charCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&BAGunShip::OnHit, this, _1));
    }

    GadgetUtility::FrameSearch search;

    search.id = 7;
    search.frame = 0;
    m_model->ForAllParts(GadgetUtility::FindFrame, &search);
    m_muzzleFrame = search.frame;

    if (m_model.get() != 0) {
        m_particleCtrl = CreateGadgetParticleCtrl();

        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }

    m_target = Target::Create(Target::Status::Weapon);
    m_target->ClearFlags(Target::Status::Enabled);
    UpdateModelMatrix();
}

BAGunShip::~BAGunShip() {
    Target::Release(m_target);
}

void BAGunShip::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_charCollision.get() != 0) {
        m_charCollision->Update(dt);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }

    m_hitTimer -= dt;
    if (m_hitTimer < 0.0f) {
        m_hitTimer = 0.0f;
    }
    m_shotTimer -= dt;
    if (m_shotTimer < 0.0f) {
        m_shotTimer = 0.0f;
    }

    if (m_gunFlags.Test(FLAG_ENGINE_SOUND)) {
        AudioManager::Instance()->Play(SE_Z9047_BASHIP_FLYING_LP, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
    }

    switch (m_state) {
    case STATE_INIT:
        if (m_comId > 0) {
            if (SwitchManager::Instance()->GetState(m_comId) == 1) {
                m_state = STATE_WAIT_TRIGGER;
            }
        } else {
            m_state = STATE_WAIT_TRIGGER;
        }

        if (!m_model->IsHidden()) {
            m_model->Hide();
            /* The original does not check m_particleCtrl here. */
            m_particleCtrl->Hide();
        }

        /* The original rebuilds the object on every update in this state. */
        {
            SetGenerator::ManagerParams params;

            params.comId = m_params.comId;
            params.num = m_params.num;
            params.delay = m_params.delay;
            m_generatorManager = SetGenerator::CreateManager(params);
        }
        break;
    case STATE_DESCENDING:
        if (m_model->IsHidden()) {
            m_timer -= dt;

            if (m_timer <= 0.0f) {
                m_model->Show();
                m_model->EnableCollision(0, -1);
                /* The original does not check m_particleCtrl for this call. */
                m_particleCtrl->Show();

                if (m_particleCtrl.get() != 0) {
                    m_particleCtrl->PlayRef(-1);
                    m_particleCtrl->PlayRefExternal(-1);
                }

                AudioManager::Instance()->Play(SE_Z9046_BASHIP_WARP, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                m_gunFlags.Set(FLAG_ENGINE_SOUND);
                m_target->SetFlags(Target::Status::Enabled);
            }
        }

        if (!m_motion.expired()) {
            if (boost::shared_ptr<_stMtnPlayWork> motion = m_motion.lock()) {
                if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                    if (m_gunFlags.Test(FLAG_NO_TIME_LIMIT)) {
                        m_state = STATE_STAY;
                    } else {
                        m_state = STATE_STAY_TIMED;
                    }

                    m_model->RequestMotion(0, 2);

                    if (m_generatorManager.get() != 0) {
                        m_generatorManager->Enable();
                    }

                    m_timer = m_params.second;
                }
            }
        }
        break;
    case STATE_WAIT_TRIGGER:
        break;
    case STATE_STAY_TIMED:
        m_timer -= dt;

        if (m_timer <= 0.0f) {
            m_model->RequestMotion(0, 3);
            m_state = STATE_ASCENDING;

            if (m_generatorManager.get() != 0) {
                m_generatorManager->Disable();
            }
        } else if (m_gunFlags.Test(FLAG_ATTACK)) {
            if (m_shotTimer <= 0.0f) {
                m_shotTimer = Shoot();
                m_gunFlags.Reset(FLAG_CHARGE_EFFECT);
            } else if (m_shotTimer <= 1.0f) {
                if (!m_gunFlags.Test(FLAG_CHARGE_EFFECT)) {
                    m_gunFlags.Set(FLAG_CHARGE_EFFECT);
                    if (m_particleCtrl.get() != 0) {
                        m_particleCtrl->PlayRef(1);
                    }
                }
            }
        }
        break;
    case STATE_STAY:
        /* The same shots as in STATE_STAY_TIMED. */
        if (m_gunFlags.Test(FLAG_ATTACK)) {
            if (m_shotTimer <= 0.0f) {
                m_shotTimer = Shoot();
                m_gunFlags.Reset(FLAG_CHARGE_EFFECT);
            } else if (m_shotTimer <= 1.0f) {
                if (!m_gunFlags.Test(FLAG_CHARGE_EFFECT)) {
                    m_gunFlags.Set(FLAG_CHARGE_EFFECT);
                    if (m_particleCtrl.get() != 0) {
                        m_particleCtrl->PlayRef(1);
                    }
                }
            }
        }
        break;
    case STATE_ASCENDING:
        if (!m_motion.expired()) {
            if (boost::shared_ptr<_stMtnPlayWork> motion = m_motion.lock()) {
                if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                    m_state = STATE_GONE;
                    m_gunFlags.Reset(FLAG_ENGINE_SOUND);
                }
            }
        }
        break;
    case STATE_BROKEN: {
        StartCrashEffect();

        // Copies of the position and rotation are passed: passing the members directly gives a
        // stack frame 16 bytes smaller than the original's.
        Vector3 position = m_charInfo->m_position;
        Angle3 rotation = m_charInfo->m_rotation;
        Vector3 up(0.0f, 1.0f, 0.0f);
        SpawnScatteringWeapon(position, rotation, up, Weapon::Kind::BigBarrel, -1);

        if (m_generatorManager.get() != 0) {
            m_generatorManager->Disable();
        }

        GadgetUtility::StartVibrationWithPos(3, &m_charInfo->m_position);
        Deactivate();
        Finish();
        break;
    }
    case STATE_GONE:
        Deactivate();
        Finish();
        break;
    }

    if (m_generatorManager.get() != 0) {
        m_generatorManager->Update(dt);
    }

    UpdateModelMatrix();
}

void BAGunShip::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model.get() != 0) {
        m_model->UpdateMotion();
    }

    if (m_charCollision.get() != 0) {
        m_charCollision->m_probe->SetSize(m_params.radius, 0.0f, m_params.height, -2);
        m_charCollision->DrawDebug();
    }
}

void BAGunShip::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = STATE_INIT;
    m_timer = 0.0f;
    m_hitTimer = 0.0f;
    m_health = 40.0f;
    m_shotTimer = m_params.interval;

    if (m_params.attack != 0) {
        m_gunFlags.Set(FLAG_ATTACK);
    } else {
        m_gunFlags.Reset(FLAG_ATTACK);
    }

    if (m_params.second <= 0.0f) {
        m_gunFlags.Set(FLAG_NO_TIME_LIMIT);
    } else {
        m_gunFlags.Reset(FLAG_NO_TIME_LIMIT);
    }
}

void BAGunShip::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }

    if (m_target.get() != 0) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

void BAGunShip::OnHit(ColliDetectArgs &args) {
    if (m_state == STATE_WAIT_TRIGGER && IsTouchedByPlayer(args)) {
        m_timer = 1.0f;
        m_state = STATE_DESCENDING;
        m_model->RequestMotion(0, 1);
        UpdateModelMatrix();
    }
}

void BAGunShip::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (m_hitTimer > 0.0f) {
        return;
    }

    if (m_state == STATE_STAY_TIMED || m_state == STATE_STAY) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags &
                 (ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_BULLET | ATTACK_KIND_STICK |
                  ATTACK_KIND_LASER | ATTACK_KIND_EXPLOSION)) == 0) {
                return;
            }

            m_health -= param.m_damage;
            m_hitTimer = 0.5f;

            if (m_health > 0.0f) {
                param.m_result = ATTACK_RESULT_DAMAGED;
                AudioManager::Instance()->Play(SE_Z9049_BASHIP_EXPL1, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            } else {
                param.m_result = ATTACK_RESULT_DESTROYED;
                m_state = STATE_BROKEN;

                if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                    AddScore(attacker, SCORE_DOOM_BA_GUN_SHIP);
                }

                AudioManager::Instance()->Play(SE_Z9050_BASHIP_EXPL2, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        }
    }
}

void BAGunShip::StartCrashEffect() {
    RpClump *clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, s_crashFile));

    if (clump != 0) {
        Vector3 angles(0.0f, 0.0f, 0.0f);
        boost::weak_ptr<_stMtnPlayWork> motion = m_model->GetMotionPlayWork(0);

        if (boost::shared_ptr<_stMtnPlayWork> work = motion.lock()) {
            stMtnGetRotation(work.get(), &angles);
        }

        EffectCrash3DRParams effect(m_charInfo, 0);

        effect.speed = 1.3f;
        effect.rotation.y = angles.y;
        effect.clump = clump;
        effect.playsEffects = 1;
        effect.time = 150;
        effect.groundY = m_charInfo->m_position.y;
        effect.bounce = 0;
        SetEffectCrash3D_R(&effect);
    }
}

float BAGunShip::Shoot() {
    if (m_muzzleFrame != 0) {
        RwMatrix *ltm = RwFrameGetLTM(m_muzzleFrame);
        Vector3 muzzle(ltm->pos.x, ltm->pos.y, ltm->pos.z);
        Vector3 target(0.0f, 0.0f, 0.0f);
        boost::weak_ptr<CharInfo> character = PlayerManager::Instance()->GetPlayer(g_player1Id);

        if (boost::shared_ptr<CharInfo> info = character.lock()) {
            target = info->m_position;
        }

        Vector3 direction = target - muzzle;

        if (direction.y > 0.0f) {
            direction.y = 0.0f;
        }

        Weapon::Bullet::BulletParam params(boost::weak_ptr<CharInfo>(m_charInfo),
                                           Weapon::Bullet::Side::Enemy, muzzle, direction,
                                           Vector3(0.0f, 0.0f, 0.0f));

        Weapon::Bullet::Create(Weapon::Kind::BKBattery, params);
        AudioManager::Instance()->Play(SE_Z9048_BASHIP_SHOT, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
    }

    return m_params.interval;
}

} // namespace BAGunShip

void BAGunShip::BAGunShip::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void BAGunShip::BAGunShip::Finalize() {}

void BAGunShip::BAGunShip::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new BAGunShip(parent, owner);
}

static const char *s_attackLabels[2] = {"attack OFF", "attack ON"};

/* The label callback of the "attack" parameter (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (cursor->m_index == 3) {
        if (cursor->m_value == 0) {
            return s_attackLabels[0];
        }

        return s_attackLabels[1];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "radius", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "height", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "second", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "attack", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "N/A", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "ComId", -1, -1, 255, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "num", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "delay", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "interval", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_baGunShipGadgetTypeInfo = {
    "BA GUNSHIP",
    BAGunShip::BAGunShip::Initialize,
    BAGunShip::BAGunShip::Finalize,
    BAGunShip::BAGunShip::Create,
    0,
    0,
    0x17D4,
    1,
    0,
    10,
    s_paramInfo,
};
