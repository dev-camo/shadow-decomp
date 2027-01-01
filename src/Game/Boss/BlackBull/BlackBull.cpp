/* The control units shared by the BlackBull bosses (class names from RTTI). The file name is
 * inferred from the classes and the link order: most files of this folder are linked in
 * alphabetical order, and this one stands in front of BlackBull0412.cpp. Definitions are in address
 * order. */
#include "Game/Boss/BlackBull/BlackBull.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Player/PlayerManage.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Boss/BossCharaColliImpl.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/System/SharedList.h"
#include "Game/Math/SafeAcos.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionResultList;
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"

using Sonicteam::System::Geometry::Line;

/* Transforms target into matrix's local space using fabs(z) as depth (so targets behind matrix are
 * treated like those in front), clamps the local x/y slope vector length to tan(maxAngle) (when
 * fabs(z) < 0.0001, returns if the x/y length is also < 0.0001 and otherwise scales it to
 * tan(maxAngle)), then applies separate X and Y rotations atan(y) and atan(-x). Single-axis turns
 * stay within maxAngle, while diagonal turns can exceed it (behaviour from the body; name
 * inferred). */
void TurnMatrixTowardTarget(Matrix34 *matrix, const Vector3 &target, float maxAngle) {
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
    m_phase = PHASE_PRE_MODE;
    //! @bug BlackBullVarParam leaves m_targetPosition and m_previousTargetPosition unset. The only
    //! player-dependent stores are this constructor's copy of the player position into
    //! m_previousTargetPosition and Update's copy into m_targetPosition (while m_targetLocked is
    //! clear), each only when the player can be locked. Update then subtracts
    //! m_previousTargetPosition from m_targetPosition on every call, before its own clamp of
    //! m_targetPosition and its unconditional copy of m_targetPosition into
    //! m_previousTargetPosition. So without a locked player here and on the first update, the first
    //! subtraction reads unset values. Builds without SHADOW_MATCHING start both at the boss's
    //! position (set by BlackBull0412::Init before it creates this unit).
#ifndef SHADOW_MATCHING
    m_blackBullParam->m_targetPosition = m_blackBullParam->m_charInfo->m_position;
    m_blackBullParam->m_previousTargetPosition = m_blackBullParam->m_charInfo->m_position;
#endif
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackBullParam->m_previousTargetPosition = playerInfo->m_position;
    }
}

BlackBullCtrlUnit_GetStatus::~BlackBullCtrlUnit_GetStatus() {}

bool BlackBullCtrlUnit_GetStatus::Update(float arg) {
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackBullParam->m_playerPosition = playerInfo->m_position;
        if (!m_blackBullParam->m_targetLocked) {
            m_blackBullParam->m_targetPosition = playerInfo->m_position;
        }
        if (IsPlayerGrinding(playerInfo)) {
            m_blackBullParam->m_playerGrinding = 1;
        } else {
            m_blackBullParam->m_playerGrinding = 0;
        }
        if (IsPlayerOnGround(playerInfo)) {
            m_blackBullParam->m_playerOnGround = 1;
        } else {
            m_blackBullParam->m_playerOnGround = 0;
        }
    }

    Vector3 offset(m_blackBullParam->m_targetPosition - m_blackBullParam->m_previousTargetPosition);
    if (offset.Length() > m_blackBullParam->m_params.targetFollowSpeed * arg) {
        offset = offset.Normalized() * m_blackBullParam->m_params.targetFollowSpeed * arg;
        m_blackBullParam->m_targetPosition = m_blackBullParam->m_previousTargetPosition + offset;
    }
    m_blackBullParam->m_previousTargetPosition = m_blackBullParam->m_targetPosition;

    offset = m_blackBullParam->m_targetPosition - m_blackBullParam->m_charInfo->m_position;
    offset.y = 0.0f;
    m_blackBullParam->m_targetDistance = offset.Length();
    m_blackBullParam->m_targetOrbitAngle =
        std::atan2(-m_blackBullParam->m_targetPosition.x, -m_blackBullParam->m_targetPosition.z);
    m_blackBullParam->m_targetAngle = std::atan2(-offset.x, -offset.z);
    m_blackBullParam->m_orbitAngle = std::atan2(-m_blackBullParam->m_charInfo->m_position.x,
                                                -m_blackBullParam->m_charInfo->m_position.z);
    return false;
}

BlackBullCtrlUnit_AttackCallback::BlackBullCtrlUnit_AttackCallback(BlackBullVarParam *param,
                                                                   int index)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    m_phase = PHASE_PRE_MODE;

    SharedList<CharaColliBase>::Iterator it;
    int i;
    for (it = m_blackBullParam->m_charaColli->m_collis.Begin(), i = 0;
         it != m_blackBullParam->m_charaColli->m_collis.End(); it++, i++) {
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
    if (m_blackBullParam->m_invincible) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    m_blackBullParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackBullParam));
    Vector3 effectVector(g_zeroVector);
    LaunchEnemyEffectAtDirection(param.m_point, &effectVector, COMMON_EFFECT_HIT_C);
    param.m_result = ATTACK_RESULT_DAMAGED;
}

void BlackBullCtrlUnit_AttackCallbackEye::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.m_attacker.lock()->m_owner.lock();
    param.m_direction = param.m_point - owner->m_position;
    param.m_damage = param.m_attacker.lock()->m_damage;
}

void BlackBullCtrlUnit_AttackCallbackEye::OnDamage(AttackCallbackParam &param) {
    if (m_blackBullParam->m_invincible) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    param.m_result = ATTACK_RESULT_DAMAGED;

    m_blackBullParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackBullParam));
    Vector3 effectVector(g_zeroVector);
    LaunchEnemyEffectAtDirection(param.m_point, &effectVector, COMMON_EFFECT_HIT_A);

    float previousHealth = m_blackBullParam->m_hp;
    m_blackBullParam->m_hp = previousHealth - param.m_damage;
    if (m_blackBullParam->m_hp < 0.0f) {
        m_blackBullParam->m_hp = 0.0f;
    }
    float health = m_blackBullParam->m_hp;
    m_blackBullParam->m_comboDamage += param.m_damage;
    StageStatus::Instance()->m_gauges.Add(HeroDarkGauges::HERO,
                                          (float)m_blackBullParam->m_params.heroGaugePerDamage *
                                              param.m_damage);

    boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();
    if (attack->m_kindFlags & (ATTACK_KIND_BULLET | ATTACK_KIND_STICK | ATTACK_KIND_LASER |
                               ATTACK_KIND_EXPLOSION | ATTACK_KIND_HOMING_BULLET)) {
        m_blackBullParam->m_weaponDamage += param.m_damage;
    }
    /* A hit with flag 8 also knocks the boss away from where it was hit. */
    if (attack->m_kindFlags & ATTACK_KIND_HOMING_ATTACK) {
        Vector3 push(param.m_direction);
        push.y = 0.0f;
        push.Normalize();
        push *= m_blackBullParam->m_params.knockOffSpeed;
        m_blackBullParam->AddCtrlUnit(new BlackBullCtrlUnit_KnockOff(m_blackBullParam, &push));
    }
    if (health <= 0.0f) {
        m_blackBullParam->m_nextMode = BlackBullCtrlUnit::MODE_DEATH;
        return;
    }
    if (previousHealth / m_blackBullParam->m_fullHp > 0.5f &&
        health / m_blackBullParam->m_fullHp <= 0.5f) {
        m_blackBullParam->m_nextMode = BlackBullCtrlUnit::MODE_BELOW_HALF;
        return;
    }
    if (attack->m_kindFlags & ATTACK_KIND_HOMING_ATTACK) {
        m_blackBullParam->m_nextMode = BlackBullCtrlUnit::MODE_GET_ATK;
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
    if (m_blackBullParam->m_invincible) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    param.m_result = ATTACK_RESULT_DAMAGED;

    m_blackBullParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackBullParam));
    Vector3 effectVector(g_zeroVector);
    LaunchEnemyEffectAtDirection(param.m_point, &effectVector, COMMON_EFFECT_HIT_C);
}

BlackBullCtrlUnit_Move::BlackBullCtrlUnit_Move(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
}

BlackBullCtrlUnit_Move::~BlackBullCtrlUnit_Move() {}

bool BlackBullCtrlUnit_Move::Update(float arg) {
    float yaw = m_blackBullParam->m_targetAngle;
    if (!m_blackBullParam->m_moveStopped) {
        Vector3 offset(m_blackBullParam->m_goalPosition - m_blackBullParam->m_charInfo->m_position);
        Vector3 acceleration(offset * m_blackBullParam->m_params.moveSpring);
        acceleration -= m_blackBullParam->m_velocity * m_blackBullParam->m_params.moveDrag;
        m_blackBullParam->m_velocity += acceleration * arg;
        m_blackBullParam->m_charInfo->m_position += m_blackBullParam->m_velocity * arg;
        if (m_blackBullParam->m_faceVelocity &&
            m_blackBullParam->m_goalDistance > m_blackBullParam->m_params.arrivalDistance) {
            yaw = std::atan2(-m_blackBullParam->m_velocity.x, -m_blackBullParam->m_velocity.z);
        }
    } else {
        m_blackBullParam->m_velocity = g_zeroVector;
    }
    m_blackBullParam->m_goalDistance =
        (m_blackBullParam->m_goalPosition - m_blackBullParam->m_charInfo->m_position).Length();

    if (!m_blackBullParam->m_turnStopped) {
        float turn = yaw - m_blackBullParam->m_charInfo->m_rotation.y;
        while (std::fabs(turn) > g_pi) {
            turn += turn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }
        float acceleration = turn * m_blackBullParam->m_params.turnSpring;
        acceleration -= m_blackBullParam->m_turnSpeed * m_blackBullParam->m_params.turnDrag;
        m_blackBullParam->m_turnSpeed += acceleration * arg;
        m_blackBullParam->m_charInfo->m_rotation.y += m_blackBullParam->m_turnSpeed * arg;
    } else {
        m_blackBullParam->m_turnSpeed = 0.0f;
    }

    m_blackBullParam->m_remainingTurn = yaw - m_blackBullParam->m_charInfo->m_rotation.y;
    while (std::fabs(m_blackBullParam->m_remainingTurn) > g_pi) {
        m_blackBullParam->m_remainingTurn +=
            m_blackBullParam->m_remainingTurn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
    }
    return false;
}

BlackBullCtrlUnit_KnockOff::BlackBullCtrlUnit_KnockOff(BlackBullVarParam *param,
                                                       const Vector3 *velocity)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_velocity = *velocity;
    if (m_blackBullParam->m_params.knockOffDeflectAngle > 0.0f) {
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
        float limit = m_blackBullParam->m_params.knockOffDeflectAngle * (g_pi / 180.0f);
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
    if (speed < m_blackBullParam->m_params.knockOffDecel) {
        return true;
    }
    m_velocity *= 1.0f - m_blackBullParam->m_params.knockOffDecel / speed;
    m_blackBullParam->m_charInfo->m_position += m_velocity * arg;
    return false;
}

BlackBullCtrlUnit_AdjustEye::BlackBullCtrlUnit_AdjustEye(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_callback = GetMotionCallback();
    stMtnSetNodeCallback(m_blackBullParam->m_motion, 0x1394, DispatchMotionCallback, &m_callback);
    m_weight = 0.0f;
}

BlackBullCtrlUnit_AdjustEye::~BlackBullCtrlUnit_AdjustEye() {
    stMtnSetNodeCallback(m_blackBullParam->m_motion, 0x1394, 0, 0);
}

bool BlackBullCtrlUnit_AdjustEye::Update(float arg) {
    if (m_blackBullParam->m_eyeTrackEnabled) {
        m_weight += m_blackBullParam->m_params.eyeTrackBlendRate * arg;
        if (m_weight > 1.0f) {
            m_weight = 1.0f;
        }
    } else {
        m_weight -= m_blackBullParam->m_params.eyeTrackBlendRate * arg;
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
    TurnMatrixTowardTarget(&turned, m_blackBullParam->m_targetPosition, g_pi / 3.0f);
    Matrix34 blended = SlerpMatrix(&node, &turned, m_weight);
    Matrix34ToMotionMatrix(param.matrix, &blended);
}

BlackBullCtrlUnit_AdjustNeck::BlackBullCtrlUnit_AdjustNeck(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_callback = GetMotionCallback();
    stMtnSetNodeCallback(m_blackBullParam->m_motion, 0x1392, DispatchMotionCallback, &m_callback);
    m_weight = 0.0f;
}

BlackBullCtrlUnit_AdjustNeck::~BlackBullCtrlUnit_AdjustNeck() {
    stMtnSetNodeCallback(m_blackBullParam->m_motion, 0x1392, 0, 0);
}

bool BlackBullCtrlUnit_AdjustNeck::Update(float arg) {
    if (m_blackBullParam->m_neckTrackEnabled) {
        m_weight += m_blackBullParam->m_params.neckTrackBlendRate * arg;
        if (m_weight > 1.0f) {
            m_weight = 1.0f;
        }
    } else {
        m_weight -= m_blackBullParam->m_params.neckTrackBlendRate * arg;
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
    Vector3 target(m_blackBullParam->m_targetPosition);
    Vector3 position(node.At(0, 3), node.At(1, 3), node.At(2, 3));

    /* The target may be no higher than the node, less so the further away it is. */
    Vector3 offset(target - position);
    offset.y = 0.0f;
    float scale = (1000.0f - offset.Length()) / 1000.0f;
    float limit = scale < 0.0f ? 0.0f : position.y * scale;
    if (target.y > limit) {
        target.y = limit;
    }

    turned.RotateX(m_blackBullParam->m_neckPitchOffset * (g_pi / 180.0f));
    TurnMatrixTowardTarget(&turned, target, g_pi / 6.0f);
    turned.RotateX(-m_blackBullParam->m_neckPitchOffset * (g_pi / 180.0f));
    Matrix34 blended = SlerpMatrix(&node, &turned, m_weight);
    Matrix34ToMotionMatrix(param.matrix, &blended);
}

BlackBullCtrlUnit_FireBall::BlackBullCtrlUnit_FireBall(BlackBullVarParam *param,
                                                       const Vector3 *position,
                                                       const Vector3 *velocity, int kind)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_position = m_start = *position;
    m_velocity = *velocity;
    m_radius = m_blackBullParam->m_params.fireBallRadius;
    field_0x14 = 0.0f;
    m_kind = kind;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackBullParam->m_effectLaunchInfo),
        BLACK_BULL_EFFECT_FIREBALL);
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
    m_colli = manager->CreateSphere(m_position, m_radius, 0, CULLING_GROUP_BOSS, 0, g_noOwner,
                                    g_zeroVector);
    if (m_colli) {
        m_colli->SetWantsHitInfo(true);
        boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_colli));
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
    if (m_colli) {
        m_colli.reset();
    }
}

bool BlackBullCtrlUnit_FireBall::Update(float arg) {
    bool landed = false;
    Vector3 previous(m_position);
    m_position += m_velocity * arg;

    Line segment(previous, m_position);
    CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
        &segment, COLLISION_QUERY_LAND, CULLING_GROUP_ENEMY_ATTACK, 0, 0);
    if (hits) {
        m_position = hits->GetFirst()->m_detail->GetPoint();
        landed = true;
        delete hits;
    }

    if ((m_position - m_start).Length() > m_blackBullParam->m_params.fireBallMaxDistance) {
        return true;
    }
    AudioManager::Instance()->Play(SE_ZB055_FIRE1, &m_position, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    if (landed) {
        switch (m_kind) {
        case KIND_EXPLOSION:
            m_blackBullParam->AddCtrlUnit(new BlackBullCtrlUnit_FireExplosion(
                m_blackBullParam, &m_position, m_blackBullParam->m_params.fireExplosionRadius));
            break;
        case KIND_WAVE_RING:
            m_blackBullParam->AddCtrlUnit(
                new BlackBullCtrlUnit_WaveRingFire(m_blackBullParam, &m_position, 0));
            break;
        case KIND_WAVE_RING_WALLS:
            m_blackBullParam->AddCtrlUnit(
                new BlackBullCtrlUnit_WaveRingFire(m_blackBullParam, &m_position, 1));
            break;
        }
        return true;
    }
    if (m_colli) {
        m_colli->SetPosition(m_position);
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
    m_phase = PHASE_POST_MODE;
    m_center = *center;
    m_maxRadius = maxRadius;
    m_radius = -1.0f;
    m_time = 0.0f;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackBullParam->m_effectLaunchInfo),
        BLACK_BULL_EFFECT_FIRE_BALL_HIT);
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
    if (m_colli) {
        m_colli.reset();
    }
}

bool BlackBullCtrlUnit_FireExplosion::Update(float arg) {
    if (m_colli) {
        m_colli.reset();
    }
    m_time += arg;
    if (m_radius < 0.0f && m_time > 0.167f) {
        m_radius = m_maxRadius;
        AudioManager::Instance()->Play(SE_ZB056_FIRE2, &m_center, 0, SE_OPTION_POSITION);
    }
    if (m_time > 0.5f) {
        return true;
    }

    Vector3 offset(m_blackBullParam->m_playerPosition - m_center);
    if (offset.Length() < m_radius) {
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        AudioManager::Instance()->Play(SE_ZB057_FIRE3, &m_blackBullParam->m_playerPosition, 0,
                                       SE_OPTION_POSITION);
        m_colli = manager->CreateSphere(m_blackBullParam->m_playerPosition, 10.0f, 0,
                                        CULLING_GROUP_BOSS, 0, g_noOwner, g_zeroVector);
        if (m_colli) {
            m_colli->SetWantsHitInfo(true);
            boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_colli));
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
    m_phase = PHASE_POST_MODE;
    m_center = *center;
    m_spawnWalls = spawnWalls;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackBullParam->m_effectLaunchInfo),
        BLACK_BULL_EFFECT_SUPER_FLAME);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetMatrixSource(&m_matrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
    m_scale = 0.0f;
    m_growth = m_blackBullParam->m_params.fireWaveSpeed / 120.0f;
    m_matrix = g_identityMatrix;
    m_matrix.Scale(m_scale, 1.0f, m_scale);
    m_matrix.Translate(m_center);
    AudioManager::Instance()->Play(SE_ZB056_FIRE2, &m_center, 0, SE_OPTION_POSITION);
}

BlackBullCtrlUnit_WaveRingFire::~BlackBullCtrlUnit_WaveRingFire() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(0);
        effect->SetRotationSource(0);
        effect->RequestStop();
        effect.reset();
    }
    if (m_colli) {
        m_colli.reset();
    }
}

bool BlackBullCtrlUnit_WaveRingFire::Update(float arg) {
    if (m_colli) {
        m_colli.reset();
    }
    m_scale += m_growth * arg;
    m_matrix = g_identityMatrix;
    m_matrix.Translate(m_center);
    m_matrix.Scale(m_scale, 1.0f, m_scale);
    AudioManager::Instance()->Play(SE_ZB058_FIRE4, &m_center, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);

    Vector3 offset(m_blackBullParam->m_playerPosition - m_center);
    float height = offset.y;
    offset.y = 0.0f;
    float distance = offset.Length();
    if (120.0f * m_scale > distance &&
        120.0f * m_scale - m_blackBullParam->m_params.fireWaveThickness < distance &&
        std::fabs(height) < m_blackBullParam->m_params.fireWaveHalfHeight) {
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        AudioManager::Instance()->Play(SE_ZB057_FIRE3, &m_blackBullParam->m_playerPosition, 0,
                                       SE_OPTION_POSITION);
        m_colli = manager->CreateSphere(m_blackBullParam->m_playerPosition, 10.0f, 0,
                                        CULLING_GROUP_BOSS, 0, g_noOwner, g_zeroVector);
        if (m_colli) {
            m_colli->SetWantsHitInfo(true);
            boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_colli));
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

    if (120.0f * m_scale > m_blackBullParam->m_params.fireWaveMaxRadius) {
        if (m_spawnWalls) {
            Vector3 position;
            Vector3 velocity;
            position = m_center;
            velocity = g_zeroVector;
            if (m_blackBullParam->m_charInfo->m_position.z < 0.0f) {
                position.z += m_blackBullParam->m_params.fireWaveMaxRadius - 60.0f;
                velocity.z = m_blackBullParam->m_params.fireWaveSpeed;
            } else {
                position.z -= m_blackBullParam->m_params.fireWaveMaxRadius - 60.0f;
                velocity.z = -m_blackBullParam->m_params.fireWaveSpeed;
            }
            m_blackBullParam->AddCtrlUnit(
                new BlackBullCtrlUnit_WallFire(m_blackBullParam, &position, &velocity));

            position = m_center;
            velocity = g_zeroVector;
            if (m_blackBullParam->m_charInfo->m_position.x < 0.0f) {
                position.x += m_blackBullParam->m_params.fireWaveMaxRadius - 60.0f;
                velocity.x = m_blackBullParam->m_params.fireWaveSpeed;
            } else {
                position.x -= m_blackBullParam->m_params.fireWaveMaxRadius - 60.0f;
                velocity.x = -m_blackBullParam->m_params.fireWaveSpeed;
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
    m_phase = PHASE_POST_MODE;
    m_position = m_start = *position;
    m_velocity = *velocity;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackBullParam->m_effectLaunchInfo),
        BLACK_BULL_EFFECT_SUPER_FLAME_B);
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
    if (m_colli) {
        m_colli.reset();
    }
}

bool BlackBullCtrlUnit_WallFire::Update(float arg) {
    m_position += m_velocity * arg;
    AudioManager::Instance()->Play(SE_ZB058_FIRE4, &m_position, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    if (m_colli) {
        m_colli.reset();
    }

    Matrix34 matrix;
    matrix = g_identityMatrix;
    matrix.Translate(m_position);
    matrix.RotateY(m_yaw);
    /* The variables' m_playerPosition in the wall's frame. */
    Vector3 local = matrix.Inverse().TransformPoint(m_blackBullParam->m_playerPosition);
    if (std::fabs(local.x) < 100.0f) {
        if (std::fabs(local.y) < m_blackBullParam->m_params.fireWaveHalfHeight &&
            local.z < m_blackBullParam->m_params.fireWaveThickness - 60.0f && local.z > -60.0f) {
            CharaColliManager *manager = CharaColliManagerSingleton::Instance();
            m_colli = manager->CreateSphere(m_blackBullParam->m_playerPosition, 10.0f, 0,
                                            CULLING_GROUP_BOSS, 0, g_noOwner, g_zeroVector);
            AudioManager::Instance()->Play(SE_ZB057_FIRE3, &m_blackBullParam->m_playerPosition, 0,
                                           SE_OPTION_POSITION);
            if (m_colli) {
                m_colli->SetWantsHitInfo(true);
                boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_colli));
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
    m_phase = PHASE_POST_MODE;
    m_time = m_blackBullParam->m_params.dizzyDuration;
    m_rate = m_blackBullParam->m_params.dizzyDropHeight / m_time;
}

BlackBullCtrlUnit_Dizzy::~BlackBullCtrlUnit_Dizzy() {}

bool BlackBullCtrlUnit_Dizzy::Update(float arg) {
    m_time -= arg;
    m_blackBullParam->m_charInfo->m_position.y -= arg * m_rate;
    if (m_time < 0.0f) {
        m_blackBullParam->m_dizzyFinished = 1;
        return true;
    }
    if (m_blackBullParam->m_comboDamage > m_blackBullParam->m_params.maxComboDamage) {
        m_blackBullParam->m_dizzyFinished = 1;
        return true;
    }
    return false;
}

/* MOTION_EVENT_SOUND_FRAME carries a sound number: the listed ones play sound 0x7B00 plus the
 * number at the boss's position. The payload of MOTION_EVENT_ATTRIBUTE is kept in the variables
 * (behaviour inferred). */
void BlackBullCtrlUnit_CheckMotionAttribute::OnMotionEvent(u16 id, void *payload) {
    switch (id) {
    case MOTION_EVENT_SOUND_FRAME:
        switch (static_cast<const EnemySoundEvent *>(payload)->number) {
        case 0x2E:
            AudioManager::Instance()->Play(
                SE_ZB046_VOICE1, &m_blackBullParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
            break;
        case 0x30:
            AudioManager::Instance()->Play(
                SE_ZB048_VOICE3, &m_blackBullParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
            break;
        case 0x31:
            AudioManager::Instance()->Play(
                SE_ZB049_VOICE4, &m_blackBullParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
            break;
        case 0x32:
            AudioManager::Instance()->Play(
                SE_ZB050_VOICE5, &m_blackBullParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
            break;
        case 0x34:
            AudioManager::Instance()->Play(
                SE_ZB052_FLYING, &m_blackBullParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
            break;
        case 0x3C:
            AudioManager::Instance()->Play(
                SE_ZB060_VOICE7, &m_blackBullParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
            break;
        case 0x3D:
            AudioManager::Instance()->Play(
                SE_ZB061_DEAD1, &m_blackBullParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
            break;
        case 0x3E:
            AudioManager::Instance()->Play(
                SE_ZB062_VOICE8, &m_blackBullParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
            break;
        case 0x3F:
            AudioManager::Instance()->Play(SE_ZB063_RUSH, &m_blackBullParam->m_charInfo->m_position,
                                           0, SE_OPTION_POSITION);
            break;
        }
        break;
    case MOTION_EVENT_ATTRIBUTE:
        m_blackBullParam->m_motionAttribute = static_cast<const EnemyMotionAttribute *>(payload);
        break;
    }
}

BlackBullCtrlUnit_CheckMotionAttribute::~BlackBullCtrlUnit_CheckMotionAttribute() {}

bool BlackBullCtrlUnit_CheckMotionAttribute::Update(float arg) {
    return BossCtrlUnit_CheckMotionAttribute::Update(arg);
}
