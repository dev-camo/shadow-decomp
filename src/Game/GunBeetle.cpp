/* GunBeetle, the GUN_BEETLE enemy, and its base GunBeetleBase (class names from RTTI); original
 * filename unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/GunBeetle.h"
#include "Game/EnemyRender.h"
#include "Game/EnemyEffect.h"
#include "Game/EnemyWeapon.h"
#include "Game/CharaColliAttack.h"
#include "Game/Gadget.h"
#include "Game/GadgetParamCursor.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/ResourceManager.h"
#include "Game/EnemyModel.h"
#include "Game/EnemyMotionId.h"
#include "Game/fn_80209B58.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/TaskManager.h"

/* Weapon mounts and firing intervals, and the EnemyWeapon kind, by WeaponType (0-4).
 * Weapon::Kind::None means no weapon object. Type 2 is the spark type: its record holds the spark
 * time. Type 4 gets no weapon record at all (setup and reset skip it). */
static const UnkGunBeetleWeaponType_804C9C70 s_weaponTypes[5] = {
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

/* Display parts by BodyType (TYPE_A, TYPE_B). */
const EnemyModelPartDesc s_beetleParts[2][2] = {
    {{3, -1}, {4, 2000}},
    {{5, -1}, {6, 2000}},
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

inline UnkGunBeetleWeapon_80194C84::UnkGunBeetleWeapon_80194C84(
    const boost::weak_ptr<CharInfo> &owner, int weaponType) {
    m_type = &s_weaponTypes[weaponType];
    m_state = 0;
    if (s_weaponKinds[weaponType] != Weapon::Kind::None) {
        m_weapon = new EnemyWeapon(owner, s_weaponKinds[weaponType]);
    } else {
        m_weapon = 0;
    }
    m_frame = 0;
    m_firing = false;
    m_timer = 0.0f;
    m_sparkTime = 0.0f;
}

UnkGunBeetleWeapon_80194C84 *
UnkGunBeetleWeapon_80194C84::Create(const boost::weak_ptr<CharInfo> &owner, int weaponType) {
    return new UnkGunBeetleWeapon_80194C84(owner, weaponType);
}

UnkParams_80145B58::UnkParams_80145B58(const Vector3 &vector0, const Vector3 &vector1, float arg2,
                                       bool arg3)
    : field_0x0(vector0), field_0xC(vector1), field_0x18(arg2), field_0x1C(4.0f), field_0x20(arg3) {
}

void UnkGunBeetleWeapon_80194C84::Update(float dt) {
    static Matrix34 s_matrix;
    if (m_frame != 0) {
        s_matrix.SetIdentity();
        s_matrix.Translate(m_type->offsetX, m_type->offsetY, 0.0f);
        s_matrix *= *m_frame;
        if (m_weapon != 0) {
            m_weapon->SetPoseFromMatrix(&s_matrix);
            m_weapon->Update(dt);
        }
    }
    switch (m_state) {
    case 0:
        if (m_firing) {
            m_timer = 0.5f;
            m_state = 1;
        }
        break;
    case 1:
        if (!m_firing) {
            m_state = 0;
        }
        if ((m_timer -= dt) < 0.0f) {
            m_timer = 0.0f;
            m_state = 2;
        }
        break;
    case 2:
        if (!m_firing) {
            m_state = 0;
        }
        if ((m_timer -= dt) < 0.0f) {
            m_timer = m_type->interval;
            EnemyWeapon *weapon = m_weapon;
            if (weapon != 0) {
                weapon->field_0x0 = 0;
                weapon->Shoot();
            } else {
                UnkParams_80145B58 params(GetMatrixTranslation(s_matrix), g_zeroVector, m_sparkTime,
                                          false);
                params.field_0x0 = GetMatrixTranslation(s_matrix);
                SpawnThrowBomb(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), 0, &params);
                AudioManager::Instance()->Play(SE_EN055_KUMIBOMB, &params.field_0x0, 0,
                                               SE_OPTION_POSITION);
            }
        }
        break;
    }
}

UnkGunBeetleSetData_801949C0::UnkGunBeetleSetData_801949C0()
    : bodyType(0), weaponType(0), sparkDischarge(2.0f), sparkWait(2.0f) {}

GunBeetleBase::GunBeetleBase() : FlyerCommonBase(ENEMY_GUN_BEETLE), m_weapon(0) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_status->SetPushOutEnabled(false);
    m_sparkState = 0;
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
    if (m_sparkState == 2 && !param->m_attacker.expired()) {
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
    unsigned int boneId = resources->GetBoneId(key, 9);
    u32 motionId = resources->GetMotionId(key, 12);
    m_render = EnemyRender::Create(key, EnemyModelDesc(s_beetleParts[m_setData.bodyType], 2),
                                   boneId, motionId);
}

/* Creates the weapon record as the reset does, for every WeaponType except 4. For the spark type
 * (2), Create's result is dereferenced without a null check, here and in the reset, as in the
 * original (an allocation failure would crash in both places). */
void GunBeetleBase::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    if (m_setData.weaponType != 4) {
        m_weapon = UnkGunBeetleWeapon_80194C84::Create(boost::weak_ptr<CharInfo>(GetCharInfo()),
                                                       m_setData.weaponType);
        if (m_setData.weaponType == 2) {
            m_weapon->m_sparkTime = m_setData.sparkDischarge;
        }
    }
}

/* Aims and runs the weapon, keeps the flying sound playing and, for ActionType 1, alternates
 * between waiting SparkWait seconds and discharging (effect 0x7E at frame 1000, SE_EN058_KUMISPARK)
 * for SparkDischarge seconds. */
void GunBeetleBase::UpdateDisplay(float dt) {
    EnemyDispCommon::UpdateDisplay(dt);
    if (m_weapon != 0) {
        m_weapon->m_frame = m_enemy->m_display->GetNodeMatrix(0xBB8);
        m_weapon->SetAlpha(GetAlpha());
        m_weapon->Update(dt);
    }
    if (m_flySound.m_owner == 0) {
        m_flySound = PlayLoopSound(SE_EN054_KUMIFLYING);
    }
    if (m_setData.actionType != 1) {
        return;
    }
    switch (m_sparkState) {
    case 0:
        m_sparkTimer = m_setData.sparkWait;
        m_sparkState = 1;
        // fall through: the first wait starts counting in the same frame
    case 1:
        if ((m_sparkTimer -= dt) < 0.0f) {
            m_sparkState = 2;
            m_sparkTimer = m_setData.sparkDischarge;
            m_enemy->m_status->SetAttackStrength(ATTACK_LEVEL_4);
            Matrix34 *frame = GetNodeMatrix(1000);
            m_effect = LaunchEnemyEffectFollowingMatrix(frame, 0x7E);
            if (boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock()) {
                effect->ClearFlags(Effect::System::ELEMENT_PAUSED);
            }
            if (m_sparkSound.m_owner == 0) {
                m_sparkSound = PlayLoopSound(SE_EN058_KUMISPARK);
            }
        }
        break;
    case 2:
        if ((m_sparkTimer -= dt) < 0.0f) {
            m_sparkState = 1;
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
    if (m_setData.weaponType != 4) {
        m_weapon = UnkGunBeetleWeapon_80194C84::Create(boost::weak_ptr<CharInfo>(GetCharInfo()),
                                                       m_setData.weaponType);
        if (m_setData.weaponType == 2) {
            m_weapon->m_sparkTime = m_setData.sparkDischarge;
        }
    }
    if (m_setData.bodyType != previousBodyType) {
        CreateRender();
    }
}

void GunBeetleBase::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    fn_80193790(&m_setData);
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

void GunBeetleBase::fn_80183AD4() {
    if (m_weapon != 0) {
        m_weapon->m_firing = true;
    }
}

void GunBeetleBase::fn_80183A58() {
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

bool GunBeetleBase::fn_80183AC4() {
    return m_setData.actionType == 2;
}
