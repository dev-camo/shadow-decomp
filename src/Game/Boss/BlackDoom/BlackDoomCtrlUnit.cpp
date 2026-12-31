/* The control units of the BLACK_DOOM boss (class names from RTTI). */
#include "Game/Boss/BlackDoom/BlackDoomCtrlUnit.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Boss/BlackDoom/BlackDoomVarParam.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossFile.h"
#include "Game/Camera/CameraModeFixLookChar.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/MaterialParam.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/ClumpAttribute.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Player/PlayerManage.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Boss/BossCharaColliImpl.h"
#include "Game/GameState/GameState.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/System/SharedList.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/Random.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionResultList;

BlackDoomCtrlUnit_GetStatus::BlackDoomCtrlUnit_GetStatus(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    m_phase = PHASE_PRE_MODE;
    //! @bug Nothing sets m_targetPosition, m_previousTargetPosition, m_playerPosition,
    //! m_sinceAttackTime or m_recentDamageTimer before this unit uses them: Update adds to the two
    //! timers before any reset, and reads m_targetPosition and m_previousTargetPosition even when
    //! it cannot lock the player, as this constructor may not. The camera, disk and boomerang units
    //! read m_playerPosition. Builds without SHADOW_MATCHING start the positions at the boss's
    //! position (set by BlackDoom::Init before it creates this unit) and the timers at 0.
#ifndef SHADOW_MATCHING
    m_blackDoomParam->m_targetPosition = m_blackDoomParam->m_charInfo->m_position;
    m_blackDoomParam->m_previousTargetPosition = m_blackDoomParam->m_charInfo->m_position;
    m_blackDoomParam->m_playerPosition = m_blackDoomParam->m_charInfo->m_position;
    m_blackDoomParam->m_sinceAttackTime = 0.0f;
    m_blackDoomParam->m_recentDamageTimer = 0.0f;
#endif

    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackDoomParam->m_previousTargetPosition = playerInfo->m_position;
    }
}

BlackDoomCtrlUnit_GetStatus::~BlackDoomCtrlUnit_GetStatus() {}

bool BlackDoomCtrlUnit_GetStatus::Update(float arg) {
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackDoomParam->m_playerPosition = playerInfo->m_position;
        if (!m_blackDoomParam->m_targetFixed) {
            m_blackDoomParam->m_targetPosition = playerInfo->m_position;
        }
        if (IsPlayerOnGround(playerInfo)) {
            m_blackDoomParam->m_playerOnGround = 1;
        } else {
            m_blackDoomParam->m_playerOnGround = 0;
        }
    }

    Vector3 offset(m_blackDoomParam->m_targetPosition - m_blackDoomParam->m_previousTargetPosition);
    if (offset.Length() > m_blackDoomParam->m_params.targetFollowSpeed * arg) {
        offset = offset.Normalized() * m_blackDoomParam->m_params.targetFollowSpeed * arg;
        m_blackDoomParam->m_targetPosition = m_blackDoomParam->m_previousTargetPosition + offset;
    }
    m_blackDoomParam->m_previousTargetPosition = m_blackDoomParam->m_targetPosition;

    offset = m_blackDoomParam->m_targetPosition - m_blackDoomParam->m_charInfo->m_position;
    offset.y = 0.0f;
    m_blackDoomParam->m_targetDistance = offset.Length();
    m_blackDoomParam->m_targetAngle = std::atan2(-offset.x, -offset.z);

    m_blackDoomParam->m_sinceAttackTime += arg;
    m_blackDoomParam->m_recentDamageTimer += arg;
    if (m_blackDoomParam->m_recentDamageTimer > m_blackDoomParam->m_params.recentDamageResetTime) {
        m_blackDoomParam->m_recentDamage = 0.0f;
    }
    if (m_blackDoomParam->m_recentDamage > m_blackDoomParam->m_params.recentDamageThreshold) {
        m_blackDoomParam->m_damageWaitScale = 0.9f;
    } else {
        m_blackDoomParam->m_damageWaitScale = 1.0f;
        m_blackDoomParam->m_recentDamageTimer = 0.0f;
    }

    float health = m_blackDoomParam->m_hp / m_blackDoomParam->m_fullHp;
    if (health <= 0.25f) {
        m_blackDoomParam->m_healthWaitScale = 0.7f;
    } else if (health <= 0.5f) {
        m_blackDoomParam->m_healthWaitScale = 0.85f;
    } else {
        m_blackDoomParam->m_healthWaitScale = 1.0f;
    }
    return false;
}

BlackDoomCtrlUnit_AttackCallback::BlackDoomCtrlUnit_AttackCallback(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    m_phase = PHASE_PRE_MODE;

    SharedList<CharaColliBase>::Iterator it;
    int index;
    for (it = m_blackDoomParam->m_charaColli->m_collis.Begin(), index = 0;
         it != m_blackDoomParam->m_charaColli->m_collis.End(); it++, index++) {
        if (index == 0) {
            boost::weak_ptr<CharaColliAttack> attackWeak =
                CharaColliManagerSingleton::Instance()->GetAttack(*it);
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            attack->m_hitBeforeCallback = GetHitBeforeCallback();
            attack->m_damageCallback = GetDamageCallback();
        }
    }
}

BlackDoomCtrlUnit_AttackCallback::~BlackDoomCtrlUnit_AttackCallback() {}

bool BlackDoomCtrlUnit_AttackCallback::Update(float arg) {
    return false;
}

/* The attack (param.m_attacker) and its owner are locked without a test, as in the original: the
 * attack calls this while it exists, and its owner is the boss's character info. */
void BlackDoomCtrlUnit_AttackCallback::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.m_attacker.lock()->m_owner.lock();
    param.m_direction = param.m_point - owner->m_position;
    param.m_damage = param.m_attacker.lock()->m_damage;
}

void BlackDoomCtrlUnit_AttackCallback::OnDamage(AttackCallbackParam &param) {
    if (m_blackDoomParam->m_invincible) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    param.m_result = ATTACK_RESULT_DAMAGED;

    m_blackDoomParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackDoomParam));
    Vector3 effectVector(g_zeroVector);
    LaunchEnemyEffectAtDirection(param.m_point, &effectVector, COMMON_EFFECT_HIT_A);

    float previousHealth = m_blackDoomParam->m_hp;
    m_blackDoomParam->m_hp = previousHealth - param.m_damage;
    if (m_blackDoomParam->m_hp < 0.0f) {
        m_blackDoomParam->m_hp = 0.0f;
    }
    float health = m_blackDoomParam->m_hp;
    m_blackDoomParam->m_comboDamage += param.m_damage;
    m_blackDoomParam->m_recentDamage += param.m_damage;
    StageStatus::Instance()->m_gauges.Add(HeroDarkGauges::HERO,
                                          (float)m_blackDoomParam->m_params.heroGaugePerDamage *
                                              param.m_damage);

    boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();
    if (health <= 0.0f) {
        m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_DEATH;
        return;
    }
    if (previousHealth / m_blackDoomParam->m_fullHp >= 0.5f &&
        health / m_blackDoomParam->m_fullHp < 0.5f) {
        m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_BELOW_HALF;
        return;
    }
    if (attack->m_kindFlags & ATTACK_KIND_HOMING_ATTACK) {
        m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_GET_ATK;
        return;
    }
}

/* The four points the boss circles (name inferred). */
static const Vector3 s_waypoints[4] = {
    Vector3(175.0f, 0.0f, 175.0f),
    Vector3(-175.0f, 0.0f, 175.0f),
    Vector3(-175.0f, 0.0f, -175.0f),
    Vector3(175.0f, 0.0f, -175.0f),
};

BlackDoomCtrlUnit_Move::BlackDoomCtrlUnit_Move(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
}

BlackDoomCtrlUnit_Move::~BlackDoomCtrlUnit_Move() {}

bool BlackDoomCtrlUnit_Move::Update(float arg) {
    m_blackDoomParam->m_previousPosition = m_blackDoomParam->m_charInfo->m_position;
    m_blackDoomParam->m_previousYaw = m_blackDoomParam->m_charInfo->m_rotation.y;

    if (!m_blackDoomParam->m_moveStopped) {
        float accel = m_blackDoomParam->m_moveAcceleration;
        accel -= m_blackDoomParam->m_moveSpeed * m_blackDoomParam->m_params.moveDrag;
        m_blackDoomParam->m_moveSpeed += accel * arg;
        float distance = m_blackDoomParam->m_moveSpeed * arg;

        if (m_blackDoomParam->m_orbitDir == 0) {
            if (RandomFloat() < 0.5f) {
                m_blackDoomParam->m_orbitDir = -1;
            } else {
                m_blackDoomParam->m_orbitDir = 1;
            }
        }
        if (m_blackDoomParam->m_nextWaypoint == -1) {
            m_blackDoomParam->m_nextWaypoint = 4.0f * RandomFloat();
            //! @bug RandomFloat can return 1.0f, so the first waypoint index can be 4, one past the
            //! end of s_waypoints, which the code below then reads. Builds without
            //! SHADOW_MATCHING cap the index at 3.
#ifndef SHADOW_MATCHING
            if (m_blackDoomParam->m_nextWaypoint > 3) {
                m_blackDoomParam->m_nextWaypoint = 3;
            }
#endif
        }

        float height = m_blackDoomParam->m_charInfo->m_position.y;
        if (m_blackDoomParam->m_orbitWaypoint == -1) {
            Vector3 offset(m_blackDoomParam->m_charInfo->m_position -
                           s_waypoints[m_blackDoomParam->m_nextWaypoint]);
            offset.y = 0.0f;
            m_blackDoomParam->m_orbitAngle = std::atan2(-offset.x, -offset.z);

            float approach = m_blackDoomParam->m_params.waypointOrbitRadius;
            if (approach < offset.Length()) {
                approach = std::sqrt(offset.LengthSquared() - approach * approach);
                float angle = std::atan(approach / m_blackDoomParam->m_params.waypointOrbitRadius);
                m_blackDoomParam->m_orbitAngle += m_blackDoomParam->m_orbitDir * angle;
            } else {
                approach -= offset.Length();
            }

            if (distance > approach) {
                m_blackDoomParam->m_orbitAngle +=
                    m_blackDoomParam->m_orbitDir *
                    (approach / m_blackDoomParam->m_params.waypointOrbitRadius);
                Vector3 direction(-std::sin(m_blackDoomParam->m_orbitAngle), 0.0f,
                                  -std::cos(m_blackDoomParam->m_orbitAngle));
                direction *= m_blackDoomParam->m_params.waypointOrbitRadius;
                m_blackDoomParam->m_charInfo->m_position =
                    direction + s_waypoints[m_blackDoomParam->m_nextWaypoint];
                m_blackDoomParam->m_orbitWaypoint = m_blackDoomParam->m_nextWaypoint;

                int choice;
                if (m_blackDoomParam->m_previousWaypoint != -1) {
                    choice = 2.0f * RandomFloat();
                } else {
                    choice = 3.0f * RandomFloat();
                }
                int count;
                int i;
                for (i = 0, count = 0; i < 4; i++) {
                    if (i != m_blackDoomParam->m_orbitWaypoint &&
                        i != m_blackDoomParam->m_previousWaypoint) {
                        if (count == choice) {
                            m_blackDoomParam->m_nextWaypoint = i;
                            break;
                        }
                        count++;
                    }
                }
            } else {
                Vector3 direction(-std::sin(m_blackDoomParam->m_orbitAngle), 0.0f,
                                  -std::cos(m_blackDoomParam->m_orbitAngle));
                direction *= m_blackDoomParam->m_params.waypointOrbitRadius;
                direction += s_waypoints[m_blackDoomParam->m_nextWaypoint];
                offset = direction - m_blackDoomParam->m_charInfo->m_position;
                offset.y = 0.0f;
                m_blackDoomParam->m_charInfo->m_position += offset.Normalized() * distance;
            }
        } else {
            Vector3 midpoint((s_waypoints[m_blackDoomParam->m_nextWaypoint] +
                              s_waypoints[m_blackDoomParam->m_orbitWaypoint]) *
                             0.5f);
            Vector3 offset(midpoint - s_waypoints[m_blackDoomParam->m_orbitWaypoint]);
            float exitAngle = std::atan2(-offset.x, -offset.z);
            float radius = m_blackDoomParam->m_params.waypointOrbitRadius;
            exitAngle -= m_blackDoomParam->m_orbitDir *
                         std::atan(std::sqrt(offset.LengthSquared() - radius * radius) /
                                   m_blackDoomParam->m_params.waypointOrbitRadius);
            float turn = exitAngle - m_blackDoomParam->m_orbitAngle;
            while (std::fabs(turn) > g_pi) {
                turn += turn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
            }

            if (std::fabs(turn * m_blackDoomParam->m_params.waypointOrbitRadius) < distance) {
                m_blackDoomParam->m_orbitAngle = exitAngle;
                Vector3 direction(-std::sin(m_blackDoomParam->m_orbitAngle), 0.0f,
                                  -std::cos(m_blackDoomParam->m_orbitAngle));
                direction *= m_blackDoomParam->m_params.waypointOrbitRadius;
                direction += s_waypoints[m_blackDoomParam->m_orbitWaypoint];
                distance -= turn * m_blackDoomParam->m_params.waypointOrbitRadius;
                offset = midpoint - direction;
                m_blackDoomParam->m_charInfo->m_position =
                    direction + offset.Normalized() * distance;
                m_blackDoomParam->m_previousWaypoint = m_blackDoomParam->m_orbitWaypoint;
                m_blackDoomParam->m_orbitWaypoint = -1;
                m_blackDoomParam->m_orbitDir *= -1;
            } else {
                m_blackDoomParam->m_orbitAngle +=
                    m_blackDoomParam->m_orbitDir *
                    (distance / m_blackDoomParam->m_params.waypointOrbitRadius);
                Vector3 direction(-std::sin(m_blackDoomParam->m_orbitAngle), 0.0f,
                                  -std::cos(m_blackDoomParam->m_orbitAngle));
                direction *= m_blackDoomParam->m_params.waypointOrbitRadius;
                m_blackDoomParam->m_charInfo->m_position =
                    direction + s_waypoints[m_blackDoomParam->m_orbitWaypoint];
            }
        }

        m_blackDoomParam->m_charInfo->m_position.y = height;
        if (m_blackDoomParam->m_recentDamage > m_blackDoomParam->m_params.recentDamageThreshold) {
            m_blackDoomParam->m_charInfo->m_position.y -=
                m_blackDoomParam->m_params.verticalMoveSpeed * arg;
            float lowest = m_blackDoomParam->m_homePosition.y - 40.0f;
            if (m_blackDoomParam->m_charInfo->m_position.y < lowest) {
                m_blackDoomParam->m_charInfo->m_position.y = lowest;
            }
        } else {
            m_blackDoomParam->m_charInfo->m_position.y +=
                m_blackDoomParam->m_params.verticalMoveSpeed * arg;
            if (m_blackDoomParam->m_charInfo->m_position.y > m_blackDoomParam->m_homePosition.y) {
                m_blackDoomParam->m_charInfo->m_position.y = m_blackDoomParam->m_homePosition.y;
            }
        }
    } else {
        m_blackDoomParam->m_moveSpeed = 0.0f;
    }

    if (!m_blackDoomParam->m_turnStopped) {
        float turn = m_blackDoomParam->m_targetAngle - m_blackDoomParam->m_charInfo->m_rotation.y;
        while (std::fabs(turn) > g_pi) {
            turn += turn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }
        m_blackDoomParam->m_turnSpeed = m_blackDoomParam->m_params.turnSpeed * (g_pi / 180.0f);
        if (std::fabs(turn) < m_blackDoomParam->m_turnSpeed * arg) {
            m_blackDoomParam->m_charInfo->m_rotation.y += turn;
            m_blackDoomParam->m_turnSpeed = 0.0f;
        } else {
            if (turn < 0.0f) {
                m_blackDoomParam->m_turnSpeed = -m_blackDoomParam->m_turnSpeed;
            }
            m_blackDoomParam->m_charInfo->m_rotation.y += m_blackDoomParam->m_turnSpeed * arg;
        }
    } else {
        m_blackDoomParam->m_turnSpeed = 0.0f;
    }

    m_blackDoomParam->m_remainingTurn =
        m_blackDoomParam->m_targetAngle - m_blackDoomParam->m_charInfo->m_rotation.y;
    while (std::fabs(m_blackDoomParam->m_remainingTurn) > g_pi) {
        m_blackDoomParam->m_remainingTurn +=
            m_blackDoomParam->m_remainingTurn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
    }
    return false;
}

BlackDoomCtrlUnit_FixLookCharCamera::BlackDoomCtrlUnit_FixLookCharCamera(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param), BossCtrlUnit_FixLookCharCamera(param) {}

/* The override of BossCtrlUnit_FixLookCharCamera::UpdateCondition: returns false while the
 * variables' m_fadeOut is set, and while m_playerPosition lies below the boss and within the
 * horizontal distance m_params.cameraDisableDist of it; otherwise true (behaviour from the
 * body). */
bool BlackDoomCtrlUnit_FixLookCharCamera::UpdateCondition() {
    Vector3 offset(m_blackDoomParam->m_playerPosition - m_blackDoomParam->m_charInfo->m_position);
    float height = offset.y;
    offset.y = 0.0f;
    if (m_blackDoomParam->m_fadeOut) {
        return false;
    }
    if (height < 0.0f && offset.Length() < m_blackDoomParam->m_params.cameraDisableDist) {
        return false;
    }
    return true;
}

BlackDoomCtrlUnit_Disk::BlackDoomCtrlUnit_Disk(BlackDoomVarParam *param, const Vector3 *position,
                                               Vector3 *velocity)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_position = *position;

    float speed = velocity->Length();
    velocity->y = 0.0f;
    m_velocity = velocity->Normalized() * speed;
    m_effectOffset = -velocity->Normalized() * 20.0f;
    m_effectOffset.y = -25.0f;
    m_velocity.y = -speed;
    AudioManager::Instance()->Play(SE_ZG050_FIREBALL1, &m_position, 0, SE_OPTION_POSITION);
    UpdateMatrices();
    m_radius = 25.0f;
    m_landed = 0;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->m_effectLaunchInfo),
        BLACK_DOOM_EFFECT_AT_SHOCKWAVE);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetMatrixSource(&m_effectMatrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
}

BlackDoomCtrlUnit_Disk::~BlackDoomCtrlUnit_Disk() {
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

/* Removes the collision object of the previous update and ends the unit; ends it as well once it
 * has travelled more than m_params.diskMaxGroundTravel after landing or is more than 1500 from the
 * origin. Otherwise it moves the disk and, when the path hits the ground, plays the landing effect
 * and sound (behaviour from the body). */
bool BlackDoomCtrlUnit_Disk::Update(float arg) {
    if (m_colli) {
        m_colli.reset();
        return true;
    }
    if (m_landed) {
        m_travel += arg * m_velocity.Length();
        if (m_travel > m_blackDoomParam->m_params.diskMaxGroundTravel) {
            return true;
        }
    }

    Vector3 previous(m_position);
    m_position += m_velocity * arg;
    if (m_position.y + m_effectOffset.y < m_blackDoomParam->m_homePosition.y - 40.0f) {
        m_position.y = m_blackDoomParam->m_homePosition.y - 40.0f - m_effectOffset.y;
        m_velocity.y = 0.0f;
    }
    m_previousPosition = m_position;
    UpdateMatrices();

    Line segment(previous, m_position);
    CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
        &segment, COLLISION_QUERY_LAND, CULLING_GROUP_ENEMY_ATTACK, 0, 0);
    if (hits) {
        CollisionDetail *detail = hits->GetFirst()->GetDetail();
        boost::shared_ptr<EffectElement> effect =
            Effect::PJS::EffectManagerPJS::Instance()
                ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->m_effectLaunchInfo),
                         BLACK_DOOM_EFFECT_HIT_SHOCKWAVE)
                .lock();
        if (effect) {
            effect->SetBasePosition(detail->GetPoint());
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
        AudioManager::Instance()->Play(SE_ZG052_FIREBALL3, &m_position, 0, SE_OPTION_POSITION);
        delete hits;
        m_landed = 1;
        m_travel = 0.0f;
    }

    if (m_position.Length() > 1500.0f) {
        return true;
    }
    AudioManager::Instance()->Play(SE_ZG051_FIREBALL2_LP, &m_position, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);

    Vector3 player(m_matrix.Inverse().TransformPoint(m_blackDoomParam->m_playerPosition));
    if (player.Length() < m_radius && std::fabs(player.x) < 10.0f) {
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        AudioManager::Instance()->Play(SE_ZG052_FIREBALL3, &m_position, 0, SE_OPTION_POSITION);
        m_colli = manager->CreateSphere(m_blackDoomParam->m_playerPosition, 10.0f, 0,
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

void BlackDoomCtrlUnit_Disk::UpdateMatrices() {
    float heading = std::atan2(-m_velocity.x, -m_velocity.z);
    m_matrix = g_identityMatrix;
    m_matrix.Translate(m_position);
    m_matrix.RotateY(heading);
    m_effectMatrix = g_identityMatrix;
    m_effectMatrix.Translate(m_position + m_effectOffset);
    m_effectMatrix.RotateY(heading);
}

/* Sets the hit's direction from the disk and takes the damage from the attack object, and plays
 * BLACK_DOOM_EFFECT_HIT_SHOCKWAVE at the hit position (behaviour from the body). */
void BlackDoomCtrlUnit_Disk::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.m_attacker;
    param.m_direction = param.m_point - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->m_damage;

    boost::shared_ptr<EffectElement> effect =
        Effect::PJS::EffectManagerPJS::Instance()
            ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->m_effectLaunchInfo),
                     BLACK_DOOM_EFFECT_HIT_SHOCKWAVE)
            .lock();
    if (effect) {
        effect->SetBasePosition(param.m_point);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
}

BlackDoomCtrlUnit_Meteor::BlackDoomCtrlUnit_Meteor(BlackDoomVarParam *param,
                                                   const Vector3 *position, const Vector3 *velocity)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_position = *position;
    m_velocity = *velocity;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->m_effectLaunchInfo),
        BLACK_DOOM_EFFECT_AT_METEOR);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(&m_position);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_colli =
        manager->CreateSphere(m_position, 8.0f, 0, CULLING_GROUP_BOSS, 0, g_noOwner, g_zeroVector);
    if (m_colli) {
        m_colli->SetWantsHitInfo(true);
        m_colli->SetPosition(m_position);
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
    m_hit = 0;

    m_target = Target::Create(Target::Status::Weapon);
    if (m_target) {
        m_target->SetPosition(m_position);
    }
    Vibration::StartWithPos(2, &m_position, Vibration::PAD_ALL);
}

BlackDoomCtrlUnit_Meteor::~BlackDoomCtrlUnit_Meteor() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(0);
        effect->RequestStop();
        effect.reset();
    }
    effect = Effect::PJS::EffectManagerPJS::Instance()
                 ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->m_effectLaunchInfo),
                          BLACK_DOOM_EFFECT_CLUSH_METEOR)
                 .lock();
    if (effect) {
        effect->SetBasePosition(m_position);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
    AudioManager::Instance()->Play(SE_ZG054_AEROLITE2, &m_position, 0, SE_OPTION_POSITION);
    if (m_colli) {
        m_colli.reset();
    }
    if (m_target) {
        m_target.reset();
    }
}

/* Ends the unit after a hit, when the path hits the ground (moving to the hit position) or more
 * than 1500 from the origin; otherwise moves the collision object and the target along (behaviour
 * from the body). */
bool BlackDoomCtrlUnit_Meteor::Update(float arg) {
    if (m_hit) {
        return true;
    }

    Vector3 previous(m_position);
    m_position += m_velocity * arg;
    Line segment(previous, m_position);
    CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
        &segment, COLLISION_QUERY_LAND, CULLING_GROUP_ENEMY_ATTACK, 0, 0);
    if (hits) {
        m_position = hits->GetFirst()->m_detail->GetPoint();
        delete hits;
        return true;
    }

    if (m_position.Length() > 1500.0f) {
        return true;
    }
    AudioManager::Instance()->Play(SE_ZG053_AEROLITE1_LP, &m_position, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    if (m_colli) {
        m_colli->SetPosition(m_position);
    }
    if (m_target) {
        m_target->SetPosition(m_position);
    }
    return false;
}

void BlackDoomCtrlUnit_Meteor::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.m_attacker;
    param.m_direction = param.m_point - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->m_damage;
    m_hit = 1;
}

void BlackDoomCtrlUnit_Meteor::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;
    m_hit = 1;
}

BlackDoomCtrlUnit_Boomerang::BlackDoomCtrlUnit_Boomerang(BlackDoomVarParam *param,
                                                         const Vector3 *position,
                                                         const Vector3 *velocity)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_position = *position;
    m_velocity = *velocity;
    m_radius = 40.0f;
    m_time = 0.0f;
    //! @bug m_lastPosition is first set by Update after a move, or by OnHitBefore, but the
    //! destructor plays its burst there. A unit destroyed before its first move (with the boss, or
    //! on the timeout path of the first update) reads it unset. Builds without SHADOW_MATCHING
    //! start it at the starting position.
#ifndef SHADOW_MATCHING
    m_lastPosition = m_position;
#endif

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->m_effectLaunchInfo),
        BLACK_DOOM_EFFECT_AT_BOOMERANG);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(&m_position);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
}

BlackDoomCtrlUnit_Boomerang::~BlackDoomCtrlUnit_Boomerang() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(0);
        effect->RequestStop();
        effect.reset();
    }
    effect = Effect::PJS::EffectManagerPJS::Instance()
                 ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->m_effectLaunchInfo),
                          BLACK_DOOM_EFFECT_HIT_BOOMERANG)
                 .lock();
    if (effect) {
        effect->SetBasePosition(m_lastPosition);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
    if (m_colli) {
        m_colli.reset();
    }
}

/* Ends the unit once m_time passes m_params.boomerangLifetime and after the update that created a
 * collision object. Otherwise it moves the boomerang; when the path hits the ground it moves to the
 * hit position, plays BLACK_DOOM_EFFECT_HIT_BOOMERANG and replaces the velocity with its negation
 * rotated by Matrix34::RotateY through twice the arcsine of the length of the cross product of the
 * negated direction and the ground's normal (behaviour from the body). */
bool BlackDoomCtrlUnit_Boomerang::Update(float arg) {
    m_time += arg;
    if (m_time > m_blackDoomParam->m_params.boomerangLifetime) {
        AudioManager::Instance()->Play(SE_ZG058_BOOMERANG4, &m_position, 0, SE_OPTION_POSITION);
        return true;
    }
    if (m_colli) {
        m_colli.reset();
        return true;
    }

    Vector3 previous(m_position);
    m_position += m_velocity * arg;
    m_lastPosition = m_position;
    Line segment(previous, m_position);
    CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
        &segment, COLLISION_QUERY_LAND, CULLING_GROUP_ENEMY_ATTACK, 0, 0);
    if (hits) {
        CollisionDetail *detail = hits->GetFirst()->GetDetail();
        m_position = detail->GetPoint();
        boost::shared_ptr<EffectElement> effect =
            Effect::PJS::EffectManagerPJS::Instance()
                ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->m_effectLaunchInfo),
                         BLACK_DOOM_EFFECT_HIT_BOOMERANG)
                .lock();
        if (effect) {
            effect->SetBasePosition(m_position);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
        AudioManager::Instance()->Play(SE_ZG057_BOOMERANG3, &m_position, 0, SE_OPTION_POSITION);

        Vector3 axis(Cross(-m_velocity.Normalized(), detail->GetFaceNormal()));
        Matrix34 rotation(g_identityMatrix);
        rotation.RotateY(2.0f * std::asin(axis.Length()));
        m_velocity = rotation.TransformDirection(-m_velocity);
        //! @bug The collision result list is not deleted here, unlike in the other units of this
        //! file, so each bounce leaks it.
#ifndef SHADOW_MATCHING
        delete hits;
#endif
    }

    AudioManager::Instance()->Play(SE_ZG056_BOOMERANG2_LP, &m_position, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    Vector3 offset(m_blackDoomParam->m_playerPosition - m_position);
    if (offset.Length() < m_radius && std::fabs(offset.y) < 10.0f) {
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        AudioManager::Instance()->Play(SE_ZG058_BOOMERANG4, &m_position, 0, SE_OPTION_POSITION);
        m_colli = manager->CreateSphere(m_blackDoomParam->m_playerPosition, 10.0f, 0,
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

void BlackDoomCtrlUnit_Boomerang::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.m_attacker;
    param.m_direction = param.m_point - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->m_damage;
    m_lastPosition = param.m_point;
}

void BlackDoomCtrlUnit_CheckMotionAttribute::OnMotionEvent(u16 id, void *payload) {
    switch (id) {
    case MOTION_EVENT_SOUND_FRAME:
        switch (static_cast<const EnemySoundEvent *>(payload)->number) {
        case 0x3B:
            AudioManager::Instance()->Play(
                SE_ZG059_THEEND, &m_blackDoomParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
            break;
        case 0:
            break;
        }
        break;
    case MOTION_EVENT_ATTRIBUTE:
        m_blackDoomParam->m_motionAttribute = static_cast<const EnemyMotionAttribute *>(payload);
        break;
    }
}

BlackDoomCtrlUnit_DispEye::BlackDoomCtrlUnit_DispEye(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param), m_clump(0), m_frame(0), m_materialParam(0) {
    m_phase = PHASE_AFTER_CTRL;
    RpClump *source = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_BOSS, BlackDoomFile::BLACKDOOMEYE_DFF));
    if (source) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        m_materialParam = new MaterialParam;
        if (m_materialParam) {
            m_materialParam->lightNum = 8;
            m_materialParam->SetAlpha(m_blackDoomParam->m_alpha);
            SetClumpMaterialParam(m_clump, m_materialParam);
        }
    }
}

BlackDoomCtrlUnit_DispEye::~BlackDoomCtrlUnit_DispEye() {
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
    if (m_materialParam) {
        delete m_materialParam;
        m_materialParam = 0;
    }
}

/* Places the eye at the boss's motion node 30 moved by m_modelOffset, and fades it with the boss
 * (behaviour from the body). */
bool BlackDoomCtrlUnit_DispEye::Update(float arg) {
    if (!m_blackDoomParam->m_motion || !m_frame) {
        return false;
    }
    MotionTransform *transform = stMtnGetNodeTransform(m_blackDoomParam->m_motion, 30);
    RwMatrix *matrix = &m_frame->modelling;
    MotionMatrixToRwMatrix(matrix, &transform->matrix);
    matrix->pos.x += m_blackDoomParam->m_modelOffset.x;
    matrix->pos.y += m_blackDoomParam->m_modelOffset.y;
    matrix->pos.z += m_blackDoomParam->m_modelOffset.z;
    RwFrameUpdateObjects(m_frame);
    if (m_materialParam) {
        m_materialParam->SetAlpha(m_blackDoomParam->m_alpha);
    }
    return false;
}

BlackDoomCtrlUnit_DispAura::BlackDoomCtrlUnit_DispAura(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param), m_clump(0), m_motionBinding(0),
      m_materialParam(0) {
    m_phase = PHASE_AFTER_CTRL;
    RpClump *source = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_BOSS, BlackDoomFile::BLACKDOOMGLARE_DFF));
    if (source) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        if (m_blackDoomParam->m_motion) {
            m_motionBinding = new MotionBinding(m_clump, m_blackDoomParam->m_motion);
        }
        m_materialParam = new MaterialParam;
        if (m_materialParam) {
            m_materialParam->lightNum = 8;
            m_materialParam->SetAlpha(m_blackDoomParam->m_alpha);
            SetClumpMaterialParam(m_clump, m_materialParam);
        }
    }
}

BlackDoomCtrlUnit_DispAura::~BlackDoomCtrlUnit_DispAura() {
    if (m_motionBinding) {
        delete m_motionBinding;
        m_motionBinding = 0;
    }
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
    if (m_materialParam) {
        delete m_materialParam;
        m_materialParam = 0;
    }
}

/* Plays the aura's motion at the boss's motion offset, fades it with the boss and plays
 * SE_ZG048_BDAURA_LP at the boss while the boss is visible (behaviour from the body). */
bool BlackDoomCtrlUnit_DispAura::Update(float arg) {
    if (m_motionBinding) {
        m_motionBinding->Update(&m_blackDoomParam->m_modelOffset);
    }
    if (m_materialParam) {
        m_materialParam->SetAlpha(m_blackDoomParam->m_alpha);
    }
    if (m_blackDoomParam->m_alpha > 0.0f) {
        AudioManager::Instance()->Play(SE_ZG048_BDAURA_LP,
                                       &m_blackDoomParam->m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    }
    return false;
}
