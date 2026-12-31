/* EnemyAttack (class described in EnemyAttack.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Enemy/EnemyAttack.h"

#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/RangeDesc.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::Range::RangeDesc;

EnemyAttack::EnemyAttack() : m_id(-1) {
    //! @bug BkChaos can call Update before the first Request. With its chibis still separate,
    //! the body has zero scale and neither attack is requested. The original reads the unset
    //! flag in USA (GUPE8P) at 0x802DC738. Portable builds start with no request.
#ifndef SHADOW_MATCHING
    m_requested = false;
#endif
}

EnemyAttack::~EnemyAttack() {
    ReleaseCollision();
}

void EnemyAttack::Request(const EnemyAttackParams &params, const Vector3 *position) {
    if (m_id != params.id) {
        m_id = params.id;
        ReleaseCollision();
        CreateCollision(params);
        /* The original calls SetPosition in each branch (USA (GUPE8P) 0x802DC7AC and
         * 0x802DC7B8). */
        SetPosition(position);
    } else {
        SetPosition(position);
    }
    m_requested = true;
}

void EnemyAttack::Update() {
    if (!m_requested) {
        Reset();
    }
    m_requested = false;
}

void EnemyAttack::Reset() {
    m_id = -1;
    ReleaseCollision();
}

void EnemyAttack::CreateCollision(const EnemyAttackParams &params) {
    ReleaseCollision();

    /* One range and the terminating entry: CharaColliManager::Create takes the single-range
     * path. */
    RangeDesc ranges[2] = {{{params.shape.type, params.shape.data}, 0x40000}};
    m_colli = CharaColliManagerSingleton::Instance()->Create(
        ranges, g_zeroVector, g_zeroRotation, ROTATE_ORDER_ZXY, CULLING_GROUP_ENEMY_ATTACK, 0,
        params.owner);
    m_attack = CharaColliManagerSingleton::Instance()->CreateAttack(m_colli);

    if (boost::shared_ptr<CharaColliAttack> attack = m_attack.lock()) {
        attack->SetAttack(ATTACK_LEVEL_4, 1.0f, params.kindFlags,
                          AttackCallback(boost::bind(&EnemyAttack::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&EnemyAttack::OnHitAfter, this, _1)));
    }
}

void EnemyAttack::ReleaseCollision() {
    if (m_colli) {
        CharaColliManagerSingleton::Instance()->Release(&m_colli);
    }
}

/* position must be non-null while a collision exists (it is forwarded by reference). */
void EnemyAttack::SetPosition(const Vector3 *position) {
    if (m_colli) {
        m_colli->SetPosition(*position);
    }
}

void EnemyAttack::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.m_attacker.lock()->m_owner.lock();
    param.m_direction = param.m_point - owner->m_position;

    boost::shared_ptr<CharaColliAttack> attack = param.m_defender.lock();
    if (attack->m_defense == ATTACK_LEVEL_2) {
        param.m_isCancelled = true;
    }
}

void EnemyAttack::OnHitAfter(AttackCallbackParam &param) {
    if (param.m_result & ATTACK_RESULT_FLAG_HIT) {
        if (boost::shared_ptr<CharaColliAttack> attack = m_attack.lock()) {
            attack->AddHit(param.m_defender);
        }
    }
}
