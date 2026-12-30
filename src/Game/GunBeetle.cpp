/* GunBeetle, the GUN_BEETLE enemy, and its base GunBeetleBase (class names from RTTI); original
 * filename unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/GunBeetle.h"
#include "Game/CommonEffectId.h"
#include "Game/EnemyFile.h"
#include "Game/EnemyRender.h"
#include "Game/EnemyEffect.h"
#include "Game/EnemyWeapon.h"
#include "Game/CharaColliAttack.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/ResourceManager.h"
#include "Game/EnemyModel.h"
#include "Game/EnemyMotionId.h"
#include "Game/EnemyNode.h"
#include "Game/ThrowBomb.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/TaskManager.h"

/* The parameters and the weapon kinds of the weapon types, by GunBeetleWeapon::Type. TYPE_BOMB has
 * no weapon kind because its bombs are ThrowBombs. The entries of TYPE_NONE are not used: setup and
 * reset create no weapon for it. */
static const GunBeetleWeaponParam s_weaponParams[5] = {
    {0.0f, -3.0f, 0.15f}, {0.6f, -2.3f, 1.5f}, {0.0f, 0.0f, 5.0f},
    {0.0f, 0.0f, 0.15f},  {0.0f, 0.0f, 0.0f},
};
static const Weapon::Kind::Id s_weaponKinds[5] = {Weapon::Kind::AutoRifle,
                                                  Weapon::Kind::RocketLauncher4, Weapon::Kind::None,
                                                  Weapon::Kind::SubMachineGun, Weapon::Kind::None};

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_waitMotions[2] = {
    {BEETLEBOMB_FLY, -1, -1, 30, MOTION_ONCE},
    {BEETLEBOMB_FLY, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_cautionMotions[1] = {
    {BEETLEBOMB_FLY, -1, -1, 90, MOTION_ONCE},
};
const MotionSequenceEntry s_damageMotions[1] = {
    {BEETLEBOMB_DAMAGE, -1, -1, 0, MOTION_ONCE},
};
const MotionSequence s_motionSequences[3] = {
    {s_waitMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_cautionMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_damageMotions, 1, NEXT_SEQUENCE_DEFAULT},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 3};

/* The parts of the model, by BodyType. */
const EnemyModelPartDesc s_beetleParts[2][2] = {
    {{GunBeetleFile::BEETLEBOMB_DFF, -1},
     {GunBeetleFile::BEETLEBOMBLIGHT_DFF, GunBeetleNode::BODY}},
    {{GunBeetleFile::BEETLEGOLD_DFF, -1},
     {GunBeetleFile::BEETLEGOLDLIGHT_DFF, GunBeetleNode::BODY}},
};

const char *GetGunBeetleParamLabel(GadgetParamCursor *cursor);

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetGunBeetleParamLabel, 0},
    {PARAM_SINT32, "ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetGunBeetleParamLabel, 0},
    {PARAM_SINT32, "", 0, 0, 8, 0.0f, 0.0f, 0.0f, GetGunBeetleParamLabel, 0},
    {PARAM_SINGLE, "FloatWidth", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetGunBeetleParamLabel, 0},
    {PARAM_SINGLE, "AttackStart", 0, 0, 0, 0.4f, 0.0f, 1.0f, GetGunBeetleParamLabel, 0},
    {PARAM_SINGLE, "AttackEnd", 0, 0, 0, 0.6f, 0.0f, 1.0f, GetGunBeetleParamLabel, 0},
    {PARAM_SINT32, "PathMirror", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "BodyType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "WeaponType", 0, 0, 4, 0.0f, 0.0f, 0.0f, GetGunBeetleParamLabel, 0},
    {PARAM_SINGLE, "SparkDischarge", 0, 0, 0, 2.0f, 0.0f, 65536.0f, GetGunBeetleParamLabel, 0},
    {PARAM_SINGLE, "SparkWait", 0, 0, 0, 2.0f, 0.0f, 65536.0f, GetGunBeetleParamLabel, 0},
    {PARAM_END},
};

/* Descriptor for the "GUN_BEETLE" gadget type (name inferred). */
GadgetTypeInfo g_gunBeetleGadgetTypeInfo = {
    "GUN_BEETLE",
    GunBeetle::Initialize,
    GunBeetle::Finalize,
    GunBeetle::Create,
    0,
    0,
    0x65,
    2,
    0,
    5,
    s_paramInfo,
};

const char *GunBeetle::s_name = "GunBeetle";

inline GunBeetleWeapon::GunBeetleWeapon(const boost::weak_ptr<CharInfo> &owner, Type type) {
    m_param = &s_weaponParams[type];
    m_state = STATE_IDLE;
    if (s_weaponKinds[type] != Weapon::Kind::None) {
        m_weapon = new EnemyWeapon(owner, s_weaponKinds[type]);
    } else {
        m_weapon = 0;
    }
    m_frame = 0;
    m_firing = false;
    m_timer = 0.0f;
    m_fuseTime = 0.0f;
}

GunBeetleWeapon *GunBeetleWeapon::Create(const boost::weak_ptr<CharInfo> &owner, Type type) {
    return new GunBeetleWeapon(owner, type);
}

void GunBeetleWeapon::Update(float dt) {
    static Matrix34 s_matrix;
    if (m_frame != 0) {
        s_matrix.SetIdentity();
        s_matrix.Translate(m_param->offsetX, m_param->offsetY, 0.0f);
        s_matrix *= *m_frame;
        if (m_weapon != 0) {
            m_weapon->SetPoseFromMatrix(&s_matrix);
            m_weapon->Update(dt);
        }
    }
    switch (m_state) {
    case STATE_IDLE:
        if (m_firing) {
            m_timer = 0.5f;
            m_state = STATE_DELAY;
        }
        break;
    case STATE_DELAY:
        if (!m_firing) {
            m_state = STATE_IDLE;
        }
        if ((m_timer -= dt) < 0.0f) {
            m_timer = 0.0f;
            m_state = STATE_FIRE;
        }
        break;
    case STATE_FIRE:
        if (!m_firing) {
            m_state = STATE_IDLE;
        }
        if ((m_timer -= dt) < 0.0f) {
            m_timer = m_param->interval;
            EnemyWeapon *weapon = m_weapon;
            if (weapon != 0) {
                weapon->m_aimAtPlayer = false;
                weapon->Shoot();
            } else {
                ThrowBombParam params(GetMatrixTranslation(s_matrix), g_zeroVector, m_fuseTime,
                                      false);
                params.position = GetMatrixTranslation(s_matrix);
                SpawnThrowBomb(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy),
                               ThrowBomb::KIND_STANDARD, &params);
                AudioManager::Instance()->Play(SE_EN055_KUMIBOMB, &params.position, 0,
                                               SE_OPTION_POSITION);
            }
        }
        break;
    }
}

GunBeetleSetData::GunBeetleSetData()
    : bodyType(0), weaponType(0), sparkDischarge(2.0f), sparkWait(2.0f) {}

GunBeetleBase::GunBeetleBase() : FlyerCommonBase(ENEMY_GUN_BEETLE), m_weapon(0) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_status->SetPushOutEnabled(false);
    m_sparkState = SPARK_STATE_START;
    m_sparkTimer = 0.0f;
}

GunBeetleBase::~GunBeetleBase() {
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
    boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
    if (m_flySound.m_owner != 0) {
        m_flySound.Stop();
    }
    if (m_sparkSound.m_owner != 0) {
        m_sparkSound.Stop();
    }
}

/* While discharging, an attack whose attack object still exists and that is not a Chaos Blast has
 * no effect and gets no result. */
void GunBeetleBase::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param) {
    if (m_sparkState == SPARK_STATE_DISCHARGE && !param->m_attacker.expired()) {
        u32 chaosBlast = param->m_attacker.lock()->m_kindFlags & ATTACK_KIND_CHAOS_BLAST;
        if (chaosBlast == 0) {
            return;
        }
    }
    EnemyStatusCommon::OnDamage(param);
}

ScoreId GunBeetleBase::GetScoreId() {
    return m_setData.bodyType == 0 ? SCORE_GUN_BEETLE : SCORE_GUN_BEETLE_G;
}

/* Drops the weapon (with a push forward when the type has a weapon object) when the enemy is
 * destroyed. */
void GunBeetleBase::OnDeath() {
    EnemyStatusCommon::OnDeath();
    if (m_weapon != 0) {
        if (s_weaponKinds[m_setData.weaponType] != Weapon::Kind::None) {
            Vector3 velocity = RotateY(Vector3(0.0f, 0.0f, 5.0f), GetRotation().y);
            if (m_weapon->m_weapon != 0) {
                m_weapon->m_weapon->Drop(velocity);
            }
        }
        delete m_weapon;
        m_weapon = 0;
    }
}

void GunBeetleBase::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, GunBeetleFile::BEETLEBOMB_BON);
    u32 motionId = resources->GetMotionId(key, GunBeetleFile::GUNBEETLE_MTP);
    m_render = EnemyRender::Create(key, EnemyModelDesc(s_beetleParts[m_setData.bodyType], 2),
                                   boneId, motionId);
}

/* Creates the weapon as the reset does, for every WeaponType except TYPE_NONE. For TYPE_BOMB,
 * Create's result is dereferenced without a null check, here and in the reset, as in the original
 * (an allocation failure would crash in both places). */
void GunBeetleBase::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    if (m_setData.weaponType != GunBeetleWeapon::TYPE_NONE) {
        m_weapon =
            GunBeetleWeapon::Create(boost::weak_ptr<CharInfo>(GetCharInfo()),
                                    static_cast<GunBeetleWeapon::Type>(m_setData.weaponType));
        if (m_setData.weaponType == GunBeetleWeapon::TYPE_BOMB) {
            m_weapon->m_fuseTime = m_setData.sparkDischarge;
        }
    }
}

/* Aims and runs the weapon, keeps the flying sound playing and, for ACTION_SPARK, alternates
 * between waiting SparkWait seconds and discharging (COMMON_EFFECT_GUN_THUNDER at the root,
 * SE_EN058_KUMISPARK) for SparkDischarge seconds. */
void GunBeetleBase::UpdateDisplay(float dt) {
    EnemyDispCommon::UpdateDisplay(dt);
    if (m_weapon != 0) {
        m_weapon->m_frame = m_enemy->m_display->GetNodeMatrix(GunBeetleNode::BOMB);
        m_weapon->SetAlpha(GetAlpha());
        m_weapon->Update(dt);
    }
    if (m_flySound.m_owner == 0) {
        m_flySound = PlayLoopSound(SE_EN054_KUMIFLYING);
    }
    if (m_setData.actionType != ACTION_SPARK) {
        return;
    }
    switch (m_sparkState) {
    case SPARK_STATE_START:
        m_sparkTimer = m_setData.sparkWait;
        m_sparkState = SPARK_STATE_WAIT;
        // fall through: the first wait starts counting in the same frame
    case SPARK_STATE_WAIT:
        if ((m_sparkTimer -= dt) < 0.0f) {
            m_sparkState = SPARK_STATE_DISCHARGE;
            m_sparkTimer = m_setData.sparkDischarge;
            m_enemy->m_status->SetAttackStrength(ATTACK_LEVEL_4);
            Matrix34 *frame = GetNodeMatrix(GunBeetleNode::ROOT);
            m_effect = LaunchEnemyEffectFollowingMatrix(frame, COMMON_EFFECT_GUN_THUNDER);
            if (boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock()) {
                effect->ClearFlags(Effect::System::ELEMENT_PAUSED);
            }
            if (m_sparkSound.m_owner == 0) {
                m_sparkSound = PlayLoopSound(SE_EN058_KUMISPARK);
            }
        }
        break;
    case SPARK_STATE_DISCHARGE:
        if ((m_sparkTimer -= dt) < 0.0f) {
            m_sparkState = SPARK_STATE_WAIT;
            m_sparkTimer = m_setData.sparkWait;
            m_enemy->m_status->SetAttackStrength(ATTACK_LEVEL_1);
            // The original clears the matrix source before RequestStop clears it again.
            if (boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock()) {
                effect->SetMatrixSource(0);
                effect->RequestStop();
            }
            m_effect.reset();
            if (m_sparkSound.m_owner != 0) {
                m_sparkSound.Stop();
            }
        }
        break;
    }
}

/* Rereads the placement, then recreates the weapon for the WeaponType and the display parts when
 * the BodyType changed. */
void GunBeetleBase::ResetFromSetData(SetAdapter *owner) {
    int previousBodyType = m_setData.bodyType;
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
    if (m_setData.weaponType != GunBeetleWeapon::TYPE_NONE) {
        m_weapon =
            GunBeetleWeapon::Create(boost::weak_ptr<CharInfo>(GetCharInfo()),
                                    static_cast<GunBeetleWeapon::Type>(m_setData.weaponType));
        if (m_setData.weaponType == GunBeetleWeapon::TYPE_BOMB) {
            m_weapon->m_fuseTime = m_setData.sparkDischarge;
        }
    }
    if (m_setData.bodyType != previousBodyType) {
        CreateRender();
    }
}

void GunBeetleBase::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    ApplySetData(&m_setData);
}

void GunBeetleBase::CheckAppearance() {
    FlyerCommonBase::CheckAppearance();
    if (!HasAppeared()) {
        if (m_weapon != 0 && m_weapon->m_weapon != 0) {
            m_weapon->m_weapon->Hide();
        }
    } else {
        if (m_weapon != 0 && m_weapon->m_weapon != 0) {
            m_weapon->m_weapon->Show();
        }
    }
}

void GunBeetleBase::StartAttack() {
    if (m_weapon != 0) {
        m_weapon->m_firing = true;
    }
}

void GunBeetleBase::StopAttack() {
    if (m_weapon != 0) {
        m_weapon->m_firing = false;
    }
}

float GunBeetleBase::GetMaxHp() const {
    if (m_setData.bodyType == 0) {
        return 2.0f;
    }
    return 4.0f;
}

int GunBeetleBase::GetWaitMotion() const {
    return MOTION_WAIT;
}

int GunBeetleBase::GetMoveMotion() {
    return GetWaitMotion();
}

int GunBeetleBase::GetFallMotion() {
    return GetWaitMotion();
}

int GunBeetleBase::GetCautionMotion() const {
    return MOTION_CAUTION;
}

int GunBeetleBase::GetAttackMotion() {
    return GetWaitMotion();
}

int GunBeetleBase::GetDamageMotion() const {
    return MOTION_DAMAGE;
}

int GunBeetleBase::GetDeadMotion() const {
    return MOTION_DAMAGE;
}

/* Label callback of the table's AppearType to AttackEnd, WeaponType, SparkDischarge and SparkWait
 * entries (name inferred): returns an empty label. */
const char *GetGunBeetleParamLabel(GadgetParamCursor *cursor) {
    return "";
}

GunBeetle::GunBeetle(Task *parent, SetAdapter *owner)
    : EnemyTemplate<GunBeetleBase, GunBeetleAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

GunBeetle::~GunBeetle() {}

void GunBeetle::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_GUN_BEETLE, new ResourceOneFile("enemy/GunBeetleData.one", false));
}

void GunBeetle::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_GUN_BEETLE);
}

void GunBeetle::Create(SetAdapter *owner) {
    new GunBeetle(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

bool GunBeetleBase::CanAttack() {
    return m_setData.actionType == ACTION_ATTACK;
}
