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
#include "Game/fn_80015A7C.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_80037A80.h"
#include "Game/fn_80038198.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/fn_8040CBF8.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_8040_random.h"
#include "Game/Player.h"
#include "Game/PlayerManage.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkBossCharaColliImpl_8017956C.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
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

    boost::weak_ptr<CharInfo> player = fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackDoomParam->field_0x130 = playerInfo->m_position;
    }
}

BlackDoomCtrlUnit_GetStatus::~BlackDoomCtrlUnit_GetStatus() {}

bool BlackDoomCtrlUnit_GetStatus::Update(float arg) {
    boost::weak_ptr<CharInfo> player = fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackDoomParam->field_0x13C = playerInfo->m_position;
        if (!m_blackDoomParam->field_0x102) {
            m_blackDoomParam->field_0x124 = playerInfo->m_position;
        }
        if (fn_800B7AD0(playerInfo)) {
            m_blackDoomParam->field_0x150 = 1;
        } else {
            m_blackDoomParam->field_0x150 = 0;
        }
    }

    Fn8040Vector3 offset(m_blackDoomParam->field_0x124 - m_blackDoomParam->field_0x130);
    if (fn_8040CF50(offset) > m_blackDoomParam->m_params.field_0x28 * arg) {
        offset = fn_8040CEE8(offset) * m_blackDoomParam->m_params.field_0x28 * arg;
        m_blackDoomParam->field_0x124 = m_blackDoomParam->field_0x130 + offset;
    }
    m_blackDoomParam->field_0x130 = m_blackDoomParam->field_0x124;

    offset = m_blackDoomParam->field_0x124 - m_blackDoomParam->m_charInfo->m_position;
    offset.y = 0.0f;
    m_blackDoomParam->field_0x148 = fn_8040CF50(offset);
    m_blackDoomParam->field_0x14C = fn_80016260(-offset.x, -offset.z);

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
                fn_800C42D0(WorldSingleton::Instance(), *it);
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            attack->field_0x10 = fn_80335FFC();
            attack->field_0x1C = fn_80335A80();
        }
    }
}

BlackDoomCtrlUnit_AttackCallback::~BlackDoomCtrlUnit_AttackCallback() {}

bool BlackDoomCtrlUnit_AttackCallback::Update(float arg) {
    return false;
}

/* The attack (param.field_0x0) and its owner are locked without a test, as in the original: the
 * attack calls this while it exists, and its owner is the boss's character info. */
void BlackDoomCtrlUnit_AttackCallback::fn_80233574(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.field_0x0.lock()->m_owner.lock();
    param.field_0x34 = param.field_0x18 - owner->m_position;
    param.field_0x50 = param.field_0x0.lock()->field_0x34;
}

void BlackDoomCtrlUnit_AttackCallback::fn_8023357C(AttackCallbackParam &param) {
    if (m_blackDoomParam->field_0x19) {
        param.field_0x54 = 5;
        return;
    }
    param.field_0x54 = 1;

    m_blackDoomParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackDoomParam));
    Fn8040Vector3 effectVector(lbl_805E07A0);
    fn_801A1F54(&param.field_0x18, &effectVector, 0x69);

    float previousHealth = m_blackDoomParam->field_0x24;
    m_blackDoomParam->field_0x24 = previousHealth - param.field_0x50;
    if (m_blackDoomParam->field_0x24 < 0.0f) {
        m_blackDoomParam->field_0x24 = 0.0f;
    }
    float health = m_blackDoomParam->field_0x24;
    m_blackDoomParam->field_0x154 += param.field_0x50;
    m_blackDoomParam->field_0x160 += param.field_0x50;
    fn_8016F0CC(&UnkManager_80079808::Instance()->field_0x70C, 0,
                (float)m_blackDoomParam->m_params.field_0x1C * param.field_0x50);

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
static Fn8040Vector3 s_waypoints[4] = {
    Fn8040Vector3(175.0f, 0.0f, 175.0f),
    Fn8040Vector3(-175.0f, 0.0f, 175.0f),
    Fn8040Vector3(-175.0f, 0.0f, -175.0f),
    Fn8040Vector3(175.0f, 0.0f, -175.0f),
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
            Fn8040Vector3 offset(m_blackDoomParam->m_charInfo->m_position -
                                 s_waypoints[m_blackDoomParam->field_0x110]);
            offset.y = 0.0f;
            m_blackDoomParam->field_0x11C = fn_80016260(-offset.x, -offset.z);

            float approach = m_blackDoomParam->m_params.field_0x8;
            if (approach < fn_8040CF50(offset)) {
                approach = std::sqrt(fn_8040CF2C(offset) - approach * approach);
                float angle = std::atan(approach / m_blackDoomParam->m_params.field_0x8);
                m_blackDoomParam->field_0x11C += m_blackDoomParam->field_0x118 * angle;
            } else {
                approach -= fn_8040CF50(offset);
            }

            if (distance > approach) {
                m_blackDoomParam->field_0x11C += m_blackDoomParam->field_0x118 *
                                                 (approach / m_blackDoomParam->m_params.field_0x8);
                Fn8040Vector3 direction(-std::sin(m_blackDoomParam->field_0x11C), 0.0f,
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
                Fn8040Vector3 direction(-std::sin(m_blackDoomParam->field_0x11C), 0.0f,
                                        -std::cos(m_blackDoomParam->field_0x11C));
                direction *= m_blackDoomParam->m_params.field_0x8;
                direction += s_waypoints[m_blackDoomParam->field_0x110];
                offset = direction - m_blackDoomParam->m_charInfo->m_position;
                offset.y = 0.0f;
                m_blackDoomParam->m_charInfo->m_position += fn_8040CEE8(offset) * distance;
            }
        } else {
            Fn8040Vector3 midpoint((s_waypoints[m_blackDoomParam->field_0x110] +
                                    s_waypoints[m_blackDoomParam->field_0x10C]) *
                                   0.5f);
            Fn8040Vector3 offset(midpoint - s_waypoints[m_blackDoomParam->field_0x10C]);
            float exitAngle = fn_80016260(-offset.x, -offset.z);
            float radius = m_blackDoomParam->m_params.field_0x8;
            exitAngle -= m_blackDoomParam->field_0x118 *
                         std::atan(std::sqrt(fn_8040CF2C(offset) - radius * radius) /
                                   m_blackDoomParam->m_params.field_0x8);
            float turn = exitAngle - m_blackDoomParam->field_0x11C;
            while (fn_8000A980(turn) > lbl_805FAD38) {
                turn += turn > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
            }

            if (fn_8000A980(turn * m_blackDoomParam->m_params.field_0x8) < distance) {
                m_blackDoomParam->field_0x11C = exitAngle;
                Fn8040Vector3 direction(-std::sin(m_blackDoomParam->field_0x11C), 0.0f,
                                        -std::cos(m_blackDoomParam->field_0x11C));
                direction *= m_blackDoomParam->m_params.field_0x8;
                direction += s_waypoints[m_blackDoomParam->field_0x10C];
                distance -= turn * m_blackDoomParam->m_params.field_0x8;
                offset = midpoint - direction;
                m_blackDoomParam->m_charInfo->m_position =
                    direction + fn_8040CEE8(offset) * distance;
                m_blackDoomParam->field_0x114 = m_blackDoomParam->field_0x10C;
                m_blackDoomParam->field_0x10C = -1;
                m_blackDoomParam->field_0x118 *= -1;
            } else {
                m_blackDoomParam->field_0x11C += m_blackDoomParam->field_0x118 *
                                                 (distance / m_blackDoomParam->m_params.field_0x8);
                Fn8040Vector3 direction(-std::sin(m_blackDoomParam->field_0x11C), 0.0f,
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

/* The override of BossCtrlUnit_FixLookCharCamera::fn_80291514: returns false while the
 * variables' field_0x1B is set, and while field_0x13C lies below the boss and within the
 * horizontal distance m_params.field_0x24 of it; otherwise true (behaviour from the body). */
bool BlackDoomCtrlUnit_FixLookCharCamera::fn_80291514() {
    Fn8040Vector3 offset(m_blackDoomParam->field_0x13C - m_blackDoomParam->m_charInfo->m_position);
    float height = offset.y;
    offset.y = 0.0f;
    if (m_blackDoomParam->field_0x1B) {
        return false;
    }
    if (height < 0.0f && fn_8040CF50(offset) < m_blackDoomParam->m_params.field_0x24) {
        return false;
    }
    return true;
}

BlackDoomCtrlUnit_Disk::BlackDoomCtrlUnit_Disk(BlackDoomVarParam *param,
                                               const Fn8040Vector3 *position,
                                               Fn8040Vector3 *velocity)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    field_0x4 = 2;
    m_position = *position;

    float speed = fn_8040CF50(*velocity);
    velocity->y = 0.0f;
    m_velocity = fn_8040CEE8(*velocity) * speed;
    m_effectOffset = fn_80016284(fn_8040CEE8(*velocity)) * 20.0f;
    m_effectOffset.y = -25.0f;
    m_velocity.y = -speed;
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x8032, &m_position, 0, 1);
    fn_80280B68();
    m_radius = 25.0f;
    m_landed = 0;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 0xF);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetMatrixSource(&m_effectMatrix);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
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
        m_travel += arg * fn_8040CF50(m_velocity);
        if (m_travel > m_blackDoomParam->m_params.field_0x4C) {
            return true;
        }
    }

    Fn8040Vector3 previous(m_position);
    m_position += m_velocity * arg;
    if (m_position.y + m_effectOffset.y < m_blackDoomParam->field_0xF0.y - 40.0f) {
        m_position.y = m_blackDoomParam->field_0xF0.y - 40.0f - m_effectOffset.y;
        m_velocity.y = 0.0f;
    }
    m_previousPosition = m_position;
    fn_80280B68();

    Line segment(previous, m_position);
    CollisionResultList *hits = fn_80021FE4(ProbeWorldSingleton::Instance(), &segment, 1, 6, 0, 0);
    if (hits != 0) {
        UnkProbeHit_8001E9BC *hit = hits->fn_8002735C()->hit;
        boost::shared_ptr<EffectElement> effect =
            Effect::PJS::EffectManagerPJS::Instance()
                ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 0x1A)
                .lock();
        if (effect) {
            fn_80425E4C(effect.get(), *fn_8001E9BC(hit));
            effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
        }
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x8034, &m_position, 0, 1);
        delete hits;
        m_landed = 1;
        m_travel = 0.0f;
    }

    if (fn_8040CF50(m_position) > 1500.0f) {
        return true;
    }
    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x8033, &m_position, this, 3, 0, 3);

    Fn8040Vector3 player(fn_8040B67C(fn_8040BEF8(&m_matrix), m_blackDoomParam->field_0x13C));
    if (fn_8040CF50(player) < m_radius && fn_8000A980(player.x) < 10.0f) {
        UnkWorld_80021B08 *world = WorldSingleton::Instance();
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x8034, &m_position, 0, 1);
        m_probe = fn_800C7EA8(world, m_blackDoomParam->field_0x13C, 10.0f, 0, 4, 0,
                              boost::weak_ptr<CharInfo>(lbl_805EE698), lbl_805E07A0);
        if (m_probe) {
            m_probe->SetField0x2C(1);
            boost::weak_ptr<CharaColliAttack> attackWeak(fn_800C4374(world, m_probe));
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            if (attack) {
                attack->field_0x34 = 1.0f;
                attack->field_0x38 = 4;
                attack->field_0x40 = 0x40;
                attack->field_0x54 = 1;
                attack->field_0x10 = fn_80335FFC();
            }
        }
    }
    return false;
}

void BlackDoomCtrlUnit_Disk::fn_80280B68() {
    float heading = fn_80016260(-m_velocity.x, -m_velocity.z);
    m_matrix = lbl_805E0720;
    fn_8040B59C(&m_matrix, m_position);
    fn_8040B848(&m_matrix, heading);
    m_effectMatrix = lbl_805E0720;
    fn_8040B59C(&m_effectMatrix, m_position + m_effectOffset);
    fn_8040B848(&m_effectMatrix, heading);
}

/* Sets the hit's direction from the disk and takes the damage from the attack object, and plays
 * effect 0x1A at the hit position (behaviour from the body). */
void BlackDoomCtrlUnit_Disk::fn_80233574(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.field_0x0;
    param.field_0x34 = param.field_0x18 - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.field_0x50 = attackWeak.lock()->field_0x34;

    boost::shared_ptr<EffectElement> effect =
        Effect::PJS::EffectManagerPJS::Instance()
            ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 0x1A)
            .lock();
    if (effect) {
        fn_80425E4C(effect.get(), param.field_0x18);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }
}

BlackDoomCtrlUnit_Meteor::BlackDoomCtrlUnit_Meteor(BlackDoomVarParam *param,
                                                   const Fn8040Vector3 *position,
                                                   const Fn8040Vector3 *velocity)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    field_0x4 = 2;
    m_position = *position;
    m_velocity = *velocity;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 3);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetTranslationSource(&m_position);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }

    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    m_probe = fn_800C7EA8(world, m_position, 8.0f, 0, 4, 0, boost::weak_ptr<CharInfo>(lbl_805EE698),
                          lbl_805E07A0);
    if (m_probe) {
        m_probe->SetField0x2C(1);
        m_probe->SetPosition(m_position);
        boost::weak_ptr<CharaColliAttack> attackWeak(fn_800C4374(world, m_probe));
        boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
        if (attack) {
            attack->field_0x34 = 1.0f;
            attack->field_0x38 = 4;
            attack->field_0x40 = 0x40;
            attack->field_0x54 = 1;
            attack->field_0x10 = fn_80335FFC();
            attack->field_0x3C = 4;
            attack->field_0x55 = 1;
            attack->field_0x1C = fn_80335A80();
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
        fn_80425E4C(effect.get(), m_position);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x8036, &m_position, 0, 1);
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

    Fn8040Vector3 previous(m_position);
    m_position += m_velocity * arg;
    Line segment(previous, m_position);
    CollisionResultList *hits = fn_80021FE4(ProbeWorldSingleton::Instance(), &segment, 1, 6, 0, 0);
    if (hits != 0) {
        m_position = *fn_8001E9BC(hits->fn_8002735C()->hit);
        delete hits;
        return true;
    }

    if (fn_8040CF50(m_position) > 1500.0f) {
        return true;
    }
    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x8035, &m_position, this, 3, 0, 3);
    if (m_probe) {
        m_probe->SetPosition(m_position);
    }
    if (m_target) {
        fn_800CCE38(m_target.get(), m_position);
    }
    return false;
}

void BlackDoomCtrlUnit_Meteor::fn_80233574(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.field_0x0;
    param.field_0x34 = param.field_0x18 - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.field_0x50 = attackWeak.lock()->field_0x34;
    m_hit = 1;
}

void BlackDoomCtrlUnit_Meteor::fn_8023357C(AttackCallbackParam &param) {
    param.field_0x54 = 1;
    m_hit = 1;
}

BlackDoomCtrlUnit_Boomerang::BlackDoomCtrlUnit_Boomerang(BlackDoomVarParam *param,
                                                         const Fn8040Vector3 *position,
                                                         const Fn8040Vector3 *velocity)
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
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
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
        fn_80425E4C(effect.get(), field_0x40);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }
    if (m_probe) {
        m_probe.reset();
    }
}

/* Ends the unit once m_time passes m_params.field_0x64 and after the update that created a
 * probe. Otherwise it moves the boomerang; when the path hits the ground it moves to the hit
 * position, plays effect 0x16 and replaces the velocity with its negation rotated by fn_8040B848
 * through twice the arcsine of the length of the cross product of the negated direction and the
 * ground's normal (behaviour from the body). */
bool BlackDoomCtrlUnit_Boomerang::Update(float arg) {
    m_time += arg;
    if (m_time > m_blackDoomParam->m_params.field_0x64) {
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x803A, &m_position, 0, 1);
        return true;
    }
    if (m_probe) {
        m_probe.reset();
        return true;
    }

    Fn8040Vector3 previous(m_position);
    m_position += m_velocity * arg;
    field_0x40 = m_position;
    Line segment(previous, m_position);
    CollisionResultList *hits = fn_80021FE4(ProbeWorldSingleton::Instance(), &segment, 1, 6, 0, 0);
    if (hits != 0) {
        UnkProbeHit_8001E9BC *hit = hits->fn_8002735C()->hit;
        m_position = *fn_8001E9BC(hit);
        boost::shared_ptr<EffectElement> effect =
            Effect::PJS::EffectManagerPJS::Instance()
                ->Create(boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 0x16)
                .lock();
        if (effect) {
            fn_80425E4C(effect.get(), m_position);
            effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
        }
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x8039, &m_position, 0, 1);

        Fn8040Vector3 axis(fn_8040CFB8(fn_80016284(fn_8040CEE8(m_velocity)), *fn_8001E9C4(hit)));
        Fn8040Matrix34 rotation(lbl_805E0720);
        fn_8040B848(&rotation, 2.0f * std::asin(fn_8040CF50(axis)));
        m_velocity = fn_8040B618(rotation, fn_80016284(m_velocity));
        //! @bug The collision result list is not deleted here, unlike in the other units of this
        //! file, so each bounce leaks it.
#ifndef SHADOW_MATCHING
        delete hits;
#endif
    }

    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x8038, &m_position, this, 3, 0, 3);
    Fn8040Vector3 offset(m_blackDoomParam->field_0x13C - m_position);
    if (fn_8040CF50(offset) < m_radius && fn_8000A980(offset.y) < 10.0f) {
        UnkWorld_80021B08 *world = WorldSingleton::Instance();
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x803A, &m_position, 0, 1);
        m_probe = fn_800C7EA8(world, m_blackDoomParam->field_0x13C, 10.0f, 0, 4, 0,
                              boost::weak_ptr<CharInfo>(lbl_805EE698), lbl_805E07A0);
        if (m_probe) {
            m_probe->SetField0x2C(1);
            boost::weak_ptr<CharaColliAttack> attackWeak(fn_800C4374(world, m_probe));
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            if (attack) {
                attack->field_0x34 = 1.0f;
                attack->field_0x38 = 4;
                attack->field_0x40 = 0x40;
                attack->field_0x54 = 1;
                attack->field_0x10 = fn_80335FFC();
            }
        }
    }
    return false;
}

void BlackDoomCtrlUnit_Boomerang::fn_80233574(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.field_0x0;
    param.field_0x34 = param.field_0x18 - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.field_0x50 = attackWeak.lock()->field_0x34;
    field_0x40 = param.field_0x18;
}

void BlackDoomCtrlUnit_CheckMotionAttribute::OnMotionEvent(u16 id, void *payload) {
    switch (id) {
    case 0x5001:
        switch (*static_cast<s32 *>(payload)) {
        case 0x3B:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x803B,
                        &m_blackDoomParam->m_charInfo->m_position, 0, 1);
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
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param), m_clump(0), m_frame(0), m_parameters(0) {
    field_0x4 = 3;
    RpClump *source =
        static_cast<RpClump *>(UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_BOSS, 6));
    if (source != 0) {
        m_clump = fn_80457090(source);
    }
    if (m_clump != 0) {
        int index = fn_80169350(fn_80169364(m_clump));
        RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        m_parameters = new Unk801A35ACParameters;
        if (m_parameters != 0) {
            m_parameters->field_0x24 = 8;
            m_parameters->SetAlpha(m_blackDoomParam->field_0x38);
            fn_80038198(m_clump, m_parameters);
        }
    }
}

BlackDoomCtrlUnit_DispEye::~BlackDoomCtrlUnit_DispEye() {
    if (m_clump != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
        fn_80457468(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
    if (m_parameters != 0) {
        delete m_parameters;
        m_parameters = 0;
    }
}

/* Places the eye at the boss's motion node 30 moved by field_0x48, and fades it with the boss
 * (behaviour from the body). */
bool BlackDoomCtrlUnit_DispEye::Update(float arg) {
    if (m_blackDoomParam->field_0x3C == 0 || m_frame == 0) {
        return false;
    }
    MotionTransform *transform = fn_80415E70(m_blackDoomParam->field_0x3C, 30);
    RwMatrix *matrix = &m_frame->modelling;
    fn_80016390(matrix, &transform->matrix);
    matrix->pos.x += m_blackDoomParam->field_0x48.x;
    matrix->pos.y += m_blackDoomParam->field_0x48.y;
    matrix->pos.z += m_blackDoomParam->field_0x48.z;
    fn_8048722C(m_frame);
    if (m_parameters != 0) {
        m_parameters->SetAlpha(m_blackDoomParam->field_0x38);
    }
    return false;
}

//! @bug The virtual base is given m_blackDoomParam before it is set. The read never happens:
//! BlackDoomCtrlUnit is abstract, so the most derived unit always constructs BossCtrlUnit itself.
BlackDoomCtrlUnit::BlackDoomCtrlUnit(BlackDoomVarParam *param)
    : BossCtrlUnit(m_blackDoomParam), m_blackDoomParam(param) {}

BlackDoomCtrlUnit_DispAura::BlackDoomCtrlUnit_DispAura(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param), m_clump(0), m_motion(0), m_parameters(0) {
    field_0x4 = 3;
    RpClump *source =
        static_cast<RpClump *>(UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_BOSS, 7));
    if (source != 0) {
        m_clump = fn_80457090(source);
    }
    if (m_clump != 0) {
        int index = fn_80169350(fn_80169364(m_clump));
        RpWorld *world = UnkManager_8003A840::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        if (m_blackDoomParam->field_0x3C != 0) {
            m_motion = new Unk80015A7C(m_clump, m_blackDoomParam->field_0x3C);
        }
        m_parameters = new Unk801A35ACParameters;
        if (m_parameters != 0) {
            m_parameters->field_0x24 = 8;
            m_parameters->SetAlpha(m_blackDoomParam->field_0x38);
            fn_80038198(m_clump, m_parameters);
        }
    }
}

BlackDoomCtrlUnit::~BlackDoomCtrlUnit() {}

BlackDoomCtrlUnit_DispAura::~BlackDoomCtrlUnit_DispAura() {
    if (m_motion != 0) {
        delete m_motion;
        m_motion = 0;
    }
    if (m_clump != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
        fn_80457468(m_clump);
        m_clump = 0;
    }
    if (m_parameters != 0) {
        delete m_parameters;
        m_parameters = 0;
    }
}

/* Plays the aura's motion at the boss's motion offset, fades it with the boss and plays sound
 * 0x8030 at the boss while the boss is visible (behaviour from the body). */
bool BlackDoomCtrlUnit_DispAura::Update(float arg) {
    if (m_motion != 0) {
        m_motion->fn_80015980(&m_blackDoomParam->field_0x48);
    }
    if (m_parameters != 0) {
        m_parameters->SetAlpha(m_blackDoomParam->field_0x38);
    }
    if (m_blackDoomParam->field_0x38 > 0.0f) {
        fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x8030,
                    &m_blackDoomParam->m_charInfo->m_position, this, 3, 0, 3);
    }
    return false;
}
