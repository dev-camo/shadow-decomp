/* The control units shared by the BlackBull bosses (class names from RTTI). File name inferred
 * from the classes. Definitions are in address order. */
#include "Game/BlackBullCtrlUnit.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/EnemyDispCommon.h"
#include "Game/MotionUtility.h"
#include "Game/PlayerManage.h"
#include "Game/BossCtrlUnit.h"
#include "Game/PlayerUtility.h"
#include "Game/UnkBossCharaColliImpl_8017956C.h"
#include "Game/GameState.h"
#include "Game/StageStatus.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/SafeAcos.h"
#include "Game/MotionControl.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/CharaColliManager.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/PlayerManager.h"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionResultList;
#include "Game/AudioManager.h"

using Sonicteam::System::Geometry::Line;

/* Turns matrix about its x and then its y axis so that it faces target, by at most maxAngle away
 * from its forward axis (behaviour from the body). */
void fn_80242F0C(Matrix34 *matrix, const Vector3 &target, float maxAngle) {
    float limit = std::tan(maxAngle);
    Vector3 local = matrix->Inverse().TransformPoint(target);
    float depth = std::fabs(local.z);
    if (depth < 0.0001) {
        float length = std::sqrt(local.x * local.x + local.y * local.y);
        if (length < 0.0001) {
            return;
        }
        float scale = limit / length;
        local.x *= scale;
        local.y *= scale;
    } else {
        local.x /= depth;
        local.y /= depth;
        float length = std::sqrt(local.x * local.x + local.y * local.y);
        if (length > limit) {
            float scale = limit / length;
            local.x *= scale;
            local.y *= scale;
        }
    }
    float pitch = std::atan(local.y);
    float yaw = std::atan(-local.x);
    matrix->RotateX(pitch);
    matrix->RotateY(yaw);
}

BlackBullCtrlUnit_GetStatus::BlackBullCtrlUnit_GetStatus(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 0;
    //! @bug BlackBullVarParam leaves field_0x138 and field_0x144 unset. The only
    //! player-dependent stores are this constructor's copy of the player position into
    //! field_0x144 and Update's copy into field_0x138 (while field_0x122 is clear), each only
    //! when the player can be locked. Update then subtracts field_0x144 from field_0x138 on
    //! every call, before its own clamp of field_0x138 and its unconditional copy of
    //! field_0x138 into field_0x144. So without a locked player here and on the first update,
    //! the first subtraction reads unset values. Builds without SHADOW_MATCHING start both at
    //! the boss's position (set by BlackBull0412::Init before it creates this unit).
#ifndef SHADOW_MATCHING
    m_blackBullParam->field_0x138 = m_blackBullParam->m_charInfo->m_position;
    m_blackBullParam->field_0x144 = m_blackBullParam->m_charInfo->m_position;
#endif
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackBullParam->field_0x144 = playerInfo->m_position;
    }
}

BlackBullCtrlUnit_GetStatus::~BlackBullCtrlUnit_GetStatus() {}

bool BlackBullCtrlUnit_GetStatus::Update(float arg) {
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackBullParam->field_0x150 = playerInfo->m_position;
        if (!m_blackBullParam->field_0x122) {
            m_blackBullParam->field_0x138 = playerInfo->m_position;
        }
        if (IsPlayerGrinding(playerInfo)) {
            m_blackBullParam->field_0x168 = 1;
        } else {
            m_blackBullParam->field_0x168 = 0;
        }
        if (IsPlayerOnGround(playerInfo)) {
            m_blackBullParam->field_0x169 = 1;
        } else {
            m_blackBullParam->field_0x169 = 0;
        }
    }

    Vector3 offset(m_blackBullParam->field_0x138 - m_blackBullParam->field_0x144);
    if (offset.Length() > m_blackBullParam->m_params.field_0x68 * arg) {
        offset = offset.Normalized() * m_blackBullParam->m_params.field_0x68 * arg;
        m_blackBullParam->field_0x138 = m_blackBullParam->field_0x144 + offset;
    }
    m_blackBullParam->field_0x144 = m_blackBullParam->field_0x138;

    offset = m_blackBullParam->field_0x138 - m_blackBullParam->m_charInfo->m_position;
    offset.y = 0.0f;
    m_blackBullParam->field_0x15C = offset.Length();
    m_blackBullParam->field_0x160 =
        std::atan2(-m_blackBullParam->field_0x138.x, -m_blackBullParam->field_0x138.z);
    m_blackBullParam->field_0x164 = std::atan2(-offset.x, -offset.z);
    m_blackBullParam->field_0x11C = std::atan2(-m_blackBullParam->m_charInfo->m_position.x,
                                               -m_blackBullParam->m_charInfo->m_position.z);
    return false;
}

BlackBullCtrlUnit_AttackCallback::BlackBullCtrlUnit_AttackCallback(BlackBullVarParam *param,
                                                                   int index)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 0;

    UnkPtrList_80028B30<CharaColliBase>::Iterator it;
    int i;
    for (it = m_blackBullParam->field_0x54->m_probes.Begin(), i = 0;
         it != m_blackBullParam->field_0x54->m_probes.End(); it++, i++) {
        if (i == index) {
            boost::weak_ptr<CharaColliAttack> attackWeak =
                CharaColliManagerSingleton::Instance()->GetAttack(*it);
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            attack->m_hitBeforeCallback = GetHitBeforeCallback();
            attack->m_damageCallback = GetDamageCallback();
        }
    }
}

void BlackBullCtrlUnit_AttackCallbackBody::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.m_attacker.lock()->m_owner.lock();
    param.m_direction = param.m_point - owner->m_position;
    param.m_damage = param.m_attacker.lock()->m_damage;
}

void BlackBullCtrlUnit_AttackCallbackBody::OnDamage(AttackCallbackParam &param) {
    if (m_blackBullParam->field_0x19) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    m_blackBullParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackBullParam));
    Vector3 effectVector(g_zeroVector);
    fn_801A1F54(&param.m_point, &effectVector, 0x225);
    param.m_result = ATTACK_RESULT_DAMAGED;
}

void BlackBullCtrlUnit_AttackCallbackEye::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.m_attacker.lock()->m_owner.lock();
    param.m_direction = param.m_point - owner->m_position;
    param.m_damage = param.m_attacker.lock()->m_damage;
}

void BlackBullCtrlUnit_AttackCallbackEye::OnDamage(AttackCallbackParam &param) {
    if (m_blackBullParam->field_0x19) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    param.m_result = ATTACK_RESULT_DAMAGED;

    m_blackBullParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackBullParam));
    Vector3 effectVector(g_zeroVector);
    fn_801A1F54(&param.m_point, &effectVector, 0x69);

    float previousHealth = m_blackBullParam->field_0x24;
    m_blackBullParam->field_0x24 = previousHealth - param.m_damage;
    if (m_blackBullParam->field_0x24 < 0.0f) {
        m_blackBullParam->field_0x24 = 0.0f;
    }
    float health = m_blackBullParam->field_0x24;
    m_blackBullParam->field_0x174 += param.m_damage;
    StageStatus::Instance()->m_gauges.Add(
        HeroDarkGauges::HERO, (float)m_blackBullParam->m_params.field_0x20 * param.m_damage);

    boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();
    if (attack->m_kindFlags & (ATTACK_KIND_BULLET | ATTACK_KIND_STICK | ATTACK_KIND_LASER |
                               ATTACK_KIND_EXPLOSION | ATTACK_KIND_HOMING_BULLET)) {
        m_blackBullParam->field_0x178 += param.m_damage;
    }
    /* A hit with flag 8 also knocks the boss away from where it was hit. */
    if (attack->m_kindFlags & ATTACK_KIND_HOMING_ATTACK) {
        Vector3 push(param.m_direction);
        push.y = 0.0f;
        push.Normalize();
        push *= m_blackBullParam->m_params.field_0x30;
        m_blackBullParam->AddCtrlUnit(new BlackBullCtrlUnit_KnockOff(m_blackBullParam, &push));
    }
    if (health <= 0.0f) {
        m_blackBullParam->field_0x14 = 9;
        return;
    }
    if (previousHealth / m_blackBullParam->field_0x8 > 0.5f &&
        health / m_blackBullParam->field_0x8 <= 0.5f) {
        m_blackBullParam->field_0x14 = 8;
        return;
    }
    if (attack->m_kindFlags & ATTACK_KIND_HOMING_ATTACK) {
        m_blackBullParam->field_0x14 = 7;
        return;
    }
}

/* The attack (param.m_attacker) and its owner are locked without a test, as in the original: the
 * attack calls this while it exists, and its owner is the boss's character info. */
void BlackBullCtrlUnit_AttackCallbackOther::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.m_attacker.lock()->m_owner.lock();
    param.m_direction = param.m_point - owner->m_position;
    param.m_damage = param.m_attacker.lock()->m_damage;
}

void BlackBullCtrlUnit_AttackCallbackOther::OnDamage(AttackCallbackParam &param) {
    if (m_blackBullParam->field_0x19) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    param.m_result = ATTACK_RESULT_DAMAGED;

    m_blackBullParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackBullParam));
    Vector3 effectVector(g_zeroVector);
    fn_801A1F54(&param.m_point, &effectVector, 0x225);
}

BlackBullCtrlUnit_Move::BlackBullCtrlUnit_Move(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
}

BlackBullCtrlUnit_Move::~BlackBullCtrlUnit_Move() {}

bool BlackBullCtrlUnit_Move::Update(float arg) {
    float yaw = m_blackBullParam->field_0x164;
    if (!m_blackBullParam->field_0x120) {
        Vector3 offset(m_blackBullParam->field_0xFC - m_blackBullParam->m_charInfo->m_position);
        Vector3 acceleration(offset * m_blackBullParam->m_params.field_0x0);
        acceleration -= m_blackBullParam->field_0x128 * m_blackBullParam->m_params.field_0x4;
        m_blackBullParam->field_0x128 += acceleration * arg;
        m_blackBullParam->m_charInfo->m_position += m_blackBullParam->field_0x128 * arg;
        if (m_blackBullParam->field_0x123 &&
            m_blackBullParam->field_0x114 > m_blackBullParam->m_params.field_0x8) {
            yaw = std::atan2(-m_blackBullParam->field_0x128.x, -m_blackBullParam->field_0x128.z);
        }
    } else {
        m_blackBullParam->field_0x128 = g_zeroVector;
    }
    m_blackBullParam->field_0x114 =
        (m_blackBullParam->field_0xFC - m_blackBullParam->m_charInfo->m_position).Length();

    if (!m_blackBullParam->field_0x121) {
        float turn = yaw - m_blackBullParam->m_charInfo->m_rotation.y;
        while (std::fabs(turn) > g_pi) {
            turn += turn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }
        float acceleration = turn * m_blackBullParam->m_params.field_0xC;
        acceleration -= m_blackBullParam->field_0x134 * m_blackBullParam->m_params.field_0x10;
        m_blackBullParam->field_0x134 += acceleration * arg;
        m_blackBullParam->m_charInfo->m_rotation.y += m_blackBullParam->field_0x134 * arg;
    } else {
        m_blackBullParam->field_0x134 = 0.0f;
    }

    m_blackBullParam->field_0x118 = yaw - m_blackBullParam->m_charInfo->m_rotation.y;
    while (std::fabs(m_blackBullParam->field_0x118) > g_pi) {
        m_blackBullParam->field_0x118 +=
            m_blackBullParam->field_0x118 > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
    }
    return false;
}

BlackBullCtrlUnit_KnockOff::BlackBullCtrlUnit_KnockOff(BlackBullVarParam *param,
                                                       const Vector3 *velocity)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_velocity = *velocity;
    if (m_blackBullParam->m_params.field_0x38 > 0.0f) {
        Vector3 direction(*velocity);
        /* The arena axis the boss is furthest out along; near a diagonal, the one closer to the
         * push. */
        Vector3 side(m_blackBullParam->m_charInfo->m_position);
        float x = std::fabs(side.x);
        float z = std::fabs(side.z);
        if (std::fabs(x - z) < 10.0f) {
            Vector3 alongX(side.x, 0.0f, 0.0f);
            Vector3 alongZ(0.0f, 0.0f, side.z);
            if (Dot(direction, alongX) > Dot(direction, alongZ)) {
                side = alongX;
            } else {
                side = alongZ;
            }
        } else if (x > z) {
            side.z = 0.0f;
        } else {
            side.x = 0.0f;
        }
        side.y = 0.0f;
        direction.y = 0.0f;
        direction.Normalize();
        side.Normalize();

        float cosine = Dot(direction, side);
        Vector3 axis(Cross(direction, side));
        float angle = 0.5f * g_pi - SafeAcos(cosine);
        float limit = m_blackBullParam->m_params.field_0x38 * (g_pi / 180.0f);
        if (angle > limit) {
            angle = limit;
        }
        if (angle < -limit) {
            angle = -limit;
        }
        Matrix34 rotation;
        rotation = g_identityMatrix;
        if (axis.y < 0.0f) {
            rotation.RotateY(angle);
        } else {
            rotation.RotateY(-angle);
        }
        m_velocity = rotation.TransformDirection(m_velocity);
    }
}

BlackBullCtrlUnit_KnockOff::~BlackBullCtrlUnit_KnockOff() {}

bool BlackBullCtrlUnit_KnockOff::Update(float arg) {
    float speed = m_velocity.Length();
    if (speed < m_blackBullParam->m_params.field_0x34) {
        return true;
    }
    m_velocity *= 1.0f - m_blackBullParam->m_params.field_0x34 / speed;
    m_blackBullParam->m_charInfo->m_position += m_velocity * arg;
    return false;
}

BlackBullCtrlUnit_AdjustEye::BlackBullCtrlUnit_AdjustEye(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_callback = GetMotionCallback();
    stMtnSetNodeCallback(m_blackBullParam->field_0x3C, 0x1394, DispatchMotionCallback, &m_callback);
    m_weight = 0.0f;
}

BlackBullCtrlUnit_AdjustEye::~BlackBullCtrlUnit_AdjustEye() {
    stMtnSetNodeCallback(m_blackBullParam->field_0x3C, 0x1394, 0, 0);
}

bool BlackBullCtrlUnit_AdjustEye::Update(float arg) {
    if (m_blackBullParam->field_0x170) {
        m_weight += m_blackBullParam->m_params.field_0x28 * arg;
        if (m_weight > 1.0f) {
            m_weight = 1.0f;
        }
    } else {
        m_weight -= m_blackBullParam->m_params.field_0x28 * arg;
        if (m_weight < 0.0f) {
            m_weight = 0.0f;
        }
    }
    return false;
}

void BlackBullCtrlUnit_AdjustEye::OnMotionCallback(_stMtnCallbackParam &param) {
    Matrix34 node;
    MotionMatrixToMatrix34(&node, param.matrix);
    Matrix34 turned = node;
    fn_80242F0C(&turned, m_blackBullParam->field_0x138, g_pi / 3.0f);
    Matrix34 blended = SlerpMatrix(&node, &turned, m_weight);
    Matrix34ToMotionMatrix(param.matrix, &blended);
}

BlackBullCtrlUnit_AdjustNeck::BlackBullCtrlUnit_AdjustNeck(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_callback = GetMotionCallback();
    stMtnSetNodeCallback(m_blackBullParam->field_0x3C, 0x1392, DispatchMotionCallback, &m_callback);
    m_weight = 0.0f;
}

BlackBullCtrlUnit_AdjustNeck::~BlackBullCtrlUnit_AdjustNeck() {
    stMtnSetNodeCallback(m_blackBullParam->field_0x3C, 0x1392, 0, 0);
}

bool BlackBullCtrlUnit_AdjustNeck::Update(float arg) {
    if (m_blackBullParam->field_0x171) {
        m_weight += m_blackBullParam->m_params.field_0x2C * arg;
        if (m_weight > 1.0f) {
            m_weight = 1.0f;
        }
    } else {
        m_weight -= m_blackBullParam->m_params.field_0x2C * arg;
        if (m_weight < 0.0f) {
            m_weight = 0.0f;
        }
    }
    return false;
}

void BlackBullCtrlUnit_AdjustNeck::OnMotionCallback(_stMtnCallbackParam &param) {
    Matrix34 node;
    MotionMatrixToMatrix34(&node, param.matrix);
    Matrix34 turned = node;
    Vector3 target(m_blackBullParam->field_0x138);
    Vector3 position(node.At(0, 3), node.At(1, 3), node.At(2, 3));

    /* The target may be no higher than the node, less so the further away it is. */
    Vector3 offset(target - position);
    offset.y = 0.0f;
    float scale = (1000.0f - offset.Length()) / 1000.0f;
    float limit = scale < 0.0f ? 0.0f : position.y * scale;
    if (target.y > limit) {
        target.y = limit;
    }

    turned.RotateX(m_blackBullParam->field_0x16C * (g_pi / 180.0f));
    fn_80242F0C(&turned, target, g_pi / 6.0f);
    turned.RotateX(-m_blackBullParam->field_0x16C * (g_pi / 180.0f));
    Matrix34 blended = SlerpMatrix(&node, &turned, m_weight);
    Matrix34ToMotionMatrix(param.matrix, &blended);
}

BlackBullCtrlUnit_FireBall::BlackBullCtrlUnit_FireBall(BlackBullVarParam *param,
                                                       const Vector3 *position,
                                                       const Vector3 *velocity, int kind)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_position = m_start = *position;
    m_velocity = *velocity;
    m_radius = m_blackBullParam->m_params.field_0x58;
    field_0x14 = 0.0f;
    m_kind = kind;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackBullParam->field_0x6C), 9);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        Matrix34 matrix;
        matrix = g_identityMatrix;
        float scale = m_radius / 20.0f;
        matrix.Scale(scale, scale, scale);
        effect->SetBaseMatrix(matrix);
        effect->SetTranslationSource(&m_position);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_probe = manager->CreateSphere(m_position, m_radius, 0, CULLING_GROUP_BOSS, 0, g_noOwner,
                                    g_zeroVector);
    if (m_probe) {
        m_probe->SetField0x2C(1);
        boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_probe));
        boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
        if (attack) {
            attack->m_damage = 1.0f;
            attack->m_strength = ATTACK_LEVEL_4;
            attack->m_kindFlags = ATTACK_KIND_BULLET;
            attack->m_attackEnabled = true;
            attack->m_hitBeforeCallback = GetHitBeforeCallback();
            attack->m_defense = ATTACK_LEVEL_4;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = GetDamageCallback();
        }
    }
}

BlackBullCtrlUnit_FireBall::~BlackBullCtrlUnit_FireBall() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(0);
        effect->RequestStop();
        effect.reset();
    }
    if (m_probe) {
        m_probe.reset();
    }
}

bool BlackBullCtrlUnit_FireBall::Update(float arg) {
    bool landed = false;
    Vector3 previous(m_position);
    m_position += m_velocity * arg;

    Line segment(previous, m_position);
    CollisionResultList *hits =
        ProbeWorldSingleton::Instance()->fn_80021FE4(&segment, 1, CULLING_GROUP_ENEMY_ATTACK, 0, 0);
    if (hits != 0) {
        m_position = hits->GetFirst()->GetHit()->GetPoint();
        landed = true;
        delete hits;
    }

    if ((m_position - m_start).Length() > m_blackBullParam->m_params.field_0x60) {
        return true;
    }
    AudioManager::Instance()->Play(0x7B37, &m_position, this, SE_OPTION_POSITION | SE_OPTION_RENEW,
                                   0, 3);
    if (landed) {
        switch (m_kind) {
        case 0:
            m_blackBullParam->AddCtrlUnit(new BlackBullCtrlUnit_FireExplosion(
                m_blackBullParam, &m_position, m_blackBullParam->m_params.field_0x64));
            break;
        case 1:
            m_blackBullParam->AddCtrlUnit(
                new BlackBullCtrlUnit_WaveRingFire(m_blackBullParam, &m_position, 0));
            break;
        case 2:
            m_blackBullParam->AddCtrlUnit(
                new BlackBullCtrlUnit_WaveRingFire(m_blackBullParam, &m_position, 1));
            break;
        }
        return true;
    }
    if (m_probe) {
        m_probe->SetPosition(m_position);
    }
    return false;
}

void BlackBullCtrlUnit_FireBall::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.m_attacker;
    param.m_direction = param.m_point - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->m_damage;
}

void BlackBullCtrlUnit_FireBall::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
}

BlackBullCtrlUnit_FireExplosion::BlackBullCtrlUnit_FireExplosion(BlackBullVarParam *param,
                                                                 const Vector3 *center,
                                                                 float maxRadius)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_center = *center;
    m_maxRadius = maxRadius;
    m_radius = -1.0f;
    m_time = 0.0f;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackBullParam->field_0x6C), 0x11);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        Matrix34 matrix;
        matrix = g_identityMatrix;
        matrix.Translate(m_center);
        float scale = m_maxRadius / 50.0f;
        matrix.Scale(scale, scale, scale);
        effect->SetBaseMatrix(matrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
}

BlackBullCtrlUnit_FireExplosion::~BlackBullCtrlUnit_FireExplosion() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
    if (m_probe) {
        m_probe.reset();
    }
}

bool BlackBullCtrlUnit_FireExplosion::Update(float arg) {
    if (m_probe) {
        m_probe.reset();
    }
    m_time += arg;
    if (m_radius < 0.0f && m_time > 0.167f) {
        m_radius = m_maxRadius;
        AudioManager::Instance()->Play(0x7B38, &m_center, 0, SE_OPTION_POSITION);
    }
    if (m_time > 0.5f) {
        return true;
    }

    Vector3 offset(m_blackBullParam->field_0x150 - m_center);
    if (offset.Length() < m_radius) {
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        AudioManager::Instance()->Play(0x7B39, &m_blackBullParam->field_0x150, 0,
                                       SE_OPTION_POSITION);
        m_probe = manager->CreateSphere(m_blackBullParam->field_0x150, 10.0f, 0, CULLING_GROUP_BOSS,
                                        0, g_noOwner, g_zeroVector);
        if (m_probe) {
            m_probe->SetField0x2C(1);
            boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_probe));
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            if (attack) {
                attack->m_damage = 1.0f;
                attack->m_strength = ATTACK_LEVEL_4;
                attack->m_kindFlags = ATTACK_KIND_BULLET;
                attack->m_attackEnabled = true;
                attack->m_hitBeforeCallback = GetHitBeforeCallback();
            }
        }
    }
    return false;
}

void BlackBullCtrlUnit_FireExplosion::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.m_attacker;
    param.m_direction = param.m_point - m_center;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->m_damage;
}

BlackBullCtrlUnit_WaveRingFire::BlackBullCtrlUnit_WaveRingFire(BlackBullVarParam *param,
                                                               const Vector3 *center,
                                                               int spawnWalls)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_center = *center;
    m_spawnWalls = spawnWalls;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackBullParam->field_0x6C), 5);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetMatrixSource(&m_matrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
    m_scale = 0.0f;
    m_growth = m_blackBullParam->m_params.field_0x40 / 120.0f;
    m_matrix = g_identityMatrix;
    m_matrix.Scale(m_scale, 1.0f, m_scale);
    m_matrix.Translate(m_center);
    AudioManager::Instance()->Play(0x7B38, &m_center, 0, SE_OPTION_POSITION);
}

BlackBullCtrlUnit_WaveRingFire::~BlackBullCtrlUnit_WaveRingFire() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(0);
        effect->SetRotationSource(0);
        effect->RequestStop();
        effect.reset();
    }
    if (m_probe) {
        m_probe.reset();
    }
}

bool BlackBullCtrlUnit_WaveRingFire::Update(float arg) {
    if (m_probe) {
        m_probe.reset();
    }
    m_scale += m_growth * arg;
    m_matrix = g_identityMatrix;
    m_matrix.Translate(m_center);
    m_matrix.Scale(m_scale, 1.0f, m_scale);
    AudioManager::Instance()->Play(0x7B3A, &m_center, this, SE_OPTION_POSITION | SE_OPTION_RENEW, 0,
                                   3);

    Vector3 offset(m_blackBullParam->field_0x150 - m_center);
    float height = offset.y;
    offset.y = 0.0f;
    float distance = offset.Length();
    if (120.0f * m_scale > distance &&
        120.0f * m_scale - m_blackBullParam->m_params.field_0x4C < distance &&
        std::fabs(height) < m_blackBullParam->m_params.field_0x48) {
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        AudioManager::Instance()->Play(0x7B39, &m_blackBullParam->field_0x150, 0,
                                       SE_OPTION_POSITION);
        m_probe = manager->CreateSphere(m_blackBullParam->field_0x150, 10.0f, 0, CULLING_GROUP_BOSS,
                                        0, g_noOwner, g_zeroVector);
        if (m_probe) {
            m_probe->SetField0x2C(1);
            boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_probe));
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            if (attack) {
                attack->m_damage = 1.0f;
                attack->m_strength = ATTACK_LEVEL_4;
                attack->m_kindFlags = ATTACK_KIND_BULLET;
                attack->m_attackEnabled = true;
                attack->m_hitBeforeCallback = GetHitBeforeCallback();
            }
        }
    }

    if (120.0f * m_scale > m_blackBullParam->m_params.field_0x44) {
        if (m_spawnWalls) {
            Vector3 position;
            Vector3 velocity;
            position = m_center;
            velocity = g_zeroVector;
            if (m_blackBullParam->m_charInfo->m_position.z < 0.0f) {
                position.z += m_blackBullParam->m_params.field_0x44 - 60.0f;
                velocity.z = m_blackBullParam->m_params.field_0x40;
            } else {
                position.z -= m_blackBullParam->m_params.field_0x44 - 60.0f;
                velocity.z = -m_blackBullParam->m_params.field_0x40;
            }
            m_blackBullParam->AddCtrlUnit(
                new BlackBullCtrlUnit_WallFire(m_blackBullParam, &position, &velocity));

            position = m_center;
            velocity = g_zeroVector;
            if (m_blackBullParam->m_charInfo->m_position.x < 0.0f) {
                position.x += m_blackBullParam->m_params.field_0x44 - 60.0f;
                velocity.x = m_blackBullParam->m_params.field_0x40;
            } else {
                position.x -= m_blackBullParam->m_params.field_0x44 - 60.0f;
                velocity.x = -m_blackBullParam->m_params.field_0x40;
            }
            m_blackBullParam->AddCtrlUnit(
                new BlackBullCtrlUnit_WallFire(m_blackBullParam, &position, &velocity));
        }
        return true;
    }
    return false;
}

void BlackBullCtrlUnit_WaveRingFire::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.m_attacker;
    param.m_direction = param.m_point - m_center;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->m_damage;
}

BlackBullCtrlUnit_WallFire::BlackBullCtrlUnit_WallFire(BlackBullVarParam *param,
                                                       const Vector3 *position,
                                                       const Vector3 *velocity)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_position = m_start = *position;
    m_velocity = *velocity;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackBullParam->field_0x6C), 0xD);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        Vector3 rotation(g_zeroVector);
        rotation.y = m_yaw = std::atan2(-velocity->x, -velocity->z);
        effect->SetBaseRotation(rotation);
        effect->SetTranslationSource(&m_position);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
}

BlackBullCtrlUnit_WallFire::~BlackBullCtrlUnit_WallFire() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(0);
        effect->SetRotationSource(0);
        effect->RequestStop();
        effect.reset();
    }
    if (m_probe) {
        m_probe.reset();
    }
}

bool BlackBullCtrlUnit_WallFire::Update(float arg) {
    m_position += m_velocity * arg;
    AudioManager::Instance()->Play(0x7B3A, &m_position, this, SE_OPTION_POSITION | SE_OPTION_RENEW,
                                   0, 3);
    if (m_probe) {
        m_probe.reset();
    }

    Matrix34 matrix;
    matrix = g_identityMatrix;
    matrix.Translate(m_position);
    matrix.RotateY(m_yaw);
    /* The variables' field_0x150 in the wall's frame. */
    Vector3 local = matrix.Inverse().TransformPoint(m_blackBullParam->field_0x150);
    if (std::fabs(local.x) < 100.0f) {
        if (std::fabs(local.y) < m_blackBullParam->m_params.field_0x48 &&
            local.z < m_blackBullParam->m_params.field_0x4C - 60.0f && local.z > -60.0f) {
            CharaColliManager *manager = CharaColliManagerSingleton::Instance();
            m_probe = manager->CreateSphere(m_blackBullParam->field_0x150, 10.0f, 0,
                                            CULLING_GROUP_BOSS, 0, g_noOwner, g_zeroVector);
            AudioManager::Instance()->Play(0x7B39, &m_blackBullParam->field_0x150, 0,
                                           SE_OPTION_POSITION);
            if (m_probe) {
                m_probe->SetField0x2C(1);
                boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_probe));
                boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
                if (attack) {
                    attack->m_damage = 1.0f;
                    attack->m_strength = ATTACK_LEVEL_4;
                    attack->m_kindFlags = ATTACK_KIND_BULLET;
                    attack->m_attackEnabled = true;
                    attack->m_hitBeforeCallback = GetHitBeforeCallback();
                }
            }
        }
    }
    return m_position.Length() > std::sqrt(1280000.0f);
}

void BlackBullCtrlUnit_WallFire::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.m_attacker;
    param.m_direction = m_velocity;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->m_damage;
}

BlackBullCtrlUnit_Dizzy::BlackBullCtrlUnit_Dizzy(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_time = m_blackBullParam->m_params.field_0x78;
    m_rate = m_blackBullParam->m_params.field_0x7C / m_time;
}

BlackBullCtrlUnit_Dizzy::~BlackBullCtrlUnit_Dizzy() {}

bool BlackBullCtrlUnit_Dizzy::Update(float arg) {
    m_time -= arg;
    m_blackBullParam->m_charInfo->m_position.y -= arg * m_rate;
    if (m_time < 0.0f) {
        m_blackBullParam->field_0x125 = 1;
        return true;
    }
    if (m_blackBullParam->field_0x174 > m_blackBullParam->m_params.field_0x74) {
        m_blackBullParam->field_0x125 = 1;
        return true;
    }
    return false;
}

/* Event 0x5001 carries a sound number: the listed ones play sound 0x7B00 plus the number at the
 * boss's position. Event 0x5000's payload is kept in the variables (behaviour inferred). */
void BlackBullCtrlUnit_CheckMotionAttribute::OnMotionEvent(u16 id, void *payload) {
    switch (id) {
    case 0x5001:
        switch (*static_cast<s32 *>(payload)) {
        case 0x2E:
            AudioManager::Instance()->Play(0x7B2E, &m_blackBullParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            break;
        case 0x30:
            AudioManager::Instance()->Play(0x7B30, &m_blackBullParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            break;
        case 0x31:
            AudioManager::Instance()->Play(0x7B31, &m_blackBullParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            break;
        case 0x32:
            AudioManager::Instance()->Play(0x7B32, &m_blackBullParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            break;
        case 0x34:
            AudioManager::Instance()->Play(0x7B34, &m_blackBullParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            break;
        case 0x3C:
            AudioManager::Instance()->Play(0x7B3C, &m_blackBullParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            break;
        case 0x3D:
            AudioManager::Instance()->Play(0x7B3D, &m_blackBullParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            break;
        case 0x3E:
            AudioManager::Instance()->Play(0x7B3E, &m_blackBullParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            break;
        case 0x3F:
            AudioManager::Instance()->Play(0x7B3F, &m_blackBullParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            break;
        }
        break;
    case 0x5000:
        m_blackBullParam->field_0x184 = payload;
        break;
    }
}

BlackBullCtrlUnit_CheckMotionAttribute::~BlackBullCtrlUnit_CheckMotionAttribute() {}

bool BlackBullCtrlUnit_CheckMotionAttribute::Update(float arg) {
    return BossCtrlUnit_CheckMotionAttribute::Update(arg);
}
