/* The control units of the Heavy Dog bosses (see Game/HeavyDogCtrlUnit.h). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/HeavyDogCtrlUnit.h"
#include "Game/AngleConversion.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/CharInfo.h"
#include "Game/BossVarParam.h"
#include "Game/EnemyDispCommon.h"
#include "Game/Target.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkSphere_80035CEC.h"
#include "Game/WeaponItem.h"
#include "Game/fn_80221BA8.h"
#include "Game/PlayerManage.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerTargetBase.h"
#include "Game/UnkBossCharaColliImpl_8017956C.h"
#include "Game/CharaColliAttack.h"
#include "Game/LockonTarget.h"
#include "Game/CharaColliBase.h"
#include "Game/fn_80037A80.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_80169350.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/MotionCallbackContainer.h"
#include "Game/SharedConstants.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* Tracks the player (behaviour from the body): field_0x194 and the target point field_0x17C get
 * the player's position, and field_0x17C then moves from field_0x188, last frame's point, by at
 * most m_params.field_0x40 a second. From the boss's position to it, field_0x1B4 gets the height
 * difference, field_0x1B0 the horizontal distance and field_0x1BC the heading; field_0x1B8 gets
 * the heading of the point from the origin (the player's rotation y within 10 of it), field_0x110
 * that of the boss. The lock-on target field_0x1A0 follows the point; without one, the player's
 * current target is handed to the launcher lock-on field_0x1A8. */
bool HeavyDogCtrlUnit_GetStatus::Update(float arg) {
    boost::weak_ptr<CharInfo> player = fn_800A8B74(fn_80074194(), lbl_805EE588);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_heavyDogParam->field_0x194 = playerInfo->m_position;
        m_heavyDogParam->field_0x17C = playerInfo->m_position;
    }

    Fn8040Vector3 offset(m_heavyDogParam->field_0x17C - m_heavyDogParam->field_0x188);
    if (fn_8040CF50(offset) > m_heavyDogParam->m_params.field_0x40 * arg) {
        offset = fn_8040CEE8(offset) * m_heavyDogParam->m_params.field_0x40 * arg;
        m_heavyDogParam->field_0x17C = m_heavyDogParam->field_0x188 + offset;
    }
    m_heavyDogParam->field_0x188 = m_heavyDogParam->field_0x17C;

    offset = m_heavyDogParam->field_0x17C - m_heavyDogParam->m_charInfo->m_position;
    m_heavyDogParam->field_0x1B4 = fn_8000A980(offset.y);
    offset.y = 0.0f;
    m_heavyDogParam->field_0x1B0 = fn_8040CF50(offset);
    m_heavyDogParam->field_0x1BC = fn_80016260(-offset.x, -offset.z);
    //! @bug playerInfo is not checked here: near the origin, a missing player is dereferenced.
    if (fn_8040CF50(m_heavyDogParam->field_0x17C) < 10.0f) {
        m_heavyDogParam->field_0x1B8 = playerInfo->m_rotation.y;
    } else {
        m_heavyDogParam->field_0x1B8 =
            fn_80016260(-m_heavyDogParam->field_0x17C.x, -m_heavyDogParam->field_0x17C.z);
    }
    m_heavyDogParam->field_0x110 = fn_80016260(-m_heavyDogParam->m_charInfo->m_position.x,
                                               -m_heavyDogParam->m_charInfo->m_position.z);

    if (m_heavyDogParam->field_0x1A0) {
        fn_800CCE38(m_heavyDogParam->field_0x1A0.get(), m_heavyDogParam->field_0x17C);
    } else if (playerInfo) {
        boost::shared_ptr<Player::PlayerBase> playerBase =
            boost::dynamic_pointer_cast<Player::PlayerBase>(playerInfo);
        if (playerBase && playerBase->field_0x24C) {
            m_heavyDogParam->field_0x1A8->fn_80061054(playerBase->field_0x24C->fn_80206574());
        }
    }
    return false;
}

HeavyDogCtrlUnit_GetStatus::~HeavyDogCtrlUnit_GetStatus() {}

HeavyDogCtrlUnit_GetStatus::HeavyDogCtrlUnit_GetStatus(HeavyDogVarParam *param)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    field_0x4 = 0;

    boost::weak_ptr<CharInfo> player = fn_800A8B74(fn_80074194(), lbl_805EE588);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_heavyDogParam->field_0x188 = playerInfo->m_position;
    }
}

/* Gives the attack object of probe index of the boss's collision its first and last callbacks
 * (fn_80335FFC and fn_80335A80, which the canopy and body units override). The attack object is
 * not checked for null, and the collision must have at least index + 1 probes. */
HeavyDogCtrlUnit_AttackCallback::HeavyDogCtrlUnit_AttackCallback(HeavyDogVarParam *param, int index)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    field_0x4 = 0;

    UnkPtrList_80028B30<CharaColliBase>::Iterator it;
    int i;
    for (it = m_heavyDogParam->field_0x54->m_probes.Begin(), i = 0;
         it != m_heavyDogParam->field_0x54->m_probes.End(); it++, i++) {
        if (i == index) {
            boost::weak_ptr<CharaColliAttack> attackWeak =
                fn_800C42D0(WorldSingleton::Instance(), *it);
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            attack->field_0x10 = fn_80335FFC();
            attack->field_0x1C = fn_80335A80();
        }
    }
}

/* The attack (param.field_0x0) and its owner are locked without a test, as in the original: the
 * attack calls this while it exists, and its owner is the boss's character info. */
void HeavyDogCtrlUnit_AttackCallbackBody::fn_80233574(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.field_0x0.lock()->m_owner.lock();
    param.field_0x34 = param.field_0x18 - owner->m_position;
    param.field_0x50 = param.field_0x0.lock()->field_0x34;
}

/* A hit on the body is reflected (5) while BossVarParam::field_0x19 is set and otherwise scores
 * (1) without costing the boss health. */
void HeavyDogCtrlUnit_AttackCallbackBody::fn_8023357C(AttackCallbackParam &param) {
    if (m_heavyDogParam->field_0x19) {
        param.field_0x54 = 5;
        return;
    }
    param.field_0x54 = 1;
}

/* As the body's version. */
void HeavyDogCtrlUnit_AttackCallbackCanopy::fn_80233574(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.field_0x0.lock()->m_owner.lock();
    param.field_0x34 = param.field_0x18 - owner->m_position;
    param.field_0x50 = param.field_0x0.lock()->field_0x34;
}

/* A hit on the canopy: reflected (5) while BossVarParam::field_0x19 is set; otherwise it scores
 * and costs the boss param.field_0x50 of its health. While more than one launcher is up it also
 * costs field_0xE8, the selected launcher's share; when that runs out, a launcher is destroyed
 * (the next one that is up when the selected one is the last, else the selected one, and then the
 * next one up is selected) and field_0xE8 is refilled with m_params.field_0x48. The boss changes
 * phase at half health (7) and when its health runs out (8). */
void HeavyDogCtrlUnit_AttackCallbackCanopy::fn_8023357C(AttackCallbackParam &param) {
    if (m_heavyDogParam->field_0x19) {
        param.field_0x54 = 5;
        return;
    }
    param.field_0x54 = 1;
    m_heavyDogParam->field_0x117 = 1;
    m_heavyDogParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_heavyDogParam));
    fn_8016F0CC(&fn_80079808()->field_0x70C, 1,
                (float)m_heavyDogParam->m_params.field_0x28 * param.field_0x50);

    float previousHealth = m_heavyDogParam->field_0x24;
    m_heavyDogParam->field_0x24 = previousHealth - param.field_0x50;
    if (m_heavyDogParam->field_0x24 < 0.0f) {
        m_heavyDogParam->field_0x24 = 0.0f;
    }
    float health = m_heavyDogParam->field_0x24;
    if (m_heavyDogParam->field_0x140 > 1) {
        m_heavyDogParam->field_0xE8 -= param.field_0x50;
        if (m_heavyDogParam->field_0xE8 < 0.0f) {
            if (m_heavyDogParam->field_0x138 == m_heavyDogParam->field_0x13C - 1) {
                int index = m_heavyDogParam->field_0x138;
                do {
                    if (++index == m_heavyDogParam->field_0x13C) {
                        index = 0;
                    }
                } while (!m_heavyDogParam->field_0x144[index].field_0x0 ||
                         m_heavyDogParam->field_0x144[index].field_0x1);
                m_heavyDogParam->field_0x144[index].field_0x1 = 1;
            } else {
                m_heavyDogParam->field_0x144[m_heavyDogParam->field_0x138].field_0x1 = 1;
                do {
                    if (++m_heavyDogParam->field_0x138 == m_heavyDogParam->field_0x13C) {
                        m_heavyDogParam->field_0x138 = 0;
                    }
                } while (!m_heavyDogParam->field_0x144[m_heavyDogParam->field_0x138].field_0x0 ||
                         m_heavyDogParam->field_0x144[m_heavyDogParam->field_0x138].field_0x1);
            }
            m_heavyDogParam->field_0xE8 += m_heavyDogParam->m_params.field_0x48;
            m_heavyDogParam->field_0x140--;
        }
    }
    if (previousHealth / m_heavyDogParam->field_0x8 > 0.5f &&
        health / m_heavyDogParam->field_0x8 <= 0.5f) {
        m_heavyDogParam->field_0x14 = 7;
    } else if (m_heavyDogParam->field_0x24 <= 0.0f) {
        m_heavyDogParam->field_0x14 = 8;
    }
}

HeavyDogCtrlUnit_Rotate::HeavyDogCtrlUnit_Rotate(HeavyDogVarParam *param)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    field_0x4 = 2;
}

/* Turns the boss (its character's rotation y) towards the heading of the selected launcher from
 * field_0x1BC, or towards -field_0x11C while it moves (field_0x116) faster than
 * m_params.field_0x10 unless field_0x114 is set, by at most m_params.field_0x1C degrees a second
 * (field_0x134, signed); field_0x115 stops the turn. field_0x10C gets the angle still to turn. */
bool HeavyDogCtrlUnit_Rotate::Update(float arg) {
    float heading = m_heavyDogParam->field_0x1BC -
                    m_heavyDogParam->field_0x144[m_heavyDogParam->field_0x138].field_0x4;
    if (!m_heavyDogParam->field_0x114 && m_heavyDogParam->field_0x116 &&
        fn_8040CF50(m_heavyDogParam->field_0x11C) > 0.0001 &&
        m_heavyDogParam->field_0x108 > m_heavyDogParam->m_params.field_0x10) {
        heading = fn_80016260(-m_heavyDogParam->field_0x11C.x, -m_heavyDogParam->field_0x11C.z);
    } else {
        while (fn_8000A980(heading) > lbl_805FAD38) {
            heading += heading > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
        }
    }

    if (!m_heavyDogParam->field_0x115) {
        float turn = heading - m_heavyDogParam->m_charInfo->m_rotation.y;
        while (fn_8000A980(turn) > lbl_805FAD38) {
            turn += turn > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
        }
        m_heavyDogParam->field_0x134 = DegreesToRadians(m_heavyDogParam->m_params.field_0x1C);
        if (fn_8000A980(turn) < m_heavyDogParam->field_0x134 * arg) {
            m_heavyDogParam->m_charInfo->m_rotation.y += turn;
            m_heavyDogParam->field_0x134 = 0.0f;
        } else {
            if (turn < 0.0f) {
                m_heavyDogParam->field_0x134 = -m_heavyDogParam->field_0x134;
            }
            m_heavyDogParam->m_charInfo->m_rotation.y += m_heavyDogParam->field_0x134 * arg;
        }
    } else {
        m_heavyDogParam->field_0x134 = 0.0f;
    }

    m_heavyDogParam->field_0x10C = heading - m_heavyDogParam->m_charInfo->m_rotation.y;
    while (fn_8000A980(m_heavyDogParam->field_0x10C) > lbl_805FAD38) {
        m_heavyDogParam->field_0x10C +=
            m_heavyDogParam->field_0x10C > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
    }
    return false;
}

HeavyDogCtrlUnit_Rotate::~HeavyDogCtrlUnit_Rotate() {}

/* Not matching: in the call to fn_800C7F7C the original loads m_heavyDogParam into r5 and then
 * field_0x3C into r7 before the shapes address into r5; ours loads them through r6 in another
 * order (four words, same instructions and relocations). */
HeavyDogCtrlUnit_RocketLauncher::HeavyDogCtrlUnit_RocketLauncher(HeavyDogVarParam *param,
                                                                 int nodeId)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    field_0x4 = 2;
    if (m_heavyDogParam->field_0x13C >= LAUNCHER_COUNT) {
        m_index = -1;
        return;
    }
    m_index = m_heavyDogParam->field_0x13C++;
    m_heavyDogParam->field_0x140++;
    m_nodeId = nodeId;
    m_angle = 0.0f;
    m_loaded = 0;
    m_raised = 0;
    m_ready = 0;
    m_heavyDogParam->field_0x144[m_index].field_0x0 = 1;
    m_heavyDogParam->field_0x144[m_index].field_0x1 = 0;
    m_heavyDogParam->field_0x144[m_index].field_0x2 = 0;
    m_heavyDogParam->field_0x144[m_index].field_0x4 = 0.0f;

    if (m_heavyDogParam->m_charInfo && m_heavyDogParam->field_0x3C != 0) {
        if (m_heavyDogParam->field_0x13C != LAUNCHER_COUNT) {
            UnkWorld_80021B08 *world = WorldSingleton::Instance();
            UnkSphere_80035CEC sphere(Fn8040Vector3(0.0f, 0.0f, 0.0f), 10.0f);
            UnkBossParamRecordData shapes[] = {
                {0, &sphere, 0x100000, m_nodeId},
                {0, 0, 0, 0},
            };
            m_probe = fn_800C7F7C(world, boost::weak_ptr<CharInfo>(m_heavyDogParam->m_charInfo),
                                  shapes, m_heavyDogParam->field_0x3C, 4, 0);
            if (m_probe) {
                m_probe->SetField0x2C(1);
                boost::weak_ptr<CharaColliAttack> attackWeak(fn_800C4374(world, m_probe));
                boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
                if (attack) {
                    attack->field_0x54 = 0;
                    attack->field_0x3C = 1;
                    attack->field_0x55 = 1;
                    attack->field_0x1C = fn_80335A80();
                }
            } else {
                m_index = -1;
            }
            m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_heavyDogParam->m_charInfo), 0x2C00);
            if (!m_target) {
                m_index = -1;
            }
        }
        m_callback = fn_8033637C();
        fn_80415808(m_heavyDogParam->field_0x3C, m_nodeId, fn_80335844, &m_callback);
    }
    m_reloadTime = 0.0f;
}

HeavyDogCtrlUnit_RocketLauncher::~HeavyDogCtrlUnit_RocketLauncher() {
    m_probe.reset();
    m_target.reset();
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

bool HeavyDogCtrlUnit_RocketLauncher::Update(float arg) {
    if (m_index < 0) {
        return true;
    }
    if (!m_heavyDogParam->field_0x144[m_index].field_0x0) {
        if (m_probe) {
            m_probe.reset();
        }
        if (m_target) {
            m_target.reset();
        }
        return false;
    }
    m_time = arg;

    if (m_heavyDogParam->field_0x144[m_index].field_0x1) {
        m_heavyDogParam->field_0x144[m_index].field_0x0 = 0;
        Fn8040Matrix34 matrix;
        fn_80016370(&matrix, &fn_80415E70(m_heavyDogParam->field_0x3C, m_nodeId)->matrix);
        Fn8040Vector3 position(fn_8040FB08(&matrix));
        UnkRotation3 rotation(fn_80410204(fn_8040C55C(&matrix), 0));
        fn_80016370(&matrix, &fn_80415E70(m_heavyDogParam->field_0x3C, 4010)->matrix);
        Fn8040Vector3 direction(position - fn_8040FB08(&matrix));
        direction = fn_8040CEE8(direction) * 20.0f;
        fn_80221BA8(position, rotation, direction, 0x13, m_heavyDogParam->m_params.field_0x58);
        Fn8040Vector3 effectVector(lbl_805E07A0);
        fn_801A1F54(&position, &effectVector, 0x72);

        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->field_0x6C), 0xB);
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        if (effect) {
            fn_80425E4C(effect.get(), position);
            effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
        }
        return false;
    }

    m_reloadTime += arg;
    if (m_reloadTime > m_heavyDogParam->m_params.field_0x4C) {
        m_reloadTime = m_heavyDogParam->m_params.field_0x4C;
        m_loaded = 1;
    }
    if (m_raised && m_loaded) {
        MotionTransform *transform = fn_80415E70(m_heavyDogParam->field_0x3C, m_nodeId + 1);
        Fn8040Matrix34 matrix;
        fn_80016370(&matrix, &transform->matrix);
        fn_8040B884(&matrix, lbl_805FAD38);
        Fn8040Vector3 muzzle(0.0f, 0.0f, 0.0f);
        muzzle = fn_8040B67C(matrix, muzzle);
        UnkParams_80051D10 params(boost::weak_ptr<CharInfo>(m_heavyDogParam->m_charInfo),
                                  m_heavyDogParam->field_0x1A8, 1, &matrix, &muzzle);
        fn_80051C34(0x13, params);
        fn_8040B884(&matrix, lbl_805FAD38);
        fn_8005B84C(0x13, matrix);
        m_loaded = 0;
        m_raised = 0;
        m_ready = 0;
        m_reloadTime = 0.0f;
        do {
            if (++m_heavyDogParam->field_0x138 == m_heavyDogParam->field_0x13C) {
                m_heavyDogParam->field_0x138 = 0;
            }
        } while (!m_heavyDogParam->field_0x144[m_heavyDogParam->field_0x138].field_0x0 ||
                 m_heavyDogParam->field_0x144[m_heavyDogParam->field_0x138].field_0x1);
    } else if (m_heavyDogParam->field_0x144[m_index].field_0x2 && !m_ready &&
               fn_8000A980(m_heavyDogParam->field_0x134) < 0.0001) {
        m_ready = 1;
    }
    m_heavyDogParam->field_0x144[m_index].field_0x2 = 0;

    if (m_target) {
        if (m_heavyDogParam->field_0x18 && m_target->TestFlags(1)) {
            m_target->ClearFlags(1);
        } else if (!m_heavyDogParam->field_0x18 && !m_target->TestFlags(1)) {
            m_target->SetFlags(1);
        }
    }
    return false;
}

/* The hit sphere's callback: while BossVarParam::field_0x19 is set the hit is reflected (5);
 * otherwise it scores and costs the boss param.field_0x50 of its health and of field_0xE8, the
 * health of the current launcher. When field_0xE8 runs out, the launcher is destroyed, the next
 * launcher is selected if this one was, and field_0xE8 is refilled with m_params.field_0x48. The
 * boss changes phase (7) when its health falls to half. */
void HeavyDogCtrlUnit_RocketLauncher::fn_8023357C(AttackCallbackParam &param) {
    if (m_heavyDogParam->field_0x19) {
        param.field_0x54 = 5;
        return;
    }
    param.field_0x54 = 1;
    m_heavyDogParam->field_0x117 = 1;
    fn_8016F0CC(&fn_80079808()->field_0x70C, 1,
                (float)m_heavyDogParam->m_params.field_0x2C * param.field_0x50);
    m_heavyDogParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_heavyDogParam));

    float previousHealth = m_heavyDogParam->field_0x24;
    m_heavyDogParam->field_0x24 = previousHealth - param.field_0x50;
    if (m_heavyDogParam->field_0x24 < 0.0f) {
        m_heavyDogParam->field_0x24 = 0.0f;
    }
    float health = m_heavyDogParam->field_0x24;
    m_heavyDogParam->field_0xE8 -= param.field_0x50;
    if (m_heavyDogParam->field_0xE8 < 0.0f) {
        m_heavyDogParam->field_0x144[m_index].field_0x1 = 1;
        if (m_heavyDogParam->field_0x138 == m_index) {
            do {
                if (++m_heavyDogParam->field_0x138 == m_heavyDogParam->field_0x13C) {
                    m_heavyDogParam->field_0x138 = 0;
                }
            } while (!m_heavyDogParam->field_0x144[m_heavyDogParam->field_0x138].field_0x0 ||
                     m_heavyDogParam->field_0x144[m_heavyDogParam->field_0x138].field_0x1);
        }
        m_heavyDogParam->field_0xE8 += m_heavyDogParam->m_params.field_0x48;
        m_heavyDogParam->field_0x140--;
    }
    if (previousHealth / m_heavyDogParam->field_0x8 > 0.5f &&
        health / m_heavyDogParam->field_0x8 <= 0.5f) {
        m_heavyDogParam->field_0x14 = 7;
    }
}

/* Raises the launcher (node nodeId + 1) towards field_0x17C, by m_params.field_0x54 degrees a
 * second up to m_params.field_0x50 degrees above the direction to it and at most 45 degrees, while
 * it is the selected launcher and ready (m_raised once it gets there), and lowers it otherwise; the
 * last launcher only sets m_raised. A launcher that is down hides its node (scale 0) and keeps its
 * smoke effect there. The lock-on target follows the node, and the entry's field_0x4 gets the
 * node's heading around the boss's node 4010, wrapped to [-pi, pi]. */
void HeavyDogCtrlUnit_RocketLauncher::fn_803365D4(_stMtnCallbackParam &param) {
    Fn8040Matrix34 matrix;
    fn_80016370(&matrix, param.matrix);
    Fn8040Vector3 position(fn_8040FB08(&matrix));
    if (!m_heavyDogParam->field_0x144[m_index].field_0x0) {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        if (effect) {
            fn_80425E4C(effect.get(), position);
        }
        fn_8040B720(&matrix, 0.0f, 0.0f, 0.0f);
        fn_800163F4(param.matrix, &matrix);
        return;
    }

    if (m_index != m_heavyDogParam->field_0x13C - 1) {
        if (m_index == m_heavyDogParam->field_0x138 && m_ready) {
            Fn8040Vector3 offset(m_heavyDogParam->field_0x17C - position);
            float height = offset.y;
            offset.y = 0.0f;
            float angle = fn_80016260(fn_8040CF50(offset), height);
            float maxAngle = angle + DegreesToRadians(m_heavyDogParam->m_params.field_0x50);
            if (maxAngle > DegreesToRadians(45.0f)) {
                maxAngle = DegreesToRadians(45.0f);
            }
            m_angle += m_time * DegreesToRadians(m_heavyDogParam->m_params.field_0x54);
            if (m_angle > maxAngle) {
                m_angle = maxAngle;
                m_raised = 1;
            }
        } else {
            m_angle -= m_time * DegreesToRadians(m_heavyDogParam->m_params.field_0x54);
            if (m_angle < 0.0f) {
                m_angle = 0.0f;
            }
        }
        fn_8040B884(&matrix, m_angle);
        fn_800163F4(param.matrix, &matrix);
    } else if (m_ready) {
        m_raised = 1;
    }

    if (m_target) {
        fn_800CCE38(m_target.get(), position);
    }
    MotionTransform *transform = fn_80415E70(m_heavyDogParam->field_0x3C, 4010);
    if (transform != 0) {
        fn_80016370(&matrix, &transform->matrix);
        position = fn_8040B67C(fn_8040BEF8(&matrix), position);
        m_heavyDogParam->field_0x144[m_index].field_0x4 = fn_80016260(-position.x, -position.z);
        while (fn_8000A980(m_heavyDogParam->field_0x144[m_index].field_0x4) > lbl_805FAD38) {
            m_heavyDogParam->field_0x144[m_index].field_0x4 +=
                m_heavyDogParam->field_0x144[m_index].field_0x4 > 0.0f ? -2.0f * lbl_805FAD38
                                                                       : 2.0f * lbl_805FAD38;
        }
    }
}

const int HeavyDogCtrlUnit_RocketLauncher::LAUNCHER_COUNT = 7;

/* Not matching: the four member-function pointers bound here are copied from a constant pool in
 * .data. The original pool follows a 0xC-byte base-class list at the start of the unit's .data
 * (0x80548BE0), so its twelve loads use offsets 0xC higher than ours; the instructions and
 * relocations are otherwise the same. */
HeavyDogCtrlUnit_Engine::HeavyDogCtrlUnit_Engine(HeavyDogVarParam *param, int nodeId)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    field_0x4 = 2;
    m_nodeId = nodeId;
    m_active = 0;
    m_angle = 0.0f;
    m_angularVelocity = 0.0f;
    if (m_heavyDogParam->field_0x3C != 0) {
        m_positionCallback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&HeavyDogCtrlUnit_Engine::fn_8024B33C, this, _1));
        fn_80415808(m_heavyDogParam->field_0x3C, m_nodeId, fn_80335844, &m_positionCallback);

        m_tiltCallback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&HeavyDogCtrlUnit_Engine::fn_8024B128, this, _1));
        fn_80415808(m_heavyDogParam->field_0x3C, m_nodeId + 1, fn_80335844, &m_tiltCallback);

        m_effectCallback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&HeavyDogCtrlUnit_Engine::fn_8024AFD4, this, _1));
        fn_80415808(m_heavyDogParam->field_0x3C, m_nodeId + 10, fn_80335844, &m_effectCallback);
        fn_80415808(m_heavyDogParam->field_0x3C, m_nodeId + 11, fn_80335844, &m_effectCallback);
        fn_80415808(m_heavyDogParam->field_0x3C, m_nodeId + 12, fn_80335844, &m_effectCallback);

        m_activeEffectCallback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&HeavyDogCtrlUnit_Engine::fn_8024AE34, this, _1));
        fn_80415808(m_heavyDogParam->field_0x3C, m_nodeId + 20, fn_80335844,
                    &m_activeEffectCallback);
        fn_80415808(m_heavyDogParam->field_0x3C, m_nodeId + 21, fn_80335844,
                    &m_activeEffectCallback);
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
    m_time = arg;
    return false;
}

void HeavyDogCtrlUnit_Engine::fn_8024B33C(_stMtnCallbackParam &param) {
    if (m_heavyDogParam->field_0x1A) {
        Fn8040Matrix34 matrix;
        fn_80016370(&matrix, param.matrix);
        m_position = fn_8040FB08(&matrix);
        matrix = lbl_805E0720;
        fn_8040B59C(&matrix, m_position);
        fn_800163F4(param.matrix, &matrix);
    }
}

void HeavyDogCtrlUnit_Engine::fn_8024B128(_stMtnCallbackParam &param) {
    Fn8040Matrix34 matrix;
    fn_80016370(&matrix, param.matrix);
    Fn8040Vector3 position(fn_8040FB08(&matrix));
    Fn8040Vector3 offset(position - m_position);
    Fn8040Vector3 velocity(m_heavyDogParam->field_0x128);

    float acceleration = 0.0f;
    if (velocity.y > m_heavyDogParam->m_params.field_0x18) {
        acceleration += DegreesToRadians(20.0f);
    }
    if (velocity.y < -m_heavyDogParam->m_params.field_0x18) {
        acceleration -= DegreesToRadians(20.0f);
    }
    velocity.y = 0.0f;
    if (fn_8040CF50(velocity) < m_heavyDogParam->m_params.field_0x18) {
        m_active = 0;
        acceleration += DegreesToRadians(40.0f);
    } else if (fn_8040CF90(velocity, offset) < 0.0f) {
        m_active = 1;
        acceleration -= DegreesToRadians(40.0f);
    } else {
        m_active = 0;
        acceleration += DegreesToRadians(40.0f);
    }

    m_angularVelocity += acceleration * m_time;
    m_angle += m_angularVelocity * m_time;
    if (m_angle < DegreesToRadians(-20.0f)) {
        m_angle = DegreesToRadians(-20.0f);
        m_angularVelocity = 0.0f;
    }
    if (m_angle > DegreesToRadians(20.0f)) {
        m_angle = DegreesToRadians(20.0f);
        m_angularVelocity = 0.0f;
    }
    fn_8040B884(&matrix, m_angle);
    fn_800163F4(param.matrix, &matrix);
}

void HeavyDogCtrlUnit_Engine::fn_8024AFD4(_stMtnCallbackParam &param) {
    Fn8040Matrix34 matrix;
    fn_80016370(&matrix, param.matrix);
    boost::weak_ptr<EffectElement> &slot = m_effects[param.nodeId % 10];
    boost::shared_ptr<EffectElement> effect = slot.lock();
    if (effect) {
        fn_80425E68(effect.get(), matrix);
    } else {
        slot = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->field_0x6C), 0xE);
        boost::shared_ptr<EffectElement> created = slot.lock();
        if (created) {
            fn_80425E68(created.get(), matrix);
            created->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
        }
    }
}

void HeavyDogCtrlUnit_Engine::fn_8024AE34(_stMtnCallbackParam &param) {
    Fn8040Matrix34 matrix;
    fn_80016370(&matrix, param.matrix);
    boost::weak_ptr<EffectElement> &slot = m_effects[param.nodeId % 10 + 3];
    boost::shared_ptr<EffectElement> effect = slot.lock();
    if (effect) {
        if (m_active) {
            fn_80425E68(effect.get(), matrix);
        } else {
            effect->RequestStop();
            effect.reset();
        }
    } else if (m_active) {
        slot = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->field_0x6C), 0xE);
        boost::shared_ptr<EffectElement> created = slot.lock();
        if (created) {
            fn_80425E68(created.get(), matrix);
            created->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
        }
    }
}

HeavyDogCtrlUnit_Barrier::HeavyDogCtrlUnit_Barrier(HeavyDogVarParam *param,
                                                   const Fn8040Vector3 *position, bool arg)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    m_arg = arg;
    m_time = 0.0f;
    m_phase = 0;
    m_radius = 0.0f;
    m_position = *position;
    /* Both branches launch effect 0x12. */
    if (arg) {
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->field_0x6C), 0x12);
    } else {
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->field_0x6C), 0x12);
    }
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        fn_80425E4C(effect.get(), *position);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }
    m_vibration = fn_8034DD9C(8, &m_position, -2);
}

HeavyDogCtrlUnit_Barrier::~HeavyDogCtrlUnit_Barrier() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
    if (m_attack) {
        m_attack.reset();
    }
    fn_8034DB60(m_vibration);
}

bool HeavyDogCtrlUnit_Barrier::Update(float arg) {
    m_time += arg;
    m_radius = m_heavyDogParam->m_params.field_0x5C;
    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x7D36, &m_position, this, 3, 0, 3);
    switch (m_phase) {
    case 0:
        if (m_time < 0.5f) {
            m_radius *= m_time / 0.5f;
        } else {
            m_phase = 1;
        }
        break;
    case 1:
        if (m_time > m_heavyDogParam->m_params.field_0x64) {
            return true;
        }
        break;
    }

    if (m_attack) {
        m_attack.reset();
    }
    Fn8040Vector3 offset(m_heavyDogParam->field_0x194 - m_position);
    float height = fn_8000A980(offset.y);
    offset.y = 0.0f;
    if (fn_8040CF50(offset) < m_radius && height < 0.5f * m_heavyDogParam->m_params.field_0x60) {
        UnkWorld_80021B08 *world = WorldSingleton::Instance();
        m_attack = fn_800C7EA8(world, m_heavyDogParam->field_0x194, 10.0f, 0, 4, 0,
                               boost::weak_ptr<CharInfo>(lbl_805EE698), lbl_805E07A0);
        if (m_attack) {
            m_attack->SetField0x2C(1);
            boost::weak_ptr<CharaColliAttack> attackWeak(fn_800C4374(world, m_attack));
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

/* Hit callback: the push direction is the hit point minus the barrier's centre, and the damage is
 * the attack's field_0x34. The attack is locked without a test: it calls this while it exists. */
void HeavyDogCtrlUnit_Barrier::fn_80233574(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attack = param.field_0x0;
    param.field_0x34 = param.field_0x18 - m_position;
    param.field_0x50 = attack.lock()->field_0x34;
}

HeavyDogCtrlUnit_CheckLauncherNum::HeavyDogCtrlUnit_CheckLauncherNum(HeavyDogVarParam *param,
                                                                     int soundId)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    field_0x4 = 2;
    m_soundId = soundId;
    m_count = m_heavyDogParam->field_0x140;
}

HeavyDogCtrlUnit_CheckLauncherNum::~HeavyDogCtrlUnit_CheckLauncherNum() {}

bool HeavyDogCtrlUnit_CheckLauncherNum::Update(float arg) {
    if (m_count > m_heavyDogParam->field_0x140) {
        fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), m_soundId, 0, -1);
    }
    m_count = m_heavyDogParam->field_0x140;
    return false;
}

void HeavyDogCtrlUnit_CheckMotionAttribute::OnMotionEvent(u16 id, void *payload) {
    switch (id) {
    case 0x5000:
        m_heavyDogParam->field_0x1D4 = static_cast<UnkMotionEventPayload_802A5A20 *>(payload);
        break;
    case 0x5001:
        break;
    }
}

HeavyDogCtrlUnit_DispCanopy::HeavyDogCtrlUnit_DispCanopy(HeavyDogVarParam *param, int resourceIndex)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    field_0x4 = 3;
    //! @bug The original leaves m_clump and m_frame unset; when the resource is missing it tests
    //! the unset m_clump here and Update tests both.
#ifndef SHADOW_MATCHING
    m_clump = 0;
    m_frame = 0;
#endif

    RpClump *source = static_cast<RpClump *>(
        UnkResourceManager_800122D4::Instance()->GetData(0x16, resourceIndex));
    if (source != 0) {
        m_clump = fn_80457090(source);
    }
    if (m_clump != 0) {
        int index = fn_80169350(fn_80169364(m_clump));
        RpWorld *world = fn_800593D0(fn_8003A840(), index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        fn_800389F8(m_clump, 8);
    }
}

HeavyDogCtrlUnit_DispCanopy::~HeavyDogCtrlUnit_DispCanopy() {
    if (m_clump != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
        fn_80457468(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
}

/* Places the canopy at motion node 4010 plus the boss's offset field_0x48. */
bool HeavyDogCtrlUnit_DispCanopy::Update(float arg) {
    if (m_heavyDogParam->field_0x3C == 0 || m_frame == 0 || m_clump == 0) {
        return false;
    }
    MotionTransform *transform = fn_80415E70(m_heavyDogParam->field_0x3C, 4010);
    RwMatrix *modelling = &m_frame->modelling;
    fn_80016390(modelling, &transform->matrix);
    modelling->pos.x += m_heavyDogParam->field_0x48.x;
    modelling->pos.y += m_heavyDogParam->field_0x48.y;
    modelling->pos.z += m_heavyDogParam->field_0x48.z;
    fn_8048722C(m_frame);
    return false;
}

HeavyDogCtrlUnit_DispEnergy::HeavyDogCtrlUnit_DispEnergy(HeavyDogVarParam *param, int resourceIndex)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    field_0x4 = 3;
    //! @bug The original leaves m_clump and m_frame unset; when the resource is missing it tests
    //! the unset m_clump here and Update tests both.
#ifndef SHADOW_MATCHING
    m_clump = 0;
    m_frame = 0;
#endif

    RpClump *source = static_cast<RpClump *>(
        UnkResourceManager_800122D4::Instance()->GetData(0x16, resourceIndex));
    if (source != 0) {
        m_clump = fn_80457090(source);
    }
    if (m_clump != 0) {
        int index = fn_80169350(fn_80169364(m_clump));
        RpWorld *world = fn_800593D0(fn_8003A840(), index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        fn_800389F8(m_clump, 8);
    }
    m_state = 0;
}

HeavyDogCtrlUnit_DispEnergy::~HeavyDogCtrlUnit_DispEnergy() {
    if (m_clump != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
        fn_80457468(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

/* Charges field_0x1C0 by arg up to field_0x1C4 and tints the model: red falls from 1 to 0 over the
 * upper half of the charge, green rises from 0 to 1 over the lower half. The state is 0 while
 * field_0x1C0 is negative (no tint), 1 below half, 2 above half, 3 when it reaches field_0x1C4 in
 * this update and 4 once it was already above it. Each change of state stops the current effect
 * and launches the state's effect (1, 0, 2 or 0x18; none in state 0), which follows node 4010
 * plus the boss's offset field_0x48. */
bool HeavyDogCtrlUnit_DispEnergy::Update(float arg) {
    if (m_heavyDogParam->field_0x3C == 0 || m_frame == 0 || m_clump == 0) {
        return false;
    }

    int state = 0;
    if (m_heavyDogParam->field_0x1C0 < 0.0f) {
        state = 0;
    } else if (m_heavyDogParam->field_0x1C0 > m_heavyDogParam->field_0x1C4) {
        state = 4;
    } else {
        m_heavyDogParam->field_0x1C0 += arg;
        if (m_heavyDogParam->field_0x1C0 > m_heavyDogParam->field_0x1C4) {
            m_heavyDogParam->field_0x1C0 = m_heavyDogParam->field_0x1C4;
            state = 3;
        }
        RwRGBAReal color = {1.0f, 1.0f, 0.0f, 1.0f};
        if (m_heavyDogParam->field_0x1C0 > 0.5f * m_heavyDogParam->field_0x1C4) {
            color.red = 2.0f * (m_heavyDogParam->field_0x1C4 - m_heavyDogParam->field_0x1C0) /
                        m_heavyDogParam->field_0x1C4;
            if (state == 0) {
                state = 2;
            }
        }
        if (m_heavyDogParam->field_0x1C0 < 0.5f * m_heavyDogParam->field_0x1C4) {
            color.green = 2.0f * m_heavyDogParam->field_0x1C0 / m_heavyDogParam->field_0x1C4;
            if (state == 0) {
                state = 1;
            }
        }
        fn_80039114(m_clump, &color);
    }

    MotionTransform *transform = fn_80415E70(m_heavyDogParam->field_0x3C, 4010);
    RwMatrix *modelling = &m_frame->modelling;
    fn_80016390(modelling, &transform->matrix);
    Fn8040Vector3 position(modelling->pos.x, modelling->pos.y, modelling->pos.z);
    modelling->pos.x += m_heavyDogParam->field_0x48.x;
    modelling->pos.y += m_heavyDogParam->field_0x48.y;
    modelling->pos.z += m_heavyDogParam->field_0x48.z;
    fn_8048722C(m_frame);

    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (m_state != state) {
        if (effect) {
            effect->RequestStop();
        }
        switch (state) {
        case 1:
            m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->field_0x6C), 1);
            break;
        case 2:
            m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->field_0x6C), 0);
            break;
        case 3:
            m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->field_0x6C), 2);
            break;
        case 4:
            m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<EffectLaunchInfo>(m_heavyDogParam->field_0x6C), 0x18);
            break;
        }
        effect = m_effect.lock();
        if (effect) {
            fn_80425E4C(effect.get(), position);
            effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
        }
        m_state = state;
    } else if (effect) {
        fn_80425E4C(effect.get(), position);
    }
    return false;
}

//! @bug The virtual base is given m_heavyDogParam before it is set. The read never happens:
//! HeavyDogCtrlUnit is abstract, so the most derived unit always constructs BossCtrlUnit itself.
HeavyDogCtrlUnit::HeavyDogCtrlUnit(HeavyDogVarParam *param)
    : BossCtrlUnit(m_heavyDogParam), m_heavyDogParam(param) {}

HeavyDogCtrlUnit_DestroyEffect::HeavyDogCtrlUnit_DestroyEffect(HeavyDogVarParam *param)
    : BossCtrlUnit(param), HeavyDogCtrlUnit(param) {
    field_0x4 = 3;
    m_position = lbl_805E07A0;
    m_rotation = lbl_805E07A0;
    m_effect = fn_801D2BEC(0, &m_position, &m_rotation, 0x228, &lbl_8057D6A0.field_0xC.field_0x18);
}

HeavyDogCtrlUnit::~HeavyDogCtrlUnit() {}

HeavyDogCtrlUnit_DestroyEffect::~HeavyDogCtrlUnit_DestroyEffect() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

bool HeavyDogCtrlUnit_DestroyEffect::Update(float arg) {
    MotionTransform *transform = fn_80415E70(m_heavyDogParam->field_0x3C, 4010);
    m_position.x = transform->matrix.values[0][3];
    m_position.y = transform->matrix.values[1][3];
    m_position.z = transform->matrix.values[2][3];
    return false;
}
