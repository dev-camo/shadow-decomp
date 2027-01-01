/* The control units of the Heavy Dog bosses (class names from RTTI). The file name is inferred from
 * the classes and the link order: most files of this folder are linked in alphabetical order, and
 * this one stands in front of HeavyDog0410.cpp. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Math/AngleConversion.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/Boss/HeavyDog/HeavyDog.h"
#include "Game/Boss/HeavyDog/HeavyDogVarParam.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/System/MaterialParam.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/GadgetUserData.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Gadget/Common/ScatteringWeapon.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Boss/MotionCallbackContainer.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerManage.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Boss/BossCharaColliImpl.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/StageStatus.h"
#include "Game/Common/Target.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/System/SharedList.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Common/TextureUVAnimManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <string>
#include "Game/Collision/RangeDesc.h"
#include "Game/Collision/RangeSphereShape.h"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Range::RangeDesc;
using SonicteamUSA::System::Range::RangeSphereShape;

/* Copies the player's position to m_playerPosition and m_targetPosition, then moves
 * m_previousTargetPosition towards m_targetPosition by at most m_params.targetFollowSpeed per unit
 * of time and keeps the result in both. From the boss to that point it stores the height
 * (m_targetHeightDiff), the horizontal distance (m_targetDistance) and the direction
 * (m_targetAngle); m_targetOrbitAngle gets the direction of m_targetPosition from the origin, or
 * the player's facing when that point is within 10 units of the origin, and m_orbitAngle the
 * boss's own direction from the origin. The target (m_target) follows m_targetPosition; without
 * one, the lock-on target (m_lockonTarget) is given the player's current target.
 *
 * The player lock can fail in the constructor, in Update, or both. With both locks: all points
 * come from the player. Constructor lock only: m_targetPosition and m_playerPosition stay unset
 * and Update measures from the unset m_targetPosition. Update lock only: Update smooths from the
 * unset m_previousTargetPosition and can write the result to m_targetPosition. Neither: all three
 * stay unset, and a point within 10 units of the origin also reads the facing through the null
 * player pointer. Builds without SHADOW_MATCHING start the three points at the boss's position and
 * use the boss's facing when there is no player, so every combination reads defined values. */
HeavyDogCtrlUnit_GetStatus::HeavyDogCtrlUnit_GetStatus(HeavyDogVarParam *param)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    m_phase = PHASE_PRE_MODE;

    //! @bug m_targetPosition, m_previousTargetPosition and m_playerPosition are set only from the
    //! player's position, so when the lock fails here and in the first Update, Update reads unset
    //! values. Builds without SHADOW_MATCHING start all three at the boss's position (set by
    //! HeavyDog0410::Init and HeavyDog0510::Init before they create this unit).
#ifndef SHADOW_MATCHING
    m_heavyDogParam->m_targetPosition = m_heavyDogParam->m_charInfo->m_position;
    m_heavyDogParam->m_previousTargetPosition = m_heavyDogParam->m_charInfo->m_position;
    m_heavyDogParam->m_playerPosition = m_heavyDogParam->m_charInfo->m_position;
#endif
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_heavyDogParam->m_previousTargetPosition = playerInfo->m_position;
    }
}

HeavyDogCtrlUnit_GetStatus::~HeavyDogCtrlUnit_GetStatus() {}

bool HeavyDogCtrlUnit_GetStatus::Update(float arg) {
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_heavyDogParam->m_playerPosition = playerInfo->m_position;
        m_heavyDogParam->m_targetPosition = playerInfo->m_position;
    }

    Vector3 offset(m_heavyDogParam->m_targetPosition - m_heavyDogParam->m_previousTargetPosition);
    if (offset.Length() > m_heavyDogParam->m_params.targetFollowSpeed * arg) {
        offset = offset.Normalized() * m_heavyDogParam->m_params.targetFollowSpeed * arg;
        m_heavyDogParam->m_targetPosition = m_heavyDogParam->m_previousTargetPosition + offset;
    }
    m_heavyDogParam->m_previousTargetPosition = m_heavyDogParam->m_targetPosition;

    offset = m_heavyDogParam->m_targetPosition - m_heavyDogParam->m_charInfo->m_position;
    m_heavyDogParam->m_targetHeightDiff = std::fabs(offset.y);
    offset.y = 0.0f;
    m_heavyDogParam->m_targetDistance = offset.Length();
    m_heavyDogParam->m_targetAngle = std::atan2(-offset.x, -offset.z);
    if (m_heavyDogParam->m_targetPosition.Length() < 10.0f) {
        //! @bug The original reads the player's facing here even when the lock failed (a null
        //! playerInfo). Builds without SHADOW_MATCHING use the boss's own facing then.
#ifdef SHADOW_MATCHING
        m_heavyDogParam->m_targetOrbitAngle = playerInfo->m_rotation.y;
#else
        if (playerInfo) {
            m_heavyDogParam->m_targetOrbitAngle = playerInfo->m_rotation.y;
        } else {
            m_heavyDogParam->m_targetOrbitAngle = m_heavyDogParam->m_charInfo->m_rotation.y;
        }
#endif
    } else {
        m_heavyDogParam->m_targetOrbitAngle =
            std::atan2(-m_heavyDogParam->m_targetPosition.x, -m_heavyDogParam->m_targetPosition.z);
    }
    m_heavyDogParam->m_orbitAngle = std::atan2(-m_heavyDogParam->m_charInfo->m_position.x,
                                               -m_heavyDogParam->m_charInfo->m_position.z);

    if (m_heavyDogParam->m_target) {
        m_heavyDogParam->m_target->SetPosition(m_heavyDogParam->m_targetPosition);
    } else if (playerInfo) {
        boost::shared_ptr<Player::PlayerBase> playerBase =
            boost::dynamic_pointer_cast<Player::PlayerBase>(playerInfo);
        if (playerBase && playerBase->m_target) {
            m_heavyDogParam->m_lockonTarget->SetTarget(playerBase->m_target->GetTarget());
        }
    }
    return false;
}

/* Installs OnHitBefore and OnDamage of this unit (GetHitBeforeCallback and GetDamageCallback) on
 * the attack object of the variables' collision object of index colliIndex. The attack object is
 * not checked for null. */
HeavyDogCtrlUnit_AttackCallback::HeavyDogCtrlUnit_AttackCallback(HeavyDogVarParam *param,
                                                                 int colliIndex)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    m_phase = PHASE_PRE_MODE;

    SharedList<CharaColliBase>::Iterator it;
    int index;
    for (it = m_heavyDogParam->m_charaColli->m_collis.Begin(), index = 0;
         it != m_heavyDogParam->m_charaColli->m_collis.End(); it++, index++) {
        if (index == colliIndex) {
            boost::weak_ptr<CharaColliAttack> attackWeak =
                CharaColliManagerSingleton::Instance()->GetAttack(*it);
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            attack->m_hitBeforeCallback = GetHitBeforeCallback();
            attack->m_damageCallback = GetDamageCallback();
        }
    }
}

void HeavyDogCtrlUnit_AttackCallbackBody::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.m_attacker.lock()->m_owner.lock();
    param.m_direction = param.m_point - owner->m_position;
    param.m_damage = param.m_attacker.lock()->m_damage;
}

void HeavyDogCtrlUnit_AttackCallbackBody::OnDamage(AttackCallbackParam &param) {
    if (m_heavyDogParam->m_invincible) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    param.m_result = ATTACK_RESULT_DAMAGED;
}

void HeavyDogCtrlUnit_AttackCallbackCanopy::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.m_attacker.lock()->m_owner.lock();
    param.m_direction = param.m_point - owner->m_position;
    param.m_damage = param.m_attacker.lock()->m_damage;
}

/* Hit callback of the canopy. The boss's health (m_hp) loses the hit's damage. While
 * more than one launcher is left, the selected launcher's health (m_launcherHealth) loses it too;
 * when that runs out, a launcher is destroyed (the next intact one when the last launcher is
 * selected, otherwise the selected one, whose selection then moves on) and m_launcherHealth gets
 * m_params.launcherHealth back. The state then becomes 7 when the boss's health fell from above
 * half to half or less of m_fullHp with this hit, or else 8 when the health is used up. */
void HeavyDogCtrlUnit_AttackCallbackCanopy::OnDamage(AttackCallbackParam &param) {
    if (m_heavyDogParam->m_invincible) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    param.m_result = ATTACK_RESULT_DAMAGED;
    m_heavyDogParam->m_damaged = 1;
    m_heavyDogParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_heavyDogParam));
    StageStatus::Instance()->m_gauges.Add(
        HeroDarkGauges::DARK,
        (float)m_heavyDogParam->m_params.canopyDarkGaugePerDamage * param.m_damage);

    float before = m_heavyDogParam->m_hp;
    m_heavyDogParam->m_hp -= param.m_damage;
    if (m_heavyDogParam->m_hp < 0.0f) {
        m_heavyDogParam->m_hp = 0.0f;
    }
    float after = m_heavyDogParam->m_hp;

    if (m_heavyDogParam->m_remainingLaunchers > 1) {
        m_heavyDogParam->m_launcherHealth -= param.m_damage;
        if (m_heavyDogParam->m_launcherHealth < 0.0f) {
            if (m_heavyDogParam->m_selectedLauncher == m_heavyDogParam->m_launcherCount - 1) {
                int next = m_heavyDogParam->m_selectedLauncher;
                do {
                    next++;
                    if (next == m_heavyDogParam->m_launcherCount) {
                        next = 0;
                    }
                } while (!m_heavyDogParam->m_launchers[next].active ||
                         m_heavyDogParam->m_launchers[next].destroyed);
                m_heavyDogParam->m_launchers[next].destroyed = 1;
            } else {
                m_heavyDogParam->m_launchers[m_heavyDogParam->m_selectedLauncher].destroyed = 1;
                do {
                    if (++m_heavyDogParam->m_selectedLauncher == m_heavyDogParam->m_launcherCount) {
                        m_heavyDogParam->m_selectedLauncher = 0;
                    }
                } while (
                    !m_heavyDogParam->m_launchers[m_heavyDogParam->m_selectedLauncher].active ||
                    m_heavyDogParam->m_launchers[m_heavyDogParam->m_selectedLauncher].destroyed);
            }
            m_heavyDogParam->m_launcherHealth += m_heavyDogParam->m_params.launcherHealth;
            m_heavyDogParam->m_remainingLaunchers--;
        }
    }
    if (before / m_heavyDogParam->m_fullHp > 0.5f && after / m_heavyDogParam->m_fullHp <= 0.5f) {
        m_heavyDogParam->m_nextMode = HeavyDogCtrlUnit::MODE_BELOW_HALF;
        return;
    }

    if (m_heavyDogParam->m_hp <= 0.0f) {
        m_heavyDogParam->m_nextMode = HeavyDogCtrlUnit::MODE_DESTROY;
        return;
    }
}

HeavyDogCtrlUnit_Rotate::HeavyDogCtrlUnit_Rotate(HeavyDogVarParam *param)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
}

HeavyDogCtrlUnit_Rotate::~HeavyDogCtrlUnit_Rotate() {}

/* Turns the boss towards the selected launcher's heading subtracted from m_targetAngle, or, while
 * the boss is moving (its velocity m_velocity faster than 0.0001, with m_faceVelocity set,
 * m_moveStopped clear and m_destinationDistance above m_params.arrivalDistance), towards its own
 * direction of movement. The turn speed is m_params.turnSpeed degrees per unit of time, kept in
 * m_turnSpeed with the turn's sign; no turn happens while m_turnStopped is set. m_remainingTurn
 * keeps the remaining turn. */
bool HeavyDogCtrlUnit_Rotate::Update(float arg) {
    float heading = m_heavyDogParam->m_targetAngle -
                    m_heavyDogParam->m_launchers[m_heavyDogParam->m_selectedLauncher].yawOffset;
    if (!m_heavyDogParam->m_moveStopped && m_heavyDogParam->m_faceVelocity &&
        m_heavyDogParam->m_velocity.Length() > 0.0001 &&
        m_heavyDogParam->m_destinationDistance > m_heavyDogParam->m_params.arrivalDistance) {
        heading = std::atan2(-m_heavyDogParam->m_velocity.x, -m_heavyDogParam->m_velocity.z);
    } else {
        while (std::fabs(heading) > g_pi) {
            heading += heading > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }
    }

    if (!m_heavyDogParam->m_turnStopped) {
        float turn = heading - m_heavyDogParam->m_charInfo->m_rotation.y;
        while (std::fabs(turn) > g_pi) {
            turn += turn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }
        m_heavyDogParam->m_turnSpeed = DegreesToRadians(m_heavyDogParam->m_params.turnSpeed);
        if (std::fabs(turn) < m_heavyDogParam->m_turnSpeed * arg) {
            m_heavyDogParam->m_charInfo->m_rotation.y += turn;
            m_heavyDogParam->m_turnSpeed = 0.0f;
        } else {
            if (turn < 0.0f) {
                m_heavyDogParam->m_turnSpeed = -m_heavyDogParam->m_turnSpeed;
            }
            m_heavyDogParam->m_charInfo->m_rotation.y += m_heavyDogParam->m_turnSpeed * arg;
        }
    } else {
        m_heavyDogParam->m_turnSpeed = 0.0f;
    }

    m_heavyDogParam->m_remainingTurn = heading - m_heavyDogParam->m_charInfo->m_rotation.y;
    while (std::fabs(m_heavyDogParam->m_remainingTurn) > g_pi) {
        m_heavyDogParam->m_remainingTurn +=
            m_heavyDogParam->m_remainingTurn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
    }
    return false;
}

/* Takes the next launcher entry of the variables (m_index is -1 when all g_heavyDogMaxLaunchers (7)
 * are taken or a part could not be created). Every launcher except the last registers its node's
 * motion callback after creating a 10-unit collision sphere on node `node` and a lock-on target;
 * the last one only registers the callback.
 *
 * When the collision object or the target cannot be created, m_index becomes -1 after the entry was
 * set up, yet the motion callback is still registered, and a collision object created before a
 * failed target keeps its damage callback. Update returns at once for such a launcher, but the two
 * callbacks do not check m_index (see their comments). */
HeavyDogCtrlUnit_RocketLauncher::HeavyDogCtrlUnit_RocketLauncher(HeavyDogVarParam *param, int node)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    if (m_heavyDogParam->m_launcherCount >= g_heavyDogMaxLaunchers) {
        m_index = -1;
        return;
    }
    m_index = m_heavyDogParam->m_launcherCount++;
    m_heavyDogParam->m_remainingLaunchers++;
    m_node = node;
    m_aimAngle = 0.0f;
    m_loaded = 0;
    m_aimed = 0;
    m_aiming = 0;
    m_heavyDogParam->m_launchers[m_index].active = 1;
    m_heavyDogParam->m_launchers[m_index].destroyed = 0;
    m_heavyDogParam->m_launchers[m_index].fireRequested = 0;
    m_heavyDogParam->m_launchers[m_index].yawOffset = 0.0f;

    if (m_heavyDogParam->m_charInfo && m_heavyDogParam->m_motion) {
        if (m_heavyDogParam->m_launcherCount != g_heavyDogMaxLaunchers) {
            CharaColliManager *manager = CharaColliManagerSingleton::Instance();
            RangeSphereShape sphere(Vector3(0.0f, 0.0f, 0.0f), 10.0f);
            /* One range and the terminating entry. */
            RangeDesc ranges[2] = {{{RANGE_SPHERE, &sphere}, 0x100000, m_node}};
            m_colli = manager->CreateGeneralBone(m_heavyDogParam->m_charInfo, ranges,
                                                 m_heavyDogParam->m_motion, CULLING_GROUP_BOSS, 0);
            if (m_colli) {
                m_colli->SetWantsHitInfo(true);
                boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_colli));
                boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
                if (attack) {
                    attack->m_attackEnabled = false;
                    attack->m_defense = ATTACK_LEVEL_1;
                    attack->m_damageEnabled = true;
                    attack->m_damageCallback = GetDamageCallback();
                }
            } else {
                m_index = -1;
            }
            m_target = Target::Create(boost::weak_ptr<CharInfo>(m_heavyDogParam->m_charInfo),
                                      Target::Status::Homing | Target::Status::Weapon |
                                          Target::Status::LookAt);
            if (!m_target) {
                m_index = -1;
            }
        }
        m_callback = GetMotionCallback();
        stMtnSetNodeCallback(m_heavyDogParam->m_motion, m_node, DispatchMotionCallback,
                             &m_callback);
    }
    m_reloadTime = 0.0f;
}

HeavyDogCtrlUnit_RocketLauncher::~HeavyDogCtrlUnit_RocketLauncher() {
    m_colli.reset();
    m_target.reset();
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

/* Returns true for a launcher without an entry (m_index -1). A launcher whose entry's presence byte
 * (active) is clear drops its collision object and target. A destroyed launcher clears its entry's
 * presence, spawns a pickup weapon (Weapon::Kind::RocketLauncher4, ammo m_params.launcherDropAmmo)
 * from its node away from node 4010 (SpawnScatteringWeapon) and starts explosion effect 0xB there.
 * Otherwise it reloads for m_params.launcherReloadTime and, once loaded and asked to fire
 * (m_aimed), fires a rocket (the same kind) backwards from node m_node + 1 and hands the selection
 * to the next intact launcher. A launcher that is not firing starts aiming (m_aiming) when its
 * entry's fireRequested is set and the turn speed (m_turnSpeed) is below 0.0001; fireRequested is
 * cleared on every update that gets this far. Its target is lockable only while the variables'
 * m_damageDisabled is clear. */
bool HeavyDogCtrlUnit_RocketLauncher::Update(float arg) {
    if (m_index < 0) {
        return true;
    }
    if (!m_heavyDogParam->m_launchers[m_index].active) {
        if (m_colli) {
            m_colli.reset();
        }
        if (m_target) {
            m_target.reset();
        }
        return false;
    }
    m_frameTime = arg;

    if (m_heavyDogParam->m_launchers[m_index].destroyed) {
        m_heavyDogParam->m_launchers[m_index].active = 0;
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix,
                               &stMtnGetNodeTransform(m_heavyDogParam->m_motion, m_node)->matrix);
        Vector3 position(GetTranslation(&matrix));
        //! @bug QuatToRotation converts for ROTATE_ORDER_ZXY alone and returns zero angles for this
        //! order, so the weapon always starts without the launcher's rotation.
        Angle3 rotation = QuatToRotation(Quat::FromMatrix(matrix), ROTATE_ORDER_XYZ);
        MotionMatrixToMatrix34(&matrix,
                               &stMtnGetNodeTransform(m_heavyDogParam->m_motion, 4010)->matrix);
        Vector3 away(position - GetTranslation(&matrix));
        away = away.Normalized() * 20.0f;
        SpawnScatteringWeapon(position, rotation, away, Weapon::Kind::RocketLauncher4,
                              m_heavyDogParam->m_params.launcherDropAmmo);
        Vector3 effectVector(g_zeroVector);
        LaunchEnemyEffectAtDirection(position, &effectVector, COMMON_EFFECT_ROBO_DEAD);
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->m_effectLaunchInfo),
            HEAVY_DOG_EFFECT_MSL_CRUSHED);
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        if (effect) {
            effect->SetBasePosition(position);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
        return false;
    }

    m_reloadTime += arg;
    if (m_reloadTime > m_heavyDogParam->m_params.launcherReloadTime) {
        m_reloadTime = m_heavyDogParam->m_params.launcherReloadTime;
        m_loaded = 1;
    }
    if (m_aimed && m_loaded) {
        MotionTransform *barrel = stMtnGetNodeTransform(m_heavyDogParam->m_motion, m_node + 1);
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix, &barrel->matrix);
        matrix.RotateX(g_pi);
        Vector3 offset(0.0f, 0.0f, 0.0f);
        offset = matrix.TransformPoint(offset);
        Weapon::Bullet::BulletParam shot(boost::weak_ptr<CharInfo>(m_heavyDogParam->m_charInfo),
                                         m_heavyDogParam->m_lockonTarget,
                                         Weapon::Bullet::Side::Enemy, &matrix, &offset);
        Weapon::Bullet::Create(Weapon::Kind::RocketLauncher4, shot);
        matrix.RotateX(g_pi);
        Weapon::PlayShootEffect(Weapon::Kind::RocketLauncher4, matrix);
        m_loaded = 0;
        m_aimed = 0;
        m_aiming = 0;
        m_reloadTime = 0.0f;
        do {
            if (++m_heavyDogParam->m_selectedLauncher == m_heavyDogParam->m_launcherCount) {
                m_heavyDogParam->m_selectedLauncher = 0;
            }
        } while (!m_heavyDogParam->m_launchers[m_heavyDogParam->m_selectedLauncher].active ||
                 m_heavyDogParam->m_launchers[m_heavyDogParam->m_selectedLauncher].destroyed);
    } else if (m_heavyDogParam->m_launchers[m_index].fireRequested && !m_aiming &&
               std::fabs(m_heavyDogParam->m_turnSpeed) < 0.0001) {
        m_aiming = 1;
    }
    m_heavyDogParam->m_launchers[m_index].fireRequested = 0;

    if (m_target) {
        if (m_heavyDogParam->m_damageDisabled != 0 && m_target->IsEnabled()) {
            m_target->ClearFlags(Target::Status::Enabled);
        } else if (m_heavyDogParam->m_damageDisabled == 0 && !m_target->IsEnabled()) {
            m_target->SetFlags(Target::Status::Enabled);
        }
    }
    return false;
}

/* Hit callback of the launcher's collision object. The variables' m_hp (the boss's health) and the
 * launcher's own health (m_launcherHealth) both lose the hit's damage. A launcher whose health runs
 * out is destroyed (destroyed of its entry) and m_launcherHealth gets m_params.launcherHealth back;
 * when it was the selected launcher, the selection moves on to the next launcher that is still
 * present and not destroyed. Once the boss's health has fallen from above half to half or less of
 * m_fullHp, its state becomes 7. */
void HeavyDogCtrlUnit_RocketLauncher::OnDamage(AttackCallbackParam &param) {
    if (m_heavyDogParam->m_invincible) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    param.m_result = ATTACK_RESULT_DAMAGED;
    m_heavyDogParam->m_damaged = 1;
    StageStatus::Instance()->m_gauges.Add(
        HeroDarkGauges::DARK,
        (float)m_heavyDogParam->m_params.launcherDarkGaugePerDamage * param.m_damage);
    m_heavyDogParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_heavyDogParam));

    float before = m_heavyDogParam->m_hp;
    m_heavyDogParam->m_hp -= param.m_damage;
    if (m_heavyDogParam->m_hp < 0.0f) {
        m_heavyDogParam->m_hp = 0.0f;
    }
    float after = m_heavyDogParam->m_hp;

    m_heavyDogParam->m_launcherHealth -= param.m_damage;
    if (m_heavyDogParam->m_launcherHealth < 0.0f) {
        //! @bug A launcher whose target could not be created keeps this callback with m_index -1
        //! (see the constructor), and the original then writes before m_launchers. Builds without
        //! SHADOW_MATCHING skip the entry for such a launcher.
#ifdef SHADOW_MATCHING
        m_heavyDogParam->m_launchers[m_index].destroyed = 1;
#else
        if (m_index >= 0) {
            m_heavyDogParam->m_launchers[m_index].destroyed = 1;
        }
#endif
        if (m_heavyDogParam->m_selectedLauncher == m_index) {
            do {
                if (++m_heavyDogParam->m_selectedLauncher == m_heavyDogParam->m_launcherCount) {
                    m_heavyDogParam->m_selectedLauncher = 0;
                }
            } while (!m_heavyDogParam->m_launchers[m_heavyDogParam->m_selectedLauncher].active ||
                     m_heavyDogParam->m_launchers[m_heavyDogParam->m_selectedLauncher].destroyed);
        }
        m_heavyDogParam->m_launcherHealth += m_heavyDogParam->m_params.launcherHealth;
        m_heavyDogParam->m_remainingLaunchers--;
    }

    if (before / m_heavyDogParam->m_fullHp > 0.5f && after / m_heavyDogParam->m_fullHp <= 0.5f) {
        m_heavyDogParam->m_nextMode = HeavyDogCtrlUnit::MODE_BELOW_HALF;
        return;
    }
}

/* Motion callback of node m_node. A launcher whose entry's presence byte is clear keeps its
 * explosion effect, if any, on the node and scales the node to nothing. Every launcher but the
 * last raises its barrel while it is the selected launcher and aiming (m_aiming), at
 * m_params.launcherAimSpeed degrees per unit of time up to the angle from straight up to
 * m_targetPosition plus m_params.launcherAimOffset degrees, at most 45 degrees, and is aimed
 * (m_aimed) once it gets there; otherwise it lowers the barrel back to 0. The last launcher is
 * aimed as soon as it aims. The target follows the node, and the entry's yawOffset gets the node's
 * heading in the frame of node 4010, wrapped into [-pi, pi]. */
void HeavyDogCtrlUnit_RocketLauncher::OnMotionCallback(_stMtnCallbackParam &param) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, param.matrix);
    Vector3 position(GetTranslation(&matrix));

    //! @bug The constructor registers this callback even when it leaves m_index at -1, and the
    //! original then reads before m_launchers here and below. Builds without SHADOW_MATCHING
    //! leave the node unchanged for such a launcher.
#ifndef SHADOW_MATCHING
    if (m_index < 0) {
        return;
    }
#endif
    if (!m_heavyDogParam->m_launchers[m_index].active) {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        if (effect) {
            effect->SetBasePosition(position);
        }
        matrix.Scale(0.0f, 0.0f, 0.0f);
        Matrix34ToMotionMatrix(param.matrix, &matrix);
        return;
    }

    if (m_index != m_heavyDogParam->m_launcherCount - 1) {
        if (m_index == m_heavyDogParam->m_selectedLauncher && m_aiming) {
            Vector3 offset(m_heavyDogParam->m_targetPosition - position);
            float height = offset.y;
            offset.y = 0.0f;
            float limit = std::atan2(offset.Length(), height);
            limit += DegreesToRadians(m_heavyDogParam->m_params.launcherAimOffset);
            if (limit > 45.0f * (g_pi / 180.0f)) {
                limit = 45.0f * (g_pi / 180.0f);
            }
            m_aimAngle +=
                m_frameTime * (m_heavyDogParam->m_params.launcherAimSpeed * (g_pi / 180.0f));
            if (m_aimAngle > limit) {
                m_aimAngle = limit;
                m_aimed = 1;
            }
        } else {
            m_aimAngle -=
                m_frameTime * (m_heavyDogParam->m_params.launcherAimSpeed * (g_pi / 180.0f));
            if (m_aimAngle < 0.0f) {
                m_aimAngle = 0.0f;
            }
        }
        matrix.RotateX(m_aimAngle);
        Matrix34ToMotionMatrix(param.matrix, &matrix);
    } else if (m_aiming) {
        m_aimed = 1;
    }

    if (m_target) {
        m_target->SetPosition(position);
    }

    MotionTransform *body = stMtnGetNodeTransform(m_heavyDogParam->m_motion, 4010);
    if (body) {
        MotionMatrixToMatrix34(&matrix, &body->matrix);
        position = matrix.Inverse().TransformPoint(position);
        m_heavyDogParam->m_launchers[m_index].yawOffset = std::atan2(-position.x, -position.z);
        while (std::fabs(m_heavyDogParam->m_launchers[m_index].yawOffset) > g_pi) {
            m_heavyDogParam->m_launchers[m_index].yawOffset +=
                m_heavyDogParam->m_launchers[m_index].yawOffset > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }
    }
}

HeavyDogCtrlUnit_Engine::HeavyDogCtrlUnit_Engine(HeavyDogVarParam *param, int node)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_node = node;
    m_flag = 0;
    m_angle = 0.0f;
    m_angularSpeed = 0.0f;
    if (m_heavyDogParam->m_motion) {
        m_positionCallback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&HeavyDogCtrlUnit_Engine::OnPositionNode, this, _1));
        stMtnSetNodeCallback(m_heavyDogParam->m_motion, m_node, DispatchMotionCallback,
                             &m_positionCallback);
        m_tiltCallback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&HeavyDogCtrlUnit_Engine::OnTiltNode, this, _1));
        stMtnSetNodeCallback(m_heavyDogParam->m_motion, m_node + 1, DispatchMotionCallback,
                             &m_tiltCallback);
        m_exhaustCallback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&HeavyDogCtrlUnit_Engine::OnExhaustNode, this, _1));
        stMtnSetNodeCallback(m_heavyDogParam->m_motion, m_node + 10, DispatchMotionCallback,
                             &m_exhaustCallback);
        stMtnSetNodeCallback(m_heavyDogParam->m_motion, m_node + 11, DispatchMotionCallback,
                             &m_exhaustCallback);
        stMtnSetNodeCallback(m_heavyDogParam->m_motion, m_node + 12, DispatchMotionCallback,
                             &m_exhaustCallback);
        m_backExhaustCallback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&HeavyDogCtrlUnit_Engine::OnBackExhaustNode, this, _1));
        stMtnSetNodeCallback(m_heavyDogParam->m_motion, m_node + 20, DispatchMotionCallback,
                             &m_backExhaustCallback);
        stMtnSetNodeCallback(m_heavyDogParam->m_motion, m_node + 21, DispatchMotionCallback,
                             &m_backExhaustCallback);
    }
}

HeavyDogCtrlUnit_Engine::~HeavyDogCtrlUnit_Engine() {
    boost::shared_ptr<EffectElement> effect;
    for (int i = 0; i < 5; i++) {
        effect = m_effects[i].lock();
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
    }
}

bool HeavyDogCtrlUnit_Engine::Update(float arg) {
    m_frameTime = arg;
    return false;
}

/* Motion callback of node m_node: while the variables' m_battleActive is set, keeps the node's
 * translation in m_position and resets the node's matrix to a pure translation there. */
void HeavyDogCtrlUnit_Engine::OnPositionNode(_stMtnCallbackParam &param) {
    if (!m_heavyDogParam->m_battleActive) {
        return;
    }
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, param.matrix);
    m_position = GetTranslation(&matrix);
    matrix = g_identityMatrix;
    matrix.Translate(m_position);
    Matrix34ToMotionMatrix(param.matrix, &matrix);
}

/* Motion callback of node m_node + 1: tilts the node about its x axis by m_angle, within 20
 * degrees either way. The tilt accelerates by 20 degrees per unit of time squared towards the
 * sign of the boss's vertical acceleration (the variables' m_acceleration) when it exceeds
 * m_params.engineTiltAccel, and by 40 forwards while the horizontal acceleration is below
 * m_params.engineTiltAccel or does not point against the offset from m_position to the node,
 * backwards (with m_flag set, which lets the exhaust callbacks show their effects) while it does.
 */
void HeavyDogCtrlUnit_Engine::OnTiltNode(_stMtnCallbackParam &param) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, param.matrix);
    Vector3 nodePosition(GetTranslation(&matrix));
    Vector3 offset(nodePosition - m_position);
    Vector3 bossAcceleration(m_heavyDogParam->m_acceleration);

    float angularAcceleration = 0.0f;
    if (bossAcceleration.y > m_heavyDogParam->m_params.engineTiltAccel) {
        angularAcceleration += DegreesToRadians(20.0f);
    }
    if (bossAcceleration.y < -m_heavyDogParam->m_params.engineTiltAccel) {
        angularAcceleration -= DegreesToRadians(20.0f);
    }
    bossAcceleration.y = 0.0f;
    if (bossAcceleration.Length() < m_heavyDogParam->m_params.engineTiltAccel) {
        m_flag = 0;
        angularAcceleration += DegreesToRadians(40.0f);
    } else if (Dot(bossAcceleration, offset) < 0.0f) {
        m_flag = 1;
        angularAcceleration -= DegreesToRadians(40.0f);
    } else {
        m_flag = 0;
        angularAcceleration += DegreesToRadians(40.0f);
    }

    m_angularSpeed += angularAcceleration * m_frameTime;
    m_angle += m_angularSpeed * m_frameTime;
    if (m_angle < DegreesToRadians(-20.0f)) {
        m_angle = DegreesToRadians(-20.0f);
        m_angularSpeed = 0.0f;
    }
    if (m_angle > DegreesToRadians(20.0f)) {
        m_angle = DegreesToRadians(20.0f);
        m_angularSpeed = 0.0f;
    }
    matrix.RotateX(m_angle);
    Matrix34ToMotionMatrix(param.matrix, &matrix);
}

/* Motion callback of nodes m_node + 10 to + 12: keeps effect 0xE of the variables' launch info
 * (m_effects[0] to [2]) on the node, creating it when needed. */
void HeavyDogCtrlUnit_Engine::OnExhaustNode(_stMtnCallbackParam &param) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, param.matrix);
    boost::weak_ptr<EffectElement> &slot = m_effects[param.nodeId % 10];
    boost::shared_ptr<EffectElement> effect = slot.lock();
    if (effect) {
        effect->SetBaseMatrix(matrix);
    } else {
        slot = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->m_effectLaunchInfo),
            HEAVY_DOG_EFFECT_JET);
        boost::shared_ptr<EffectElement> created = slot.lock();
        if (created) {
            created->SetBaseMatrix(matrix);
            created->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
    }
}

/* Motion callback of nodes m_node + 20 and + 21: keeps effect 0xE of the variables' launch info
 * (m_effects[3] and [4]) on the node while m_flag is set, creating it when needed, and stops it
 * once m_flag is clear. */
void HeavyDogCtrlUnit_Engine::OnBackExhaustNode(_stMtnCallbackParam &param) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, param.matrix);
    boost::weak_ptr<EffectElement> &slot = m_effects[param.nodeId % 10 + 3];
    boost::shared_ptr<EffectElement> effect = slot.lock();
    if (effect) {
        if (m_flag) {
            effect->SetBaseMatrix(matrix);
        } else {
            effect->RequestStop();
            effect.reset();
        }
    } else if (m_flag) {
        slot = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->m_effectLaunchInfo),
            HEAVY_DOG_EFFECT_JET);
        boost::shared_ptr<EffectElement> created = slot.lock();
        if (created) {
            created->SetBaseMatrix(matrix);
            created->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
    }
}

/* Both branches create effect 0x12 of the variables' launch info, as in the original. */
HeavyDogCtrlUnit_Barrier::HeavyDogCtrlUnit_Barrier(HeavyDogVarParam *param, const Vector3 *position,
                                                   bool arg)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    m_flag = arg;
    m_time = 0.0f;
    m_state = STATE_GROWING;
    m_radius = 0.0f;
    m_position = *position;
    if (arg) {
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->m_effectLaunchInfo),
            HEAVY_DOG_EFFECT_BEAM_DONUT_30);
    } else {
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->m_effectLaunchInfo),
            HEAVY_DOG_EFFECT_BEAM_DONUT_30);
    }
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetBasePosition(*position);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
    m_vibration = Vibration::StartLoopWithPos(8, &m_position, Vibration::PAD_ALL);
}

HeavyDogCtrlUnit_Barrier::~HeavyDogCtrlUnit_Barrier() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
    if (m_colli) {
        m_colli.reset();
    }
    Vibration::Stop(m_vibration);
}

/* Grows the barrier to the radius in the variables' m_params.barrierRadius over its first half
 * second, then ends it (returning true) after m_params.barrierDuration. Every update it plays its
 * sound and replaces the collision object: an attacking sphere of 10 units at the player
 * (m_playerPosition) while the player is within the radius and less than half of
 * m_params.barrierHeight above or below the barrier. */
bool HeavyDogCtrlUnit_Barrier::Update(float arg) {
    m_time += arg;
    m_radius = m_heavyDogParam->m_params.barrierRadius;
    AudioManager::Instance()->Play(SE_ZD054_ATTACK360_LP, &m_position, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    switch (m_state) {
    case STATE_GROWING:
        if (m_time < 0.5f) {
            m_radius *= m_time / 0.5f;
        } else {
            m_state = STATE_ACTIVE;
        }
        break;
    case STATE_ACTIVE:
        if (m_time > m_heavyDogParam->m_params.barrierDuration) {
            return true;
        }
        break;
    }

    if (m_colli) {
        m_colli.reset();
    }
    Vector3 offset(m_heavyDogParam->m_playerPosition - m_position);
    float height = std::fabs(offset.y);
    offset.y = 0.0f;
    if (offset.Length() < m_radius && height < 0.5f * m_heavyDogParam->m_params.barrierHeight) {
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        m_colli = manager->CreateSphere(m_heavyDogParam->m_playerPosition, 10.0f, 0,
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

void HeavyDogCtrlUnit_Barrier::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.m_attacker;
    param.m_direction = param.m_point - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->m_damage;
}

HeavyDogCtrlUnit_CheckLauncherNum::HeavyDogCtrlUnit_CheckLauncherNum(HeavyDogVarParam *param,
                                                                     int soundId)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_soundId = soundId;
    m_count = m_heavyDogParam->m_remainingLaunchers;
}

HeavyDogCtrlUnit_CheckLauncherNum::~HeavyDogCtrlUnit_CheckLauncherNum() {}

/* Plays sound m_soundId when the variables' launcher count (m_remainingLaunchers) dropped since
 * the last update, and keeps the count. */
bool HeavyDogCtrlUnit_CheckLauncherNum::Update(float arg) {
    if (m_count > m_heavyDogParam->m_remainingLaunchers) {
        AudioManager::Instance()->PlaySerif(m_soundId, 0, -1);
    }
    m_count = m_heavyDogParam->m_remainingLaunchers;
    return false;
}

void HeavyDogCtrlUnit_CheckMotionAttribute::OnMotionEvent(u16 id, void *payload) {
    switch (id) {
    case MOTION_EVENT_SOUND_FRAME:
        break;
    case MOTION_EVENT_ATTRIBUTE:
        m_heavyDogParam->m_motionAttribute = static_cast<const EnemyMotionAttribute *>(payload);
        break;
    }
}

HeavyDogCtrlUnit_DispCanopy::HeavyDogCtrlUnit_DispCanopy(HeavyDogVarParam *param, int resourceIndex)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    m_phase = PHASE_AFTER_CTRL;
    //! @bug The original leaves m_clump and m_frame unset; when the resource is missing it tests
    //! the unset m_clump here and Update tests both.
#ifndef SHADOW_MATCHING
    m_clump = 0;
    m_frame = 0;
#endif

    RpClump *source =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(RESOURCE_BOSS, resourceIndex));
    if (source) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        objRpClumpForAllAtomicsToSetRenderCallbackToUseLight(m_clump, 8);
    }
}

HeavyDogCtrlUnit_DispCanopy::~HeavyDogCtrlUnit_DispCanopy() {
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
}

/* Places the canopy at model node 4010, offset by the variables' m_modelOffset. */
bool HeavyDogCtrlUnit_DispCanopy::Update(float arg) {
    if (!m_heavyDogParam->m_motion || !m_frame || !m_clump) {
        return false;
    }
    MotionTransform *body = stMtnGetNodeTransform(m_heavyDogParam->m_motion, 4010);
    RwMatrix *modelling = &m_frame->modelling;
    MotionMatrixToRwMatrix(modelling, &body->matrix);
    modelling->pos.x += m_heavyDogParam->m_modelOffset.x;
    modelling->pos.y += m_heavyDogParam->m_modelOffset.y;
    modelling->pos.z += m_heavyDogParam->m_modelOffset.z;
    RwFrameUpdateObjects(m_frame);
    return false;
}

HeavyDogCtrlUnit_DispEnergy::HeavyDogCtrlUnit_DispEnergy(HeavyDogVarParam *param, int resourceIndex)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    m_phase = PHASE_AFTER_CTRL;
    //! @bug The original leaves m_clump and m_frame unset; when the resource is missing it tests
    //! the unset m_clump here and Update tests both.
#ifndef SHADOW_MATCHING
    m_clump = 0;
    m_frame = 0;
#endif

    RpClump *source =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(RESOURCE_BOSS, resourceIndex));
    if (source) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        objRpClumpForAllAtomicsToSetRenderCallbackToUseLight(m_clump, 8);
    }
    m_level = 0;
}

HeavyDogCtrlUnit_DispEnergy::~HeavyDogCtrlUnit_DispEnergy() {
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

/* Charges the energy (the variables' m_energy) towards m_maxEnergy and tints the clump from
 * red through yellow to green as it fills. The level is 1 below half, 0 at exactly half, 2 above
 * half (exactly full included) and 3 on the update whose charge passes m_maxEnergy and is
 * clamped to it; negative energy gives 0 and energy already above the maximum gives 4, both left
 * unchanged and untinted. The frame follows node 4010, offset by m_modelOffset. Each level change
 * stops the energy effect and, for levels 1 to 4, starts effect 1, 0, 2 or 0x18 at the node's own
 * position. */
bool HeavyDogCtrlUnit_DispEnergy::Update(float arg) {
    if (!m_heavyDogParam->m_motion || !m_frame || !m_clump) {
        return false;
    }

    int level = 0;
    if (m_heavyDogParam->m_energy < 0.0f) {
        level = 0;
    } else if (m_heavyDogParam->m_energy > m_heavyDogParam->m_maxEnergy) {
        level = 4;
    } else {
        m_heavyDogParam->m_energy += arg;
        if (m_heavyDogParam->m_energy > m_heavyDogParam->m_maxEnergy) {
            m_heavyDogParam->m_energy = m_heavyDogParam->m_maxEnergy;
            level = 3;
        }
        RwRGBAReal color = {1.0f, 1.0f, 0.0f, 1.0f};
        if (m_heavyDogParam->m_energy > 0.5f * m_heavyDogParam->m_maxEnergy) {
            color.red = 2.0f * (m_heavyDogParam->m_maxEnergy - m_heavyDogParam->m_energy) /
                        m_heavyDogParam->m_maxEnergy;
            if (level == 0) {
                level = 2;
            }
        }
        if (m_heavyDogParam->m_energy < 0.5f * m_heavyDogParam->m_maxEnergy) {
            color.green = 2.0f * m_heavyDogParam->m_energy / m_heavyDogParam->m_maxEnergy;
            if (level == 0) {
                level = 1;
            }
        }
        objRpClumpForAllMaterialsToChangeMaterialColor(m_clump, &color);
    }

    MotionTransform *body = stMtnGetNodeTransform(m_heavyDogParam->m_motion, 4010);
    RwMatrix *modelling = &m_frame->modelling;
    MotionMatrixToRwMatrix(modelling, &body->matrix);
    Vector3 position(modelling->pos.x, modelling->pos.y, modelling->pos.z);
    modelling->pos.x += m_heavyDogParam->m_modelOffset.x;
    modelling->pos.y += m_heavyDogParam->m_modelOffset.y;
    modelling->pos.z += m_heavyDogParam->m_modelOffset.z;
    RwFrameUpdateObjects(m_frame);

    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (m_level != level) {
        if (effect) {
            effect->RequestStop();
        }
        switch (level) {
        case 1:
            m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->m_effectLaunchInfo),
                HEAVY_DOG_EFFECT_BEAM_RED);
            break;
        case 2:
            m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->m_effectLaunchInfo),
                HEAVY_DOG_EFFECT_BEAM_YELLOW);
            break;
        case 3:
            m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->m_effectLaunchInfo),
                HEAVY_DOG_EFFECT_GUNBEAMBLUE);
            break;
        case 4:
            m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->m_effectLaunchInfo),
                HEAVY_DOG_EFFECT_BEAM_BLUE);
            break;
        }
        effect = m_effect.lock();
        if (effect) {
            effect->SetBasePosition(position);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
        m_level = level;
    } else if (effect) {
        effect->SetBasePosition(position);
    }
    return false;
}

HeavyDogCtrlUnit_DestroyEffect::HeavyDogCtrlUnit_DestroyEffect(HeavyDogVarParam *param)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    m_phase = PHASE_AFTER_CTRL;
    m_position = g_zeroVector;
    m_rotation = g_zeroVector;
    m_effect = LaunchEffectFollowingTransform(EFFECT_LAUNCHER_COMMON, &m_position, &m_rotation,
                                              COMMON_EFFECT_BOSS_END,
                                              &g_gameState.frameTime.character.scale);
}

HeavyDogCtrlUnit_DestroyEffect::~HeavyDogCtrlUnit_DestroyEffect() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

/* Keeps the effect at the translation of model node 4010. */
bool HeavyDogCtrlUnit_DestroyEffect::Update(float arg) {
    MotionTransform *transform = stMtnGetNodeTransform(m_heavyDogParam->m_motion, 4010);
    m_position.x = transform->matrix.values[0][3];
    m_position.y = transform->matrix.values[1][3];
    m_position.z = transform->matrix.values[2][3];
    return false;
}
