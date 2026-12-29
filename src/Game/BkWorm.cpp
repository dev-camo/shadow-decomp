/* BkWorm, the BK_WORM enemy (class names from RTTI); original filename unknown. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BkWorm.h"
#include "Game/EnemyRender.h"
#include "Game/AngleConversion.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/EnemyCharInfo.h"
#include "Game/EnemyEffect.h"
#include "Game/Gadget.h"
#include "Game/GadgetParamCursor.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/LockonTarget.h"
#include "Game/PlayerBase.h"
#include "Game/ResourceOneFile.h"
#include "Game/GameState.h"
#include "Game/CameraManager.h"
#include "Game/VibrationRequest.h"
#include "Game/Bullet.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/EnemyModel.h"
#include "Game/ScatteringWeapon.h"
#include "Game/RangeBase.h"
#include "Game/PlayerManager.h"
#include "Game/Random.h"
#include "Game/TaskManager.h"

using Effect::System::EffectElement;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;

/* The model frames (name inferred) each weapon type fires from. */
const int lbl_805F53B0[2] = {0xBCE, 0xBCC};
const int lbl_804C97A8[6] = {0xBCE, 0xBCC, 0xBCD, 0xBD8, 0xBD6, 0xBD7};
const int lbl_805F53B8[2] = {0xBCE, 0xBCD};

const UnkBkWormWeapon_804C97C0 lbl_804C97C0[3] = {
    {lbl_805F53B0, 2, Weapon::Kind::WormShooter},
    {lbl_804C97A8, 6, Weapon::Kind::WideWormShooter},
    {lbl_805F53B8, 2, Weapon::Kind::BigWormShooter},
};

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_805F53C0[1] = {
    {4, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F53C8[1] = {
    {3, 160, 160, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F53D0[1] = {
    {1, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F53D8[1] = {
    {5, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F53E0[1] = {
    {2, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F53E8[1] = {
    {3, -1, -1, 30, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804C97E4[6] = {
    {lbl_805F53C0, 1, -3}, {lbl_805F53D0, 1, -3}, {lbl_805F53C8, 1, -1},
    {lbl_805F53D8, 1, -3}, {lbl_805F53E0, 1, -3}, {lbl_805F53E8, 1, -1},
};
const UnkEnemyParaData_8017B8E4 lbl_805F53F0 = {lbl_804C97E4, 6};

const char *BkWormBase::s_name = "BkWormBase";

/* Each weapon type pairs a clump with its bone file in BkWormData.one. */
const EnemyModelPartDesc s_wormModels[3] = {
    {3, -1},
    {4, -1},
    {5, -1},
};
const int s_wormBoneIndices[3] = {6, 7, 8};

/* All three hole effects pass this upward vector to LaunchAtDirection. The angle conversion sets
 * its length. Events 5 and 10 use "WormHole_0601" (0x293) on stage 601 and "WormHole" (0x85)
 * elsewhere. */
static Vector3 s_holeDirection(0.0f, ToRadians(90.0f), 0.0f);

BkWormBase::BkWormBase() : EnemyWalkerCommon(ENEMY_BK_WORM) {
    SetEnemy(this);
    SetPushOutEnabled(false);
    m_wallCheckEnabled = false;
    field_0x2B0 = RandomRange(8.0f, 12.0f);
}

BkWormBase::~BkWormBase() {
    boost::shared_ptr<EffectElement> effect = m_breathEffect.lock();
    if (effect) {
        effect->SetMatrixSource(0);
        effect->RequestStop();
    }
    for (int i = 0; i < 2; i++) {
        StopHoleEffect(i);
    }
    for (int i = 0; i < 6; i++) {
        field_0x2B4[i].reset();
    }
}

ScoreId BkWormBase::GetScoreId() {
    return SCORE_BK_WORM;
}

void BkWormBase::CheckAppearance() {
    if (m_enemy->IsInBoundary(m_enemy->GetPosition())) {
        SetAppeared(true);
    }
}

void BkWormBase::OnDamage(AttackCallbackParam *param) {
    if (param->m_defenderRange != 0 && param->m_defenderRange->m_id == 0xBBF) {
        EnemyStatusCommon::OnDamage(param);
        return;
    }
    if (!param->m_attacker.expired()) {
        if (param->m_attacker.lock()->m_kindFlags & (ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_VEHICLE |
                                                     ATTACK_KIND_STICK | ATTACK_KIND_EXPLOSION)) {
            EnemyStatusCommon::OnDamage(param);
            return;
        }
    }
    PlaySound(SE_EN037_BKWORMNODMG);
    param->m_result = ATTACK_RESULT_BLOCKED;
}

void BkWormBase::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, s_wormBoneIndices[m_setData.weaponType]);
    u32 motionId = resources->GetMotionId(key, 10);
    m_render = EnemyRender::Create(key, EnemyModelDesc(&s_wormModels[m_setData.weaponType], 1),
                                   boneId, motionId);
}

void BkWormBase::OnDeath() {
    // Declared ahead of their first use as the original compile needs: initialising them at their
    // declarations (same statement order) swaps their registers, r29 and r30, in four words.
    int weaponType;
    Matrix34 *frame;

    EnemyStatusCommon::OnDeath();
    frame = GetNodeMatrix(0xBBF);
    weaponType = m_setData.weaponType;
    SpawnScatteringWeapon(GetMatrixTranslation(*frame), GetRotation(), Vector3(0.0f, 40.0f, 0.0f),
                          lbl_804C97C0[weaponType].kind, -1);
}

void BkWormBase::UpdateDisplay(float dt) {
    EnemyWalkerCommon::UpdateDisplay(dt);
    if (!IsDead() && IsDamaged() && !WasDamaged()) {
        AudioManager::Instance()->Play(SE_EN042_BKWORMVOICE2, &m_enemy->GetPosition(), 0,
                                       SE_OPTION_POSITION);
    } else {
        if (m_enemy->IsInBoundary(m_enemy->m_control->GetTargetPosition())) {
            if ((field_0x2B0 -= dt) < 0.0f) {
                field_0x2B0 = RandomRange(8.0f, 12.0f);
                PlayVoice(SE_EN041_BKWORMVOICE1);
            }
        }
    }
    if (m_enemy->m_status->IsHidden()) {
        boost::shared_ptr<EffectElement> effect = m_breathEffect.lock();
        if (effect) {
            effect->RequestStop();
        }
    } else if (m_breathEffect.expired()) {
        Matrix34 *frame = GetNodeMatrix(0xBBF);
        m_breathEffect = LaunchEnemyEffectFollowingMatrix(frame, 0x6D);
    }
}

int BkWormBase::fn_8017E14C() const {
    return m_enemy->m_status->HasAppeared() ? 0 : 1;
}

int BkWormBase::fn_8019B4D0() const {
    return 4;
}

void BkWormBase::PlayDeathEffect() {
    Matrix34 *frame = GetNodeMatrix(m_enemy->m_parameter->GetCenterNodeId());
    if (frame) {
        AudioManager::Instance()->Play(SE_EN009_BKEXPLOSION, &m_enemy->GetPosition(), 0,
                                       SE_OPTION_POSITION);
        AudioManager::Instance()->Play(SE_EN043_BKWORMVOICE3, &m_enemy->GetPosition(), 0,
                                       SE_OPTION_POSITION);
        LaunchEnemyEffectAtMatrix(frame, 0x6E); // Worm_Dead
    }
}

bool BkWormBase::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::BK_WORM_APPEAR:
        CameraManager::Instance()->StartShake(0.5f, SonicteamUSA::System::Camera::CAMERA_SHAKE_WEAK,
                                              0);
        Vibration::StartWithPos(8, &GetPosition(), Vibration::PAD_ALL);
        PlaySound(SE_EN035_BKWORMAPPEAR);
        if (g_gameState.currentStage.stageNumber == 601) {
            LaunchEnemyEffectAtDirection(m_enemy->GetPosition(), &s_holeDirection, 0x293);
        } else {
            LaunchEnemyEffectAtDirection(m_enemy->GetPosition(), &s_holeDirection, 0x85);
        }
        break;
    case EnemyDisplayEvent::BK_WORM_CHARGE:
        PlaySound(SE_EN039_BKWORMCHARGE);
        break;
    case EnemyDisplayEvent::BK_WORM_LOCKON:
        PlaySound(SE_EN038_BKWORMLOCKON);
        fn_80192394();
        break;
    case EnemyDisplayEvent::BK_WORM_SHOOT:
        fn_80192268();
        break;
    case EnemyDisplayEvent::BK_WORM_MOVE:
        CameraManager::Instance()->StartShake(0.5f, SonicteamUSA::System::Camera::CAMERA_SHAKE_WEAK,
                                              0);
        Vibration::StartWithPos(8, &GetPosition(), Vibration::PAD_ALL);
        StopHoleEffect(1);
        AudioManager::Instance()->Play(SE_EN035_BKWORMAPPEAR, &m_enemy->GetDestination(), 0,
                                       SE_OPTION_POSITION);
        if (g_gameState.currentStage.stageNumber == 601) {
            LaunchEnemyEffectAtDirection(m_enemy->GetDestination(), &s_holeDirection, 0x293);
        } else {
            LaunchEnemyEffectAtDirection(m_enemy->GetDestination(), &s_holeDirection, 0x85);
        }
        break;
    }
    return true;
}

void BkWormBase::PlayHoleEffect(const Vector3 &position, int index) {
    StopHoleEffect(index);
    m_holeEffects[index] = LaunchEnemyEffectAtDirection(position, &s_holeDirection, 0x83);
}

void BkWormBase::StopHoleEffect(int index) {
    boost::shared_ptr<EffectElement> effect = m_holeEffects[index].lock();
    if (effect) {
        effect->RequestStop();
    }
}

void BkWormBase::fn_80192608(Matrix34 *frame, const boost::shared_ptr<Weapon::LockonTarget> &target,
                             Weapon::Kind::Id kind) {
    if (frame) {
        Vector3 position;
        GetTranslation(&position, frame);
        Vector3 direction(0.0f, 0.0f, -1.0f);
        direction = frame->TransformDirection(direction);
        Weapon::Bullet::BulletParam params(boost::weak_ptr<CharInfo>(m_enemy->GetCharInfo()),
                                           target, Weapon::Bullet::Side::Enemy, position, direction,
                                           g_zeroVector);
        Weapon::Bullet::Create(kind, params);
    }
}

void BkWormBase::fn_80192394() {
    const UnkBkWormWeapon_804C97C0 &weapon = lbl_804C97C0[m_setData.weaponType];
    for (int i = 0; i < weapon.count; i++) {
        field_0x2B4[i] = boost::shared_ptr<Weapon::LockonTarget>(new Weapon::LockonTarget());
        boost::weak_ptr<CharInfo> target = PlayerManager::Instance()->GetPlayer(g_player1Id);
        boost::shared_ptr<CharInfo> character = target.lock();
        if (character) {
            boost::shared_ptr<Player::PlayerBase> player =
                boost::dynamic_pointer_cast<Player::PlayerBase>(character);
            if (player && player->m_target != 0) {
                field_0x2B4[i]->SetTarget(player->m_target->GetTarget());
                field_0x2B4[i]->CreateMark();
            }
        }
    }
}

void BkWormBase::fn_80192268() {
    const UnkBkWormWeapon_804C97C0 &weapon = lbl_804C97C0[m_setData.weaponType];
    for (int i = 0; i < weapon.count; i++) {
        Matrix34 *frame = GetNodeMatrix(weapon.frames[i]);
        if (frame) {
            fn_80192608(frame, field_0x2B4[i], weapon.kind);
            field_0x2B4[i].reset();
            if (i & 1) {
                PlaySound(SE_EN040_BKWORMSHOOTER);
            }
        }
    }
}

/* This placement flag lets the worm ignore the usual check for a lethal surface. */
bool BkWorm::IsOnDeadlyGround() {
    if (TEnemySetTask::m_owner != 0 &&
        TEnemySetTask::m_owner->TestFlags(SetAdapter::FLAG_TYPE_SPECIFIC)) {
        return false;
    }
    return m_onDeadlyGround;
}

static const char *s_weaponTypeLabels[3] = {
    "WeaponType : NORMAL",
    "WeaponType : WIDE",
    "WeaponType : BIG",
};

/* Label callback of the WeaponType entry (name inferred): for entry 7 (WeaponType) it returns the
 * label of the entry's value, for any other entry an empty string. */
const char *GetBkWormParamLabel(GadgetParamCursor *cursor) {
    switch (cursor->m_index) {
    case 7:
        return s_weaponTypeLabels[cursor->m_value];
    }
    return "";
}

BkWorm::BkWorm(Task *parent, SetAdapter *owner)
    : EnemyTemplate<BkWormBase, BkWormAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
    fn_8019B4BC(&lbl_805F53F0);
}

BkWorm::~BkWorm() {}

void BkWorm::ResetFromSetData(SetAdapter *owner) {
    int weaponType = m_setData.weaponType;
    LoadSetData(owner);
    SetDisplayPose(m_enemy->GetPosition(), m_enemy->GetRotation());
    m_control->ResetCtrl();
    if (weaponType != m_setData.weaponType) {
        CreateRender();
    }
}

void BkWorm::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
}

extern "C" void fn_80191D78() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_WORM, new ResourceOneFile("enemy/BkWormData.one", false));
}

extern "C" void fn_80191D50() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_WORM);
}

void BkWorm::Create(SetAdapter *owner) {
    new BkWorm(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "WeaponType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetBkWormParamLabel, 0},
    {PARAM_SINT32, "AttackTimes", 1, 1, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "IntervalSec", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_80534AE4 = {
    "BK_WORM", fn_80191D78, fn_80191D50, BkWorm::Create, 0, 0, 0x90, 2, 0, 5, s_paramInfo,
};

const char *BkWorm::s_name = "BkWorm";

void BkWormBase::QueueShadow() {}

void BkWormBase::PlayWarpEffect() {}
