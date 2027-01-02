#include "Game/Enemy/EnemyStatusCommon.h"
#include "boost/bind.hpp"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyMoveFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemySetFunc.h"
#include "Game/Enemy/EnemyManager.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyTarget.h"
#include "Game/Math/Random.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/RangeSphereShape.h"
#include "Game/Collision/RangeDesc.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Motion/MotionSequence.h"
#include "Game/Enemy/EnemyMotion.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/ScoreData.h"
#include <cmath>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;
using SonicteamUSA::System::Range::RangeDesc;
using SonicteamUSA::System::Range::RangeSphereShape;

EnemyCharaColliModule::EnemyCharaColliModule() {}

EnemyCharaColliModule::~EnemyCharaColliModule() {
    Release();
}

void EnemyCharaColliModule::Release() {
    if (m_collision) {
        CharaColliManagerSingleton::Instance()->Release(&m_collision);
    }
}

void EnemyCharaColliModule::Create() {
    boost::shared_ptr<CharaColliBase> collision;
    bool isFlyer = m_enemy->m_movement->IsFlyer();
    CullingGroup group = CULLING_GROUP_ENEMY;
    if (isFlyer) {
        group = CULLING_GROUP_BOSS;
    }

    int index = m_enemy->m_parameter->GetCollisionDataIndex();
    if (index >= 0) {
        const RangeDesc *ranges = GetEnemyCollisionData(m_enemy->GetResourceKey(), index);
        if (ranges) {
            collision = CharaColliManagerSingleton::Instance()->CreateGeneralBone(
                m_enemy->GetCharInfo(), ranges, m_enemy->m_display->GetMotion()->GetControl(),
                group, 0);
        }
    }

    if (!collision) {
        RangeSphereShape sphere(Vector3(0.0f, 0.0f, 0.0f),
                                m_enemy->m_parameter->GetDimensions()->radius);
        RangeDesc ranges[2] = {};
        ranges[0].shape.data = &sphere;
        ranges[0].id = m_enemy->m_parameter->GetCenterNodeId();

        if (m_enemy->m_display->GetMotion()) {
            collision = CharaColliManagerSingleton::Instance()->CreateGeneralBone(
                m_enemy->GetCharInfo(), ranges, m_enemy->m_display->GetMotion()->GetControl(),
                group, 0);
        } else {
            collision = CharaColliManagerSingleton::Instance()->CreateSphere(
                m_enemy->GetCharInfo(), m_enemy->m_parameter->GetDimensions()->radius, 0, group, 0,
                g_zeroVector);
        }
    }

    if (collision) {
        collision->SetWantsHitInfo(true);
        m_collision = collision;

        boost::weak_ptr<CharaColliAttack> attackRef =
            CharaColliManagerSingleton::Instance()->CreateAttack(collision);
        if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
            attack->m_damage = 1.0f;
            attack->m_strength = ATTACK_LEVEL_1;
            attack->m_defense = ATTACK_LEVEL_1;
            attack->m_kindFlags = ATTACK_KIND_BODY;
            attack->m_attackEnabled = true;
            attack->m_damageEnabled = true;
            attack->m_hitBeforeCallback =
                AttackCallback(boost::bind(&EnemyCharaColliModule::OnHitBefore, this, _1));
            attack->m_damageCallback =
                AttackCallback(boost::bind(&EnemyCharaColliModule::OnDamage, this, _1));
        }
    }
}

void EnemyCharaColliModule::DispatchHits() {
    if (m_collision) {
        SonicteamUSA::System::Collision::CollisionResultList *hits = &m_collision->m_hits;
        if (hits && hits->Size() > 0) {
            EnemyColliDetectArgs args;
            args.m_hits = hits;
            args.m_collision = m_collision.get();
            m_detectCallback(args);
        }
    }
}

void EnemyCharaColliModule::SetLifeStateAttackFlags(bool attackEnabled, bool damageEnabled) {
    if (m_collision) {
        CharaColliBaseCharInfo *info = dynamic_cast<CharaColliBaseCharInfo *>(m_collision.get());

        if (info) {
            boost::weak_ptr<CharaColliAttack> attackRef(info->GetAttack());
            boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());

            if (attack) {
                attack->m_attackEnabled = attackEnabled;
                attack->m_damageEnabled = damageEnabled;
            }
        }
    }
}

void EnemyCharaColliModule::SetAttackStrength(AttackLevel strength) {
    if (m_collision) {
        CharaColliBaseCharInfo *info = dynamic_cast<CharaColliBaseCharInfo *>(m_collision.get());

        if (info) {
            boost::weak_ptr<CharaColliAttack> attackRef(info->GetAttack());
            boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());

            if (attack) {
                attack->m_strength = strength;
            }
        }
    }
}

void EnemyCharaColliModule::SetDefense(AttackLevel defense) {
    if (m_collision) {
        CharaColliBaseCharInfo *info = dynamic_cast<CharaColliBaseCharInfo *>(m_collision.get());

        if (info) {
            boost::weak_ptr<CharaColliAttack> attackRef(info->GetAttack());
            boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());

            if (attack) {
                attack->m_defense = defense;
            }
        }
    }
}

void EnemyCharaColliModule::SetAttackAndDamageEnabled(bool attackEnabled, bool damageEnabled) {
    if (m_collision) {
        CharaColliBaseCharInfo *info = dynamic_cast<CharaColliBaseCharInfo *>(m_collision.get());

        if (info) {
            boost::weak_ptr<CharaColliAttack> attackRef(info->GetAttack());
            boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());

            if (attack) {
                attack->m_attackEnabled = attackEnabled;
                attack->m_damageEnabled = damageEnabled;
            }
        }
    }
}

void EnemyCharaColliModule::SetRadius(float radius) {
    if (m_collision) {
        m_collision->SetSize(radius, 0.0f, 0.0f, -2);
    }
}

void EnemyCharaColliModule::SetRangeFlags(int flags) {
    if (m_collision) {
        m_collision->SetRangeFlags(flags, -1);
    }
}

void EnemyCharaColliModule::Enable(u32 selector) {
    if (m_collision) {
        m_collision->Enable(selector);
    }
}

void EnemyCharaColliModule::Disable(u32 selector) {
    if (m_collision) {
        m_collision->Disable(selector);
    }
}

void EnemyCharaColliModule::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> attacker = param.m_attacker.lock()->m_owner.lock();
    param.m_direction = param.m_point - attacker->m_position;

    if (m_enemy->m_status->IsDamageTimerActive()) {
        boost::shared_ptr<CharInfo> other = param.m_defender.lock()->m_owner.lock();
        if (other && other->GetCategory() == CharInfo::CATEGORY_PLAYER) {
            param.m_isCancelled = true;
        }
    }
}

void EnemyCharaColliModule::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    m_enemy->m_status->OnDamage(&param);
}

bool EnemyMotionSequenceModule::IsLoopFinished() {
    /* Declared in front of result because the original keeps it in r31 and result in r30 (USA
     * (GUPE8P) 0x801A937C). */
    int loopCount;
    bool result = false;
    const MotionSequenceEntry *entry = &m_sequence->entries[m_entryIndex];
    int flags = entry->loopFlags;
    if (flags & MOTION_LOOP_IN_AIR) {
        if (!m_enemy->m_status->IsInAir()) {
            result = true;
        }
    } else if (flags & MOTION_LOOP_RANDOM) {
        loopCount = m_loopCount;
        if (loopCount > (int)(RandomInt(4) + 2)) {
            result = true;
        }
    }
    return result;
}

bool EnemyMotionSequenceModule::SelectDefaultSequence() {
    field_0x40 = false;
    return SelectSequence(m_enemy->m_parameter->GetWaitMotion());
}

inline void EnemyMotionSequenceModule::Initialize() {
    SetTable(m_enemy->m_parameter->GetMotionTable());
    SetDefaultSequence(m_enemy->m_parameter->GetWaitMotion());
    SelectDefaultSequence();
}

void EnemyStatusCommon::SetupStatus() {
    //! @bug The first display update can read the hit direction before the end-of-frame reset.
    //! Portable builds start with the same value the reset uses.
#ifndef SHADOW_MATCHING
    m_damageDirection = DAMAGE_NONE;
#endif
    m_motionSequence.Initialize();
    m_fullHp = m_hp = m_enemy->m_parameter->GetMaxHp();
    /* The USA versions (GUPE8P and SLUS-21261) create the target list here, the others create it in
     * OnAppear. */
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
    m_targets = EnemyTarget::Create(m_enemy, m_enemy->m_parameter->GetTargetDescs());
#endif
}

void EnemyStatusCommon::OnAppear() {
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    m_targets = EnemyTarget::Create(m_enemy, m_enemy->m_parameter->GetTargetDescs());
#endif
    m_charaColli.Create();
    m_charaColli.m_detectCallback = boost::function1<void, EnemyColliDetectArgs &>(
        boost::bind(&EnemyStatusCommon::OnColliDetect, this, _1));
}

void EnemyStatusCommon::BeginStatusUpdate(float dt) {
    m_enemy->GetPreviousPosition() = m_enemy->GetPosition();
    m_enemy->GetMovementDelta().Clear();

    if ((m_damageTimer -= dt) < 0.0f) {
        m_damageTimer = 0.0f;
    }

    m_charaColli.DispatchHits();

    m_inAirFlag.Set(!m_enemy->m_movement->IsOnGround());
    m_damagedFlag.Set(m_damageTaken);

    if (m_knockbackPending) {
        OnKnockback();
        m_enemy->m_movement->StartKnockback();
        m_knockedBackFlag.Set(true);
    } else {
        m_knockedBackFlag.Set(false);
    }

    if (m_enemy->m_movement->IsOnDeadlyGround() && m_enemy->m_status->HasAppeared()) {
        m_hp = 0.0f;
    }
    if (m_hp > 0.0f) {
        m_deadFlag.Set(false);
    } else {
        m_deadFlag.Set(true);
    }

    if (IsDead() && !WasDead()) {
        if (!ShouldDeferDeathCount()) {
            UpdateEnemyCounts(ENEMY_COUNT_DEAD);
        }
        OnDeath();
        if (m_enemy->GetKind() == ENEMY_GUN_SOLDIER) {
            SetLifeStateAttackFlags(false, true);
        } else {
            m_enemy->m_set->DeactivateAndKeepState();
            SetLifeStateAttackFlags(false, false);
        }
/* Outside the USA the target list is created in OnAppear, so it is checked here. */
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
        m_targets->Disable();
#else
        if (m_targets) {
            m_targets->Disable();
        }
#endif
    } else if (!IsDead() && WasDead()) {
        UpdateEnemyCounts(ENEMY_COUNT_REVIVED);
        m_lethalDamage = false;
        m_statusFlags.Reset(BIT_COUNT_BY_PLAYER);
        OnRevive();
        SetLifeStateAttackFlags(true, true);
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
        m_targets->Enable();
#else
        if (m_targets) {
            m_targets->Enable();
        }
#endif
    }
}

void EnemyStatusCommon::UpdateEnemyCounts(EnemyCountFlag change) {
    unsigned int flags = change;
    if (flags == ENEMY_COUNT_DEAD && m_statusFlags.Test(BIT_COUNT_BY_PLAYER)) {
        flags |= ENEMY_COUNT_BY_PLAYER;
    }
    SetAdapter *owner = m_enemy->m_set->GetSetAdapter();
    EnemyGroup group = m_enemy->m_parameter->GetGroup();
    EnemyManager::Instance()->UpdateCounts(owner, group, flags);
}

void EnemyStatusCommon::AddKillScore(boost::shared_ptr<CharInfo> &charInfo) {
    if (charInfo) {
        ScoreId id = GetScoreId();
        AddScore(charInfo, id);
    }
}

void EnemyStatusCommon::AddRecoveryScore(const boost::shared_ptr<CharInfo> &charInfo) {
    switch (m_enemy->m_parameter->GetGroup()) {
    case ENEMY_GROUP_GUN:
        AddScore(charInfo, SCORE_GUN_RECOVERY);
        break;
    case ENEMY_GROUP_EGG:
        if (IsEggSpecificStage()) {
            AddScore(charInfo, SCORE_EGG_RECOVERY_SPECIFIC);
        } else {
            AddScore(charInfo, SCORE_EGG_RECOVERY);
        }
        break;
    case ENEMY_GROUP_BK:
        AddScore(charInfo, SCORE_BK_RECOVERY);
        break;
    }
}

void EnemyStatusCommon::OnDeath() {
    m_charaColli.SetRangeFlags(0x100000);
}

void EnemyStatusCommon::OnRevive() {}

void EnemyStatusCommon::OnKnockback() {}

bool EnemyStatusCommon::ShouldTurnOnDamage() {
    if (m_knockbackPending || m_lethalDamage) {
        return true;
    }
    return false;
}

bool EnemyStatusCommon::IsDamageTimerActive() {
    return m_damageTimer > 0.0f;
}

void EnemyStatusCommon::CheckMotionEnd(float) {
    m_motionSequence.CheckMotionEnd(m_enemy->m_display->GetMotion()->GetControl());
}

void EnemyStatusCommon::UpdateMotionSequence(float dt) {
    EnemyMotion *motion = m_enemy->m_display->GetMotion();
    m_motionSequence.Update(motion->GetControl(), motion->m_firstMotionId, dt);
}

bool EnemyStatusCommon::TakeDamage(float damage) {
    if (damage > 0.0f) {
        m_damageTaken = true;
        m_damageTimer += 1.0f;
        if ((m_hp -= damage) <= 0.0f) {
            m_hp = 0.0f;
            return true;
        }
    }
    return false;
}

void EnemyStatusCommon::EndStatusUpdate(float) {
    if (m_targets) {
        m_targets->UpdatePositions();
    }
    m_damageTaken = false;
    m_knockbackPending = false;
    m_damageDirection = DAMAGE_NONE;
}

void EnemyStatusCommon::OnColliDetect(EnemyColliDetectArgs &args) {
    if (!m_pushOutEnabled) {
        return;
    }

    CollisionResultList *hits = args.m_hits;
    for (CollisionResultIterator iterator = hits->Begin(); iterator != hits->End(); ++iterator) {
        CollisionDetail *detail = (*iterator)->GetDetail();
        // EnemyAttack sets 0x40000 on its range. Enemies set 0x100000 on death.
        // Neither kind of contact pushes this enemy away.
        if (detail && (*iterator)->GetRangeFlags() != 0 &&
            !((*iterator)->GetRangeFlags() & 0x40000) &&
            !((*iterator)->GetRangeFlags() & 0x100000)) {
            Vector3 push(detail->GetFaceNormal());
            push *= -detail->m_info.GetSeparation();
            push.y = 0.0f;
            m_enemy->GetMovementDelta() += push;
        }
    }
}

void EnemyStatusCommon::OnDamage(AttackCallbackParam *param) {
    param->m_result = ATTACK_RESULT_DAMAGED;
    boost::shared_ptr<CharInfo> attacker = param->m_attacker.lock()->m_owner.lock();

    float before = m_hp;
    if (!m_lethalDamage && TakeDamage(param->m_damage)) {
        m_lethalDamage = true;
        if (attacker) {
            AddKillScore(attacker);
            if (IsPlayerOrOption(attacker)) {
                m_statusFlags.Set(BIT_COUNT_BY_PLAYER);
            }
        }
        m_knockbackPending = true;
    }
    float threshold = GetKnockbackThreshold();
    if (before > threshold && m_hp <= threshold) {
        m_knockbackPending = true;
    }

    if (m_damageTaken) {
        m_enemy->m_display->PlayDamageEffect(param->m_point, param->m_direction);
    }
    if (std::fabs(m_enemy->GetYawDifference(param->m_direction)) < 0.75f * g_pi) {
        m_damageDirection = DAMAGE_FRONT;
        if (ShouldTurnOnDamage()) {
            m_enemy->GetRotation().y = m_enemy->GetDirectionYaw(param->m_direction);
        }
    } else {
        m_damageDirection = DAMAGE_BACK;
        if (ShouldTurnOnDamage()) {
            m_enemy->GetRotation().y = m_enemy->GetDirectionYaw(-param->m_direction);
        }
    }
}

void EnemyStatusCommon::CheckAppearance() {
    /* The USA versions only do this while the enemy is inside its boundary, the others do it in any
     * case. */
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
    if (m_enemy->IsInBoundary(m_enemy->GetPosition())) {
        SetAppeared(true);
        SetHidden(false);
    }
#else
    SetAppeared(true);
    SetHidden(false);
#endif
}

void EnemyStatusCommon::SetTargetsEnabled(bool enable) {
    if (m_targets) {
        if (enable) {
            m_targets->Enable();
        } else {
            m_targets->Disable();
        }
    }
}
