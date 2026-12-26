/* The control units of the BLACK_DOOM boss (class names from RTTI). */
#include "Game/BlackDoomCtrlUnit.h"
#include "Game/AngleConversion.h"
#include "Game/BlackDoomVarParam.h"
#include "Game/BossCtrlUnit.h"
#include "Game/CameraModeFixLookChar.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/EnemyDispCommon.h"
#include "Game/MotionBinding.h"
#include "Game/MotionUtility.h"
#include "Game/ClumpUtility.h"
#include "Game/MaterialParam.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"
#include "Game/PlayerUtility.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MotionControl.h"
#include "Game/fn_8040_random.h"
#include "Game/PlayerManage.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkBossCharaColliImpl_8017956C.h"
#include "Game/GameState.h"
#include "Game/PlayerManager.h"
#include "Game/StageStatus.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/UnkWorld_80021B08.h"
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
using SonicteamUSA::System::Collision::CollisionResultList;

BlackDoomCtrlUnit_GetStatus::BlackDoomCtrlUnit_GetStatus(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    field_0x4 = 0;
    //! @bug Nothing sets field_0x124, field_0x130, field_0x13C, field_0x158 or field_0x164 before
    //! this unit uses them: Update adds to the two timers before any reset, and reads field_0x124
    //! and field_0x130 even when it cannot lock the player, as this constructor may not. The
    //! camera, disk and boomerang units read field_0x13C. Builds without SHADOW_MATCHING start
    //! the positions at the boss's position (set by BlackDoom::Init before it creates this unit)
    //! and the timers at 0.
#ifndef SHADOW_MATCHING
    m_blackDoomParam->field_0x124 = m_blackDoomParam->m_charInfo->m_position;
    m_blackDoomParam->field_0x130 = m_blackDoomParam->m_charInfo->m_position;
    m_blackDoomParam->field_0x13C = m_blackDoomParam->m_charInfo->m_position;
    m_blackDoomParam->field_0x158 = 0.0f;
    m_blackDoomParam->field_0x164 = 0.0f;
#endif

    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackDoomParam->field_0x130 = playerInfo->m_position;
    }
}

BlackDoomCtrlUnit_GetStatus::~BlackDoomCtrlUnit_GetStatus() {}

bool BlackDoomCtrlUnit_GetStatus::Update(float arg) {
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackDoomParam->field_0x13C = playerInfo->m_position;
        if (!m_blackDoomParam->field_0x102) {
            m_blackDoomParam->field_0x124 = playerInfo->m_position;
        }
        if (IsPlayerOnGround(playerInfo)) {
            m_blackDoomParam->field_0x150 = 1;
        } else {
            m_blackDoomParam->field_0x150 = 0;
        }
    }

    Vector3 offset(m_blackDoomParam->field_0x124 - m_blackDoomParam->field_0x130);
    if (offset.Length() > m_blackDoomParam->m_params.field_0x28 * arg) {
        offset = offset.Normalized() * m_blackDoomParam->m_params.field_0x28 * arg;
        m_blackDoomParam->field_0x124 = m_blackDoomParam->field_0x130 + offset;
    }
    m_blackDoomParam->field_0x130 = m_blackDoomParam->field_0x124;

    offset = m_blackDoomParam->field_0x124 - m_blackDoomParam->m_charInfo->m_position;
    offset.y = 0.0f;
    m_blackDoomParam->field_0x148 = offset.Length();
    m_blackDoomParam->field_0x14C = std::atan2(-offset.x, -offset.z);

    m_blackDoomParam->field_0x158 += arg;
    m_blackDoomParam->field_0x164 += arg;
    if (m_blackDoomParam->field_0x164 > m_blackDoomParam->m_params.field_0x38) {
        m_blackDoomParam->field_0x160 = 0.0f;
    }
    if (m_blackDoomParam->field_0x160 > m_blackDoomParam->m_params.field_0x34) {
        m_blackDoomParam->field_0x168 = 0.9f;
    } else {
        m_blackDoomParam->field_0x168 = 1.0f;
        m_blackDoomParam->field_0x164 = 0.0f;
    }

    float health = m_blackDoomParam->field_0x24 / m_blackDoomParam->field_0x8;
    if (health <= 0.25f) {
        m_blackDoomParam->field_0x16C = 0.7f;
    } else if (health <= 0.5f) {
        m_blackDoomParam->field_0x16C = 0.85f;
    } else {
        m_blackDoomParam->field_0x16C = 1.0f;
    }
    return false;
}

BlackDoomCtrlUnit_AttackCallback::BlackDoomCtrlUnit_AttackCallback(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    field_0x4 = 0;

    UnkPtrList_80028B30<CharaColliBase>::Iterator it;
    int index;
    for (it = m_blackDoomParam->field_0x54->m_probes.Begin(), index = 0;
         it != m_blackDoomParam->field_0x54->m_probes.End(); it++, index++) {
        if (index == 0) {
            boost::weak_ptr<CharaColliAttack> attackWeak =
                WorldSingleton::Instance()->fn_800C42D0(*it);
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            attack->field_0x10 = GetHitBeforeCallback();
            attack->field_0x1C = GetDamageCallback();
        }
    }
}

BlackDoomCtrlUnit_AttackCallback::~BlackDoomCtrlUnit_AttackCallback() {}

bool BlackDoomCtrlUnit_AttackCallback::Update(float arg) {
    return false;
}

/* The attack (param.field_0x0) and its owner are locked without a test, as in the original: the
 * attack calls this while it exists, and its owner is the boss's character info. */
void BlackDoomCtrlUnit_AttackCallback::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.field_0x0.lock()->m_owner.lock();
    param.field_0x34 = param.field_0x18 - owner->m_position;
    param.m_damage = param.field_0x0.lock()->field_0x34;
}

void BlackDoomCtrlUnit_AttackCallback::OnDamage(AttackCallbackParam &param) {
    if (m_blackDoomParam->field_0x19) {
        param.field_0x54 = 5;
        return;
    }
    param.field_0x54 = 1;

    m_blackDoomParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackDoomParam));
    Vector3 effectVector(lbl_805E07A0);
    fn_801A1F54(&param.field_0x18, &effectVector, 0x69);

    float previousHealth = m_blackDoomParam->field_0x24;
    m_blackDoomParam->field_0x24 = previousHealth - param.m_damage;
    if (m_blackDoomParam->field_0x24 < 0.0f) {
        m_blackDoomParam->field_0x24 = 0.0f;
    }
    float health = m_blackDoomParam->field_0x24;
    m_blackDoomParam->field_0x154 += param.m_damage;
    m_blackDoomParam->field_0x160 += param.m_damage;
    StageStatus::Instance()->m_gauges.Add(
        HeroDarkGauges::HERO, (float)m_blackDoomParam->m_params.field_0x1C * param.m_damage);

    boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock();
    if (health <= 0.0f) {
        m_blackDoomParam->field_0x14 = 0xB;
        return;
    }
    if (previousHealth / m_blackDoomParam->field_0x8 >= 0.5f &&
        health / m_blackDoomParam->field_0x8 < 0.5f) {
        m_blackDoomParam->field_0x14 = 0xA;
        return;
    }
    if (attack->field_0x40 & 8) {
        m_blackDoomParam->field_0x14 = 4;
        return;
    }
}

/* The four points the boss circles (name inferred). */
static Vector3 s_waypoints[4] = {
    Vector3(175.0f, 0.0f, 175.0f),
    Vector3(-175.0f, 0.0f, 175.0f),
    Vector3(-175.0f, 0.0f, -175.0f),
    Vector3(175.0f, 0.0f, -175.0f),
};

BlackDoomCtrlUnit_Move::BlackDoomCtrlUnit_Move(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    field_0x4 = 2;
}

BlackDoomCtrlUnit_Move::~BlackDoomCtrlUnit_Move() {}

bool BlackDoomCtrlUnit_Move::Update(float arg) {
    m_blackDoomParam->field_0x174 = m_blackDoomParam->m_charInfo->m_position;
    m_blackDoomParam->field_0x180 = m_blackDoomParam->m_charInfo->m_rotation.y;

    if (!m_blackDoomParam->field_0x100) {
        float accel = m_blackDoomParam->field_0x104;
        accel -= m_blackDoomParam->field_0x108 * m_blackDoomParam->m_params.field_0x4;
        m_blackDoomParam->field_0x108 += accel * arg;
        float distance = m_blackDoomParam->field_0x108 * arg;

        if (m_blackDoomParam->field_0x118 == 0) {
            if (fn_8040EE90() < 0.5f) {
                m_blackDoomParam->field_0x118 = -1;
            } else {
                m_blackDoomParam->field_0x118 = 1;
            }
        }
        if (m_blackDoomParam->field_0x110 == -1) {
            m_blackDoomParam->field_0x110 = 4.0f * fn_8040EE90();
            //! @bug fn_8040EE90 can return 1.0f, so the first waypoint index can be 4, one past the
            //! end of s_waypoints, which the code below then reads. Builds without
            //! SHADOW_MATCHING cap the index at 3.
#ifndef SHADOW_MATCHING
            if (m_blackDoomParam->field_0x110 > 3) {
                m_blackDoomParam->field_0x110 = 3;
            }
#endif
        }

        float height = m_blackDoomParam->m_charInfo->m_position.y;
        if (m_blackDoomParam->field_0x10C == -1) {
            Vector3 offset(m_blackDoomParam->m_charInfo->m_position -
                           s_waypoints[m_blackDoomParam->field_0x110]);
            offset.y = 0.0f;
            m_blackDoomParam->field_0x11C = std::atan2(-offset.x, -offset.z);

            float approach = m_blackDoomParam->m_params.field_0x8;
            if (approach < offset.Length()) {
                approach = std::sqrt(offset.LengthSquared() - approach * approach);
                float angle = std::atan(approach / m_blackDoomParam->m_params.field_0x8);
                m_blackDoomParam->field_0x11C += m_blackDoomParam->field_0x118 * angle;
            } else {
                approach -= offset.Length();
            }

            if (distance > approach) {
                m_blackDoomParam->field_0x11C += m_blackDoomParam->field_0x118 *
                                                 (approach / m_blackDoomParam->m_params.field_0x8);
                Vector3 direction(-std::sin(m_blackDoomParam->field_0x11C), 0.0f,
                                  -std::cos(m_blackDoomParam->field_0x11C));
                direction *= m_blackDoomParam->m_params.field_0x8;
                m_blackDoomParam->m_charInfo->m_position =
                    direction + s_waypoints[m_blackDoomParam->field_0x110];
                m_blackDoomParam->field_0x10C = m_blackDoomParam->field_0x110;

                int choice;
                if (m_blackDoomParam->field_0x114 != -1) {
                    choice = 2.0f * fn_8040EE90();
                } else {
                    choice = 3.0f * fn_8040EE90();
                }
                int count;
                int i;
                for (i = 0, count = 0; i < 4; i++) {
                    if (i != m_blackDoomParam->field_0x10C && i != m_blackDoomParam->field_0x114) {
                        if (count == choice) {
                            m_blackDoomParam->field_0x110 = i;
                            break;
                        }
                        count++;
                    }
                }
            } else {
                Vector3 direction(-std::sin(m_blackDoomParam->field_0x11C), 0.0f,
                                  -std::cos(m_blackDoomParam->field_0x11C));
                direction *= m_blackDoomParam->m_params.field_0x8;
                direction += s_waypoints[m_blackDoomParam->field_0x110];
                offset = direction - m_blackDoomParam->m_charInfo->m_position;
                offset.y = 0.0f;
                m_blackDoomParam->m_charInfo->m_position += offset.Normalized() * distance;
            }
        } else {
            Vector3 midpoint((s_waypoints[m_blackDoomParam->field_0x110] +
                              s_waypoints[m_blackDoomParam->field_0x10C]) *
                             0.5f);
            Vector3 offset(midpoint - s_waypoints[m_blackDoomParam->field_0x10C]);
            float exitAngle = std::atan2(-offset.x, -offset.z);
            float radius = m_blackDoomParam->m_params.field_0x8;
            exitAngle -= m_blackDoomParam->field_0x118 *
                         std::atan(std::sqrt(offset.LengthSquared() - radius * radius) /
                                   m_blackDoomParam->m_params.field_0x8);
            float turn = exitAngle - m_blackDoomParam->field_0x11C;
            while (fn_8000A980(turn) > lbl_805FAD38) {
                turn += turn > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
            }

            if (fn_8000A980(turn * m_blackDoomParam->m_params.field_0x8) < distance) {
                m_blackDoomParam->field_0x11C = exitAngle;
                Vector3 direction(-std::sin(m_blackDoomParam->field_0x11C), 0.0f,
                                  -std::cos(m_blackDoomParam->field_0x11C));
                direction *= m_blackDoomParam->m_params.field_0x8;
                direction += s_waypoints[m_blackDoomParam->field_0x10C];
                distance -= turn * m_blackDoomParam->m_params.field_0x8;
                offset = midpoint - direction;
                m_blackDoomParam->m_charInfo->m_position =
                    direction + offset.Normalized() * distance;
                m_blackDoomParam->field_0x114 = m_blackDoomParam->field_0x10C;
                m_blackDoomParam->field_0x10C = -1;
                m_blackDoomParam->field_0x118 *= -1;
            } else {
                m_blackDoomParam->field_0x11C += m_blackDoomParam->field_0x118 *
                                                 (distance / m_blackDoomParam->m_params.field_0x8);
                Vector3 direction(-std::sin(m_blackDoomParam->field_0x11C), 0.0f,
                                  -std::cos(m_blackDoomParam->field_0x11C));
                direction *= m_blackDoomParam->m_params.field_0x8;
                m_blackDoomParam->m_charInfo->m_position =
                    direction + s_waypoints[m_blackDoomParam->field_0x10C];
            }
        }

        m_blackDoomParam->m_charInfo->m_position.y = height;
        if (m_blackDoomParam->field_0x160 > m_blackDoomParam->m_params.field_0x34) {
            m_blackDoomParam->m_charInfo->m_position.y -=
                m_blackDoomParam->m_params.field_0x3C * arg;
            float lowest = m_blackDoomParam->field_0xF0.y - 40.0f;
            if (m_blackDoomParam->m_charInfo->m_position.y < lowest) {
                m_blackDoomParam->m_charInfo->m_position.y = lowest;
            }
        } else {
            m_blackDoomParam->m_charInfo->m_position.y +=
                m_blackDoomParam->m_params.field_0x3C * arg;
            if (m_blackDoomParam->m_charInfo->m_position.y > m_blackDoomParam->field_0xF0.y) {
                m_blackDoomParam->m_charInfo->m_position.y = m_blackDoomParam->field_0xF0.y;
            }
        }
    } else {
        m_blackDoomParam->field_0x108 = 0.0f;
    }

    if (!m_blackDoomParam->field_0x101) {
        float turn = m_blackDoomParam->field_0x14C - m_blackDoomParam->m_charInfo->m_rotation.y;
        while (fn_8000A980(turn) > lbl_805FAD38) {
            turn += turn > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
        }
        m_blackDoomParam->field_0x120 =
            m_blackDoomParam->m_params.field_0x10 * (lbl_805FAD38 / 180.0f);
        if (fn_8000A980(turn) < m_blackDoomParam->field_0x120 * arg) {
            m_blackDoomParam->m_charInfo->m_rotation.y += turn;
            m_blackDoomParam->field_0x120 = 0.0f;
        } else {
            if (turn < 0.0f) {
                m_blackDoomParam->field_0x120 = -m_blackDoomParam->field_0x120;
            }
            m_blackDoomParam->m_charInfo->m_rotation.y += m_blackDoomParam->field_0x120 * arg;
        }
    } else {
        m_blackDoomParam->field_0x120 = 0.0f;
    }

    m_blackDoomParam->field_0xFC =
        m_blackDoomParam->field_0x14C - m_blackDoomParam->m_charInfo->m_rotation.y;
    while (fn_8000A980(m_blackDoomParam->field_0xFC) > lbl_805FAD38) {
        m_blackDoomParam->field_0xFC +=
            m_blackDoomParam->field_0xFC > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
    }
    return false;
}

BlackDoomCtrlUnit_FixLookCharCamera::BlackDoomCtrlUnit_FixLookCharCamera(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param), BossCtrlUnit_FixLookCharCamera(param) {}

/* The override of BossCtrlUnit_FixLookCharCamera::UpdateCondition: returns false while the
 * variables' field_0x1B is set, and while field_0x13C lies below the boss and within the
 * horizontal distance m_params.field_0x24 of it; otherwise true (behaviour from the body). */
bool BlackDoomCtrlUnit_FixLookCharCamera::UpdateCondition() {
    Vector3 offset(m_blackDoomParam->field_0x13C - m_blackDoomParam->m_charInfo->m_position);
    float height = offset.y;
    offset.y = 0.0f;
    if (m_blackDoomParam->field_0x1B) {
        return false;
    }
    if (height < 0.0f && offset.Length() < m_blackDoomParam->m_params.field_0x24) {
        return false;
    }
    return true;
}

BlackDoomCtrlUnit_Disk::BlackDoomCtrlUnit_Disk(BlackDoomVarParam *param, const Vector3 *position,
                                               Vector3 *velocity)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    field_0x4 = 2;
    m_position = *position;

    float speed = velocity->Length();
    velocity->y = 0.0f;
    m_velocity = velocity->Normalized() * speed;
    m_effectOffset = -velocity->Normalized() * 20.0f;
    m_effectOffset.y = -25.0f;
    m_velocity.y = -speed;
    AudioManager::Instance()->Play(0x8032, &m_position, 0, SE_OPTION_POSITION);
    fn_80280B68();
    m_radius = 25.0f;
    m_landed = 0;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 0xF);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetMatrixSource(&m_effectMatrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
    }
}

BlackDoomCtrlUnit_Disk::~BlackDoomCtrlUnit_Disk() {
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

/* Removes the probe of the previous update and ends the unit; ends it as well once it has
 * travelled more than m_params.field_0x4C after landing or is more than 1500 from the origin.
 * Otherwise it moves the disk and, when the path hits the ground, plays the landing effect and
 * sound (behaviour from the body). */
bool BlackDoomCtrlUnit_Disk::Update(float arg) {
    if (m_probe) {
        m_probe.reset();
        return true;
    }
    if (m_landed) {
        m_travel += arg * m_velocity.Length();
        if (m_travel > m_blackDoomParam->m_params.field_0x4C) {
            return true;
        }
    }

    Vector3 previous(m_position);
    m_position += m_velocity * arg;
    if (m_position.y + m_effectOffset.y < m_blackDoomParam->field_0xF0.y - 40.0f) {
        m_position.y = m_blackDoomParam->field_0xF0.y - 40.0f - m_effectOffset.y;
        m_velocity.y = 0.0f;
    }
    m_previousPosition = m_position;
    fn_80280B68();

    Line segment(previous, m_position);
    CollisionResultList *hits = ProbeWorldSingleton::Instance()->fn_80021FE4(&segment, 1, 6, 0, 0);
    if (hits != 0) {
        UnkProbeHit_8001E9BC *hit = hits->GetFirst()->GetHit();
        boost::shared_ptr<EffectElement> effect =
            Effect::PJS::EffectManagerPJS::Instance()
                ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 0x1A)
                .lock();
        if (effect) {
            effect->SetBasePosition(hit->GetPoint());
            effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
        }
        AudioManager::Instance()->Play(0x8034, &m_position, 0, SE_OPTION_POSITION);
        delete hits;
        m_landed = 1;
        m_travel = 0.0f;
    }

    if (m_position.Length() > 1500.0f) {
        return true;
    }
    AudioManager::Instance()->Play(0x8033, &m_position, this, SE_OPTION_POSITION | SE_OPTION_RENEW,
                                   0, 3);

    Vector3 player(m_matrix.Inverse().TransformPoint(m_blackDoomParam->field_0x13C));
    if (player.Length() < m_radius && fn_8000A980(player.x) < 10.0f) {
        UnkWorld_80021B08 *world = WorldSingleton::Instance();
        AudioManager::Instance()->Play(0x8034, &m_position, 0, SE_OPTION_POSITION);
        m_probe = world->fn_800C7EA8(m_blackDoomParam->field_0x13C, 10.0f, 0, 4, 0, lbl_805EE698,
                                     lbl_805E07A0);
        if (m_probe) {
            m_probe->SetField0x2C(1);
            boost::weak_ptr<CharaColliAttack> attackWeak(world->fn_800C4374(m_probe));
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            if (attack) {
                attack->field_0x34 = 1.0f;
                attack->field_0x38 = 4;
                attack->field_0x40 = 0x40;
                attack->field_0x54 = 1;
                attack->field_0x10 = GetHitBeforeCallback();
            }
        }
    }
    return false;
}

void BlackDoomCtrlUnit_Disk::fn_80280B68() {
    float heading = std::atan2(-m_velocity.x, -m_velocity.z);
    m_matrix = lbl_805E0720;
    m_matrix.Translate(m_position);
    m_matrix.RotateY(heading);
    m_effectMatrix = lbl_805E0720;
    m_effectMatrix.Translate(m_position + m_effectOffset);
    m_effectMatrix.RotateY(heading);
}

/* Sets the hit's direction from the disk and takes the damage from the attack object, and plays
 * effect 0x1A at the hit position (behaviour from the body). */
void BlackDoomCtrlUnit_Disk::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.field_0x0;
    param.field_0x34 = param.field_0x18 - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->field_0x34;

    boost::shared_ptr<EffectElement> effect =
        Effect::PJS::EffectManagerPJS::Instance()
            ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 0x1A)
            .lock();
    if (effect) {
        effect->SetBasePosition(param.field_0x18);
        effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
    }
}

BlackDoomCtrlUnit_Meteor::BlackDoomCtrlUnit_Meteor(BlackDoomVarParam *param,
                                                   const Vector3 *position, const Vector3 *velocity)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    field_0x4 = 2;
    m_position = *position;
    m_velocity = *velocity;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 3);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(&m_position);
        effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
    }

    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    m_probe = world->fn_800C7EA8(m_position, 8.0f, 0, 4, 0, lbl_805EE698, lbl_805E07A0);
    if (m_probe) {
        m_probe->SetField0x2C(1);
        m_probe->SetPosition(m_position);
        boost::weak_ptr<CharaColliAttack> attackWeak(world->fn_800C4374(m_probe));
        boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
        if (attack) {
            attack->field_0x34 = 1.0f;
            attack->field_0x38 = 4;
            attack->field_0x40 = 0x40;
            attack->field_0x54 = 1;
            attack->field_0x10 = GetHitBeforeCallback();
            attack->field_0x3C = 4;
            attack->field_0x55 = 1;
            attack->field_0x1C = GetDamageCallback();
        }
    }
    m_hit = 0;

    m_target = fn_801E72DC(0x800);
    if (m_target) {
        fn_800CCE38(m_target.get(), m_position);
    }
    fn_8034DE08(2, &m_position, -2);
}

BlackDoomCtrlUnit_Meteor::~BlackDoomCtrlUnit_Meteor() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(0);
        effect->RequestStop();
        effect.reset();
    }
    effect = Effect::PJS::EffectManagerPJS::Instance()
                 ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 0x12)
                 .lock();
    if (effect) {
        effect->SetBasePosition(m_position);
        effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
    }
    AudioManager::Instance()->Play(0x8036, &m_position, 0, SE_OPTION_POSITION);
    if (m_probe) {
        m_probe.reset();
    }
    if (m_target) {
        m_target.reset();
    }
}

/* Ends the unit after a hit, when the path hits the ground (moving to the hit position) or more
 * than 1500 from the origin; otherwise moves the probe and the target along (behaviour from the
 * body). */
bool BlackDoomCtrlUnit_Meteor::Update(float arg) {
    if (m_hit) {
        return true;
    }

    Vector3 previous(m_position);
    m_position += m_velocity * arg;
    Line segment(previous, m_position);
    CollisionResultList *hits = ProbeWorldSingleton::Instance()->fn_80021FE4(&segment, 1, 6, 0, 0);
    if (hits != 0) {
        m_position = hits->GetFirst()->GetHit()->GetPoint();
        delete hits;
        return true;
    }

    if (m_position.Length() > 1500.0f) {
        return true;
    }
    AudioManager::Instance()->Play(0x8035, &m_position, this, SE_OPTION_POSITION | SE_OPTION_RENEW,
                                   0, 3);
    if (m_probe) {
        m_probe->SetPosition(m_position);
    }
    if (m_target) {
        fn_800CCE38(m_target.get(), m_position);
    }
    return false;
}

void BlackDoomCtrlUnit_Meteor::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.field_0x0;
    param.field_0x34 = param.field_0x18 - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->field_0x34;
    m_hit = 1;
}

void BlackDoomCtrlUnit_Meteor::OnDamage(AttackCallbackParam &param) {
    param.field_0x54 = 1;
    m_hit = 1;
}

BlackDoomCtrlUnit_Boomerang::BlackDoomCtrlUnit_Boomerang(BlackDoomVarParam *param,
                                                         const Vector3 *position,
                                                         const Vector3 *velocity)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    field_0x4 = 2;
    m_position = *position;
    m_velocity = *velocity;
    m_radius = 40.0f;
    m_time = 0.0f;
    //! @bug field_0x40 is first set by Update after a move, or by the attack callback, but the
    //! destructor plays its burst there. A unit destroyed before its first move (with the boss,
    //! or on the timeout path of the first update) reads it unset. Builds without
    //! SHADOW_MATCHING start it at the starting position.
#ifndef SHADOW_MATCHING
    field_0x40 = m_position;
#endif

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 0xC);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(&m_position);
        effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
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
                 ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 0x16)
                 .lock();
    if (effect) {
        effect->SetBasePosition(field_0x40);
        effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
    }
    if (m_probe) {
        m_probe.reset();
    }
}

/* Ends the unit once m_time passes m_params.field_0x64 and after the update that created a
 * probe. Otherwise it moves the boomerang; when the path hits the ground it moves to the hit
 * position, plays effect 0x16 and replaces the velocity with its negation rotated by
 * Matrix34::RotateY through twice the arcsine of the length of the cross product of the negated
 * direction and the ground's normal (behaviour from the body). */
bool BlackDoomCtrlUnit_Boomerang::Update(float arg) {
    m_time += arg;
    if (m_time > m_blackDoomParam->m_params.field_0x64) {
        AudioManager::Instance()->Play(0x803A, &m_position, 0, SE_OPTION_POSITION);
        return true;
    }
    if (m_probe) {
        m_probe.reset();
        return true;
    }

    Vector3 previous(m_position);
    m_position += m_velocity * arg;
    field_0x40 = m_position;
    Line segment(previous, m_position);
    CollisionResultList *hits = ProbeWorldSingleton::Instance()->fn_80021FE4(&segment, 1, 6, 0, 0);
    if (hits != 0) {
        UnkProbeHit_8001E9BC *hit = hits->GetFirst()->GetHit();
        m_position = hit->GetPoint();
        boost::shared_ptr<EffectElement> effect =
            Effect::PJS::EffectManagerPJS::Instance()
                ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 0x16)
                .lock();
        if (effect) {
            effect->SetBasePosition(m_position);
            effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
        }
        AudioManager::Instance()->Play(0x8039, &m_position, 0, SE_OPTION_POSITION);

        Vector3 axis(Cross(-m_velocity.Normalized(), hit->GetFaceNormal()));
        Matrix34 rotation(lbl_805E0720);
        rotation.RotateY(2.0f * std::asin(axis.Length()));
        m_velocity = rotation.TransformDirection(-m_velocity);
        //! @bug The collision result list is not deleted here, unlike in the other units of this
        //! file, so each bounce leaks it.
#ifndef SHADOW_MATCHING
        delete hits;
#endif
    }

    AudioManager::Instance()->Play(0x8038, &m_position, this, SE_OPTION_POSITION | SE_OPTION_RENEW,
                                   0, 3);
    Vector3 offset(m_blackDoomParam->field_0x13C - m_position);
    if (offset.Length() < m_radius && fn_8000A980(offset.y) < 10.0f) {
        UnkWorld_80021B08 *world = WorldSingleton::Instance();
        AudioManager::Instance()->Play(0x803A, &m_position, 0, SE_OPTION_POSITION);
        m_probe = world->fn_800C7EA8(m_blackDoomParam->field_0x13C, 10.0f, 0, 4, 0, lbl_805EE698,
                                     lbl_805E07A0);
        if (m_probe) {
            m_probe->SetField0x2C(1);
            boost::weak_ptr<CharaColliAttack> attackWeak(world->fn_800C4374(m_probe));
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            if (attack) {
                attack->field_0x34 = 1.0f;
                attack->field_0x38 = 4;
                attack->field_0x40 = 0x40;
                attack->field_0x54 = 1;
                attack->field_0x10 = GetHitBeforeCallback();
            }
        }
    }
    return false;
}

void BlackDoomCtrlUnit_Boomerang::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.field_0x0;
    param.field_0x34 = param.field_0x18 - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->field_0x34;
    field_0x40 = param.field_0x18;
}

void BlackDoomCtrlUnit_CheckMotionAttribute::OnMotionEvent(u16 id, void *payload) {
    switch (id) {
    case 0x5001:
        switch (*static_cast<s32 *>(payload)) {
        case 0x3B:
            AudioManager::Instance()->Play(0x803B, &m_blackDoomParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            return;
        case 0:
            break;
        }
        break;
    case 0x5000:
        m_blackDoomParam->field_0x284 = static_cast<UnkMotionEventPayload_802A5A20 *>(payload);
        break;
    }
}

BlackDoomCtrlUnit_DispEye::BlackDoomCtrlUnit_DispEye(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param), m_clump(0), m_frame(0), m_materialParam(0) {
    field_0x4 = 3;
    RpClump *source =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(RESOURCE_BOSS, 6));
    if (source != 0) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump != 0) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        m_materialParam = new MaterialParam;
        if (m_materialParam != 0) {
            m_materialParam->lightNum = 8;
            m_materialParam->SetAlpha(m_blackDoomParam->field_0x38);
            SetClumpMaterialParam(m_clump, m_materialParam);
        }
    }
}

BlackDoomCtrlUnit_DispEye::~BlackDoomCtrlUnit_DispEye() {
    if (m_clump != 0) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
    if (m_materialParam != 0) {
        delete m_materialParam;
        m_materialParam = 0;
    }
}

/* Places the eye at the boss's motion node 30 moved by field_0x48, and fades it with the boss
 * (behaviour from the body). */
bool BlackDoomCtrlUnit_DispEye::Update(float arg) {
    if (m_blackDoomParam->field_0x3C == 0 || m_frame == 0) {
        return false;
    }
    MotionTransform *transform = stMtnGetNodeTransform(m_blackDoomParam->field_0x3C, 30);
    RwMatrix *matrix = &m_frame->modelling;
    MotionMatrixToRwMatrix(matrix, &transform->matrix);
    matrix->pos.x += m_blackDoomParam->field_0x48.x;
    matrix->pos.y += m_blackDoomParam->field_0x48.y;
    matrix->pos.z += m_blackDoomParam->field_0x48.z;
    RwFrameUpdateObjects(m_frame);
    if (m_materialParam != 0) {
        m_materialParam->SetAlpha(m_blackDoomParam->field_0x38);
    }
    return false;
}

//! @bug The virtual base is given m_blackDoomParam before it is set. The read never happens:
//! BlackDoomCtrlUnit is abstract, so the most derived unit always constructs BossCtrlUnit itself.
#ifdef SHADOW_MATCHING
BlackDoomCtrlUnit::BlackDoomCtrlUnit(BlackDoomVarParam *param)
    : BossCtrlUnit(m_blackDoomParam), m_blackDoomParam(param) {}
#else
BlackDoomCtrlUnit::BlackDoomCtrlUnit(BlackDoomVarParam *param)
    : BossCtrlUnit(param), m_blackDoomParam(param) {}
#endif

BlackDoomCtrlUnit_DispAura::BlackDoomCtrlUnit_DispAura(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param), m_clump(0), m_motionBinding(0),
      m_materialParam(0) {
    field_0x4 = 3;
    RpClump *source =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(RESOURCE_BOSS, 7));
    if (source != 0) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump != 0) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        if (m_blackDoomParam->field_0x3C != 0) {
            m_motionBinding = new MotionBinding(m_clump, m_blackDoomParam->field_0x3C);
        }
        m_materialParam = new MaterialParam;
        if (m_materialParam != 0) {
            m_materialParam->lightNum = 8;
            m_materialParam->SetAlpha(m_blackDoomParam->field_0x38);
            SetClumpMaterialParam(m_clump, m_materialParam);
        }
    }
}

BlackDoomCtrlUnit::~BlackDoomCtrlUnit() {}

BlackDoomCtrlUnit_DispAura::~BlackDoomCtrlUnit_DispAura() {
    if (m_motionBinding != 0) {
        delete m_motionBinding;
        m_motionBinding = 0;
    }
    if (m_clump != 0) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
    if (m_materialParam != 0) {
        delete m_materialParam;
        m_materialParam = 0;
    }
}

/* Plays the aura's motion at the boss's motion offset, fades it with the boss and plays sound
 * 0x8030 at the boss while the boss is visible (behaviour from the body). */
bool BlackDoomCtrlUnit_DispAura::Update(float arg) {
    if (m_motionBinding != 0) {
        m_motionBinding->Update(&m_blackDoomParam->field_0x48);
    }
    if (m_materialParam != 0) {
        m_materialParam->SetAlpha(m_blackDoomParam->field_0x38);
    }
    if (m_blackDoomParam->field_0x38 > 0.0f) {
        AudioManager::Instance()->Play(0x8030, &m_blackDoomParam->m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    }
    return false;
}
