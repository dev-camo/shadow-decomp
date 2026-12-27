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
#include "Game/UnkFrameSearch_80169E8C.h"
#include "Game/SwitchManager.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/ScatteringWeapon.h"
#include "Game/MotionControl.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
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
        attack->m_damageCallback = AttackCallback(boost::bind(&BAGunShip::OnAttack, this, _1));
    }

    {
        Vector3 offset(0.0f, 0.0f, 0.0f);
        UnkRotation3 rotation(ToRadians(90.0f), 0.0f, 0.0f);
        boost::shared_ptr<CharaColliBase> probe =
            CharaColliManagerSingleton::Instance()->CreateCylinder(
                m_charInfo, m_params.height, m_params.radius, 0x40100, CULLING_GROUP_TRIGGER, 0,
                offset, rotation, ROTATE_ORDER_XYZ);

        m_charCollision = CreateGadgetCharCollision(probe);
        m_charCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&BAGunShip::OnHit, this, _1));
    }

    UnkFrameSearch_80169E8C search;

    /* Matching workaround: frame is cleared again after the id is set, although the constructor
     * has cleared it; the original stores 0 to it twice (the second store at USA (GUPE8P)
     * 0x802FFA44, after the store of 7 to the id). Revisit if the original type of the search
     * record or its initialisation is found. */
    search.id = 7;
    search.frame = 0;
    m_model->ForAllParts(fn_80169E8C, &search);
    m_muzzleFrame = search.frame;

    if (m_model.get() != 0) {
        m_particleCtrl = CreateGadgetParticleCtrl();

        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(AddPartToParticleCtrl, &weakParticleCtrl);
    }

    m_object = fn_801E72DC(0x800);
    m_object->ClearFlags(1);
    UpdateModelMatrix();
}

BAGunShip::~BAGunShip() {
    fn_801E7108(m_object);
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

    if (m_gunFlags.Test(3)) {
        AudioManager::Instance()->Play(0x792F, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
    }

    switch (m_state) {
    case 0:
        if (m_comId > 0) {
            if (SwitchManager::Instance()->GetState(m_comId) == 1) {
                m_state = 2;
            }
        } else {
            m_state = 2;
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
    case 1:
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

                AudioManager::Instance()->Play(0x792E, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                m_gunFlags.Set(3);
                m_object->SetFlags(1);
            }
        }

        if (!m_motion.expired()) {
            if (boost::shared_ptr<_stMtnPlayWork> motion = m_motion.lock()) {
                if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                    if (m_gunFlags.Test(2)) {
                        m_state = 4;
                    } else {
                        m_state = 3;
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
    case 2:
        break;
    case 3:
        m_timer -= dt;

        if (m_timer <= 0.0f) {
            m_model->RequestMotion(0, 3);
            m_state = 5;

            if (m_generatorManager.get() != 0) {
                m_generatorManager->Disable();
            }
        } else if (m_gunFlags.Test(0)) {
            if (m_shotTimer <= 0.0f) {
                m_shotTimer = Shoot();
                m_gunFlags.Reset(1);
            } else if (m_shotTimer <= 1.0f) {
                if (!m_gunFlags.Test(1)) {
                    m_gunFlags.Set(1);
                    if (m_particleCtrl.get() != 0) {
                        m_particleCtrl->PlayRef(1);
                    }
                }
            }
        }
        break;
    case 4:
        /* Matching workaround: the shot block of case 3 is written out again here, as the original
         * has its own copy (its two Shoot calls are at USA (GUPE8P) 0x802FED64 and 0x802FEDF0).
         * As an inline member function the block would be emitted out of line (it calls inline
         * functions and the unit builds with -inline level=1), and falling through from case 3
         * shrinks UpdateBody by 0x8C bytes. Revisit if the original's form of the block (a macro
         * or an inline the compiler expands here) is found. */
        if (m_gunFlags.Test(0)) {
            if (m_shotTimer <= 0.0f) {
                m_shotTimer = Shoot();
                m_gunFlags.Reset(1);
            } else if (m_shotTimer <= 1.0f) {
                if (!m_gunFlags.Test(1)) {
                    m_gunFlags.Set(1);
                    if (m_particleCtrl.get() != 0) {
                        m_particleCtrl->PlayRef(1);
                    }
                }
            }
        }
        break;
    case 5:
        if (!m_motion.expired()) {
            if (boost::shared_ptr<_stMtnPlayWork> motion = m_motion.lock()) {
                if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                    m_state = 7;
                    m_gunFlags.Reset(3);
                }
            }
        }
        break;
    case 6: {
        StartCrashEffect();

        // Copies of the position and rotation are passed: passing the members directly gives a
        // stack frame 16 bytes smaller than the original's.
        Vector3 position = m_charInfo->m_position;
        UnkRotation3 rotation = m_charInfo->m_rotation;
        Vector3 up(0.0f, 1.0f, 0.0f);
        SpawnScatteringWeapon(position, rotation, up, 0x10, -1);

        if (m_generatorManager.get() != 0) {
            m_generatorManager->Disable();
        }

        fn_80169B80(3, &m_charInfo->m_position);
        Deactivate();
        Finish();
        break;
    }
    case 7:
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
        m_charCollision->m_probe->SetSize(m_params.radius, -2, 0.0f, m_params.height);
        m_charCollision->DrawDebug();
    }
}

void BAGunShip::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = 0;
    m_timer = 0.0f;
    m_hitTimer = 0.0f;
    m_health = 40.0f;
    m_shotTimer = m_params.interval;

    if (m_params.attack != 0) {
        m_gunFlags.Set(0);
    } else {
        m_gunFlags.Reset(0);
    }

    if (m_params.second <= 0.0f) {
        m_gunFlags.Set(2);
    } else {
        m_gunFlags.Reset(2);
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

    if (m_object.get() != 0) {
        fn_800CCE38(m_object.get(), m_charInfo->m_position);
    }
}

void BAGunShip::OnHit(ColliDetectArgs &args) {
    if (m_state == 2 && IsTouchedByPlayer(args)) {
        m_timer = 1.0f;
        m_state = 1;
        m_model->RequestMotion(0, 1);
        UpdateModelMatrix();
    }
}

void BAGunShip::OnAttack(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (m_hitTimer > 0.0f) {
        return;
    }

    if (m_state == 3 || m_state == 4) {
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
                AudioManager::Instance()->Play(0x7931, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            } else {
                param.m_result = ATTACK_RESULT_DESTROYED;
                m_state = 6;

                if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                    AddScore(attacker, SCORE_DOOM_BA_GUN_SHIP);
                }

                AudioManager::Instance()->Play(0x7932, &m_charInfo->m_position, 0,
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

        UnkParams_80051D10 params(boost::weak_ptr<CharInfo>(m_charInfo), 1, muzzle, direction,
                                  Vector3(0.0f, 0.0f, 0.0f));

        fn_80051C34(0x1D, params);
        AudioManager::Instance()->Play(0x7930, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
    }

    return m_params.interval;
}

} // namespace BAGunShip

void BAGunShip::BAGunShip::Initialize() {
    RequestResource(s_modelFile, REQUEST_BIN);
}

void BAGunShip::BAGunShip::Finalize() {}

void BAGunShip::BAGunShip::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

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
