/* The control units shared by the BlackBull bosses (class names from RTTI). File name inferred
 * from the classes. Definitions are in address order. */
#include "Game/BlackBullCtrlUnit.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/EnemyDispCommon.h"
#include "Game/Player.h"
#include "Game/PlayerManage.h"
#include "Game/BossCtrlUnit.h"
#include "Game/UnkBossCharaColliImpl_8017956C.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/fn_80015D68.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultList;
#include "Game/UnkSoundManager_80053164.h"

using Sonicteam::System::Geometry::Line;

/* Turns matrix about its x and then its y axis so that it faces target, by at most maxAngle away
 * from its forward axis (behaviour from the body). */
void fn_80242F0C(Fn8040Matrix34 *matrix, const Fn8040Vector3 &target, float maxAngle) {
    float limit = std::tan(maxAngle);
    Fn8040Vector3 local = fn_8040B67C(fn_8040BEF8(matrix), target);
    float depth = fn_8000A980(local.z);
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
    fn_8040B884(matrix, pitch);
    fn_8040B848(matrix, yaw);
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
    boost::weak_ptr<CharInfo> player = fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackBullParam->field_0x144 = playerInfo->m_position;
    }
}

BlackBullCtrlUnit_GetStatus::~BlackBullCtrlUnit_GetStatus() {}

bool BlackBullCtrlUnit_GetStatus::Update(float arg) {
    boost::weak_ptr<CharInfo> player = fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_blackBullParam->field_0x150 = playerInfo->m_position;
        if (!m_blackBullParam->field_0x122) {
            m_blackBullParam->field_0x138 = playerInfo->m_position;
        }
        if (fn_800B79C0(playerInfo)) {
            m_blackBullParam->field_0x168 = 1;
        } else {
            m_blackBullParam->field_0x168 = 0;
        }
        if (fn_800B7AD0(playerInfo)) {
            m_blackBullParam->field_0x169 = 1;
        } else {
            m_blackBullParam->field_0x169 = 0;
        }
    }

    Fn8040Vector3 offset(m_blackBullParam->field_0x138 - m_blackBullParam->field_0x144);
    if (fn_8040CF50(offset) > m_blackBullParam->field_0xDC * arg) {
        offset = fn_8040CEE8(offset) * m_blackBullParam->field_0xDC * arg;
        m_blackBullParam->field_0x138 = m_blackBullParam->field_0x144 + offset;
    }
    m_blackBullParam->field_0x144 = m_blackBullParam->field_0x138;

    offset = m_blackBullParam->field_0x138 - m_blackBullParam->m_charInfo->m_position;
    offset.y = 0.0f;
    m_blackBullParam->field_0x15C = fn_8040CF50(offset);
    m_blackBullParam->field_0x160 =
        fn_80016260(-m_blackBullParam->field_0x138.x, -m_blackBullParam->field_0x138.z);
    m_blackBullParam->field_0x164 = fn_80016260(-offset.x, -offset.z);
    m_blackBullParam->field_0x11C = fn_80016260(-m_blackBullParam->m_charInfo->m_position.x,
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
                fn_800C42D0(WorldSingleton::Instance(), *it);
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            attack->field_0x10 = fn_80335FFC();
            attack->field_0x1C = fn_80335A80();
        }
    }
}

void BlackBullCtrlUnit_AttackCallbackBody::fn_80233574(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.field_0x0.lock()->m_owner.lock();
    param.field_0x34 = param.field_0x18 - owner->m_position;
    param.field_0x50 = param.field_0x0.lock()->field_0x34;
}

void BlackBullCtrlUnit_AttackCallbackBody::fn_8023357C(AttackCallbackParam &param) {
    if (m_blackBullParam->field_0x19) {
        param.field_0x54 = 5;
        return;
    }
    m_blackBullParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackBullParam));
    Fn8040Vector3 effectVector(lbl_805E07A0);
    fn_801A1F54(&param.field_0x18, &effectVector, 0x225);
    param.field_0x54 = 1;
}

void BlackBullCtrlUnit_AttackCallbackEye::fn_80233574(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.field_0x0.lock()->m_owner.lock();
    param.field_0x34 = param.field_0x18 - owner->m_position;
    param.field_0x50 = param.field_0x0.lock()->field_0x34;
}

void BlackBullCtrlUnit_AttackCallbackEye::fn_8023357C(AttackCallbackParam &param) {
    if (m_blackBullParam->field_0x19) {
        param.field_0x54 = 5;
        return;
    }
    param.field_0x54 = 1;

    m_blackBullParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackBullParam));
    Fn8040Vector3 effectVector(lbl_805E07A0);
    fn_801A1F54(&param.field_0x18, &effectVector, 0x69);

    float previousHealth = m_blackBullParam->field_0x24;
    m_blackBullParam->field_0x24 = previousHealth - param.field_0x50;
    if (m_blackBullParam->field_0x24 < 0.0f) {
        m_blackBullParam->field_0x24 = 0.0f;
    }
    float health = m_blackBullParam->field_0x24;
    m_blackBullParam->field_0x174 += param.field_0x50;
    fn_8016F0CC(&UnkManager_80079808::Instance()->field_0x70C, 0,
                (float)m_blackBullParam->field_0x94 * param.field_0x50);

    boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock();
    if (attack->field_0x40 & 0xBC0) {
        m_blackBullParam->field_0x178 += param.field_0x50;
    }
    /* A hit with flag 8 also knocks the boss away from where it was hit. */
    if (attack->field_0x40 & 8) {
        Fn8040Vector3 push(param.field_0x34);
        push.y = 0.0f;
        fn_8040CE74(&push);
        push *= m_blackBullParam->field_0xA4;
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
    if (attack->field_0x40 & 8) {
        m_blackBullParam->field_0x14 = 7;
        return;
    }
}

/* The attack (param.field_0x0) and its owner are locked without a test, as in the original: the
 * attack calls this while it exists, and its owner is the boss's character info. */
void BlackBullCtrlUnit_AttackCallbackOther::fn_80233574(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.field_0x0.lock()->m_owner.lock();
    param.field_0x34 = param.field_0x18 - owner->m_position;
    param.field_0x50 = param.field_0x0.lock()->field_0x34;
}

void BlackBullCtrlUnit_AttackCallbackOther::fn_8023357C(AttackCallbackParam &param) {
    if (m_blackBullParam->field_0x19) {
        param.field_0x54 = 5;
        return;
    }
    param.field_0x54 = 1;

    m_blackBullParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_blackBullParam));
    Fn8040Vector3 effectVector(lbl_805E07A0);
    fn_801A1F54(&param.field_0x18, &effectVector, 0x225);
}

BlackBullCtrlUnit_Move::BlackBullCtrlUnit_Move(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
}

BlackBullCtrlUnit_Move::~BlackBullCtrlUnit_Move() {}

bool BlackBullCtrlUnit_Move::Update(float arg) {
    float yaw = m_blackBullParam->field_0x164;
    if (!m_blackBullParam->field_0x120) {
        Fn8040Vector3 offset(m_blackBullParam->field_0xFC -
                             m_blackBullParam->m_charInfo->m_position);
        Fn8040Vector3 acceleration(offset * m_blackBullParam->field_0x74);
        SubtractVector(&acceleration, m_blackBullParam->field_0x128 * m_blackBullParam->field_0x78);
        AddVector(&m_blackBullParam->field_0x128, acceleration * arg);
        AddVector(&m_blackBullParam->m_charInfo->m_position, m_blackBullParam->field_0x128 * arg);
        if (m_blackBullParam->field_0x123 &&
            m_blackBullParam->field_0x114 > m_blackBullParam->field_0x7C) {
            yaw = fn_80016260(-m_blackBullParam->field_0x128.x, -m_blackBullParam->field_0x128.z);
        }
    } else {
        m_blackBullParam->field_0x128 = lbl_805E07A0;
    }
    m_blackBullParam->field_0x114 =
        fn_8040CF50(m_blackBullParam->field_0xFC - m_blackBullParam->m_charInfo->m_position);

    if (!m_blackBullParam->field_0x121) {
        float turn = yaw - m_blackBullParam->m_charInfo->m_rotation.y;
        while (fn_8000A980(turn) > lbl_805FAD38) {
            turn += turn > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
        }
        float acceleration = turn * m_blackBullParam->field_0x80;
        acceleration -= m_blackBullParam->field_0x134 * m_blackBullParam->field_0x84;
        m_blackBullParam->field_0x134 += acceleration * arg;
        m_blackBullParam->m_charInfo->m_rotation.y += m_blackBullParam->field_0x134 * arg;
    } else {
        m_blackBullParam->field_0x134 = 0.0f;
    }

    m_blackBullParam->field_0x118 = yaw - m_blackBullParam->m_charInfo->m_rotation.y;
    while (fn_8000A980(m_blackBullParam->field_0x118) > lbl_805FAD38) {
        m_blackBullParam->field_0x118 +=
            m_blackBullParam->field_0x118 > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
    }
    return false;
}

BlackBullCtrlUnit_KnockOff::BlackBullCtrlUnit_KnockOff(BlackBullVarParam *param,
                                                       const Fn8040Vector3 *velocity)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_velocity = *velocity;
    if (m_blackBullParam->field_0xAC > 0.0f) {
        Fn8040Vector3 direction(*velocity);
        /* The arena axis the boss is furthest out along; near a diagonal, the one closer to the
         * push. */
        Fn8040Vector3 side(m_blackBullParam->m_charInfo->m_position);
        float x = fn_8000A980(side.x);
        float z = fn_8000A980(side.z);
        if (fn_8000A980(x - z) < 10.0f) {
            Fn8040Vector3 alongX(side.x, 0.0f, 0.0f);
            Fn8040Vector3 alongZ(0.0f, 0.0f, side.z);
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
        fn_8040CE74(&direction);
        fn_8040CE74(&side);

        float cosine = Dot(direction, side);
        Fn8040Vector3 axis(fn_8040CFB8(direction, side));
        float angle = 0.5f * lbl_805FAD38 - fn_80015D68(cosine);
        float limit = m_blackBullParam->field_0xAC * (lbl_805FAD38 / 180.0f);
        if (angle > limit) {
            angle = limit;
        }
        if (angle < -limit) {
            angle = -limit;
        }
        Fn8040Matrix34 rotation;
        fn_8040C148(&rotation, &lbl_805E0720);
        if (axis.y < 0.0f) {
            fn_8040B848(&rotation, angle);
        } else {
            fn_8040B848(&rotation, -angle);
        }
        m_velocity = fn_8040B618(rotation, m_velocity);
    }
}

BlackBullCtrlUnit_KnockOff::~BlackBullCtrlUnit_KnockOff() {}

bool BlackBullCtrlUnit_KnockOff::Update(float arg) {
    float speed = fn_8040CF50(m_velocity);
    if (speed < m_blackBullParam->field_0xA8) {
        return true;
    }
    m_velocity *= 1.0f - m_blackBullParam->field_0xA8 / speed;
    m_blackBullParam->m_charInfo->m_position += m_velocity * arg;
    return false;
}

BlackBullCtrlUnit_AdjustEye::BlackBullCtrlUnit_AdjustEye(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_callback = fn_8033637C();
    fn_80415808(m_blackBullParam->field_0x3C, 0x1394, fn_80335844, &m_callback);
    m_weight = 0.0f;
}

BlackBullCtrlUnit_AdjustEye::~BlackBullCtrlUnit_AdjustEye() {
    fn_80415808(m_blackBullParam->field_0x3C, 0x1394, 0, 0);
}

bool BlackBullCtrlUnit_AdjustEye::Update(float arg) {
    if (m_blackBullParam->field_0x170) {
        m_weight += m_blackBullParam->field_0x9C * arg;
        if (m_weight > 1.0f) {
            m_weight = 1.0f;
        }
    } else {
        m_weight -= m_blackBullParam->field_0x9C * arg;
        if (m_weight < 0.0f) {
            m_weight = 0.0f;
        }
    }
    return false;
}

void BlackBullCtrlUnit_AdjustEye::fn_803365D4(_stMtnCallbackParam &param) {
    Fn8040Matrix34 node;
    fn_80016370(&node, param.matrix);
    Fn8040Matrix34 turned = node;
    fn_80242F0C(&turned, m_blackBullParam->field_0x138, lbl_805FAD38 / 3.0f);
    Fn8040Matrix34 blended = fn_8040EFA4(&node, &turned, m_weight);
    fn_800163F4(param.matrix, &blended);
}

BlackBullCtrlUnit_AdjustNeck::BlackBullCtrlUnit_AdjustNeck(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_callback = fn_8033637C();
    fn_80415808(m_blackBullParam->field_0x3C, 0x1392, fn_80335844, &m_callback);
    m_weight = 0.0f;
}

BlackBullCtrlUnit_AdjustNeck::~BlackBullCtrlUnit_AdjustNeck() {
    fn_80415808(m_blackBullParam->field_0x3C, 0x1392, 0, 0);
}

bool BlackBullCtrlUnit_AdjustNeck::Update(float arg) {
    if (m_blackBullParam->field_0x171) {
        m_weight += m_blackBullParam->field_0xA0 * arg;
        if (m_weight > 1.0f) {
            m_weight = 1.0f;
        }
    } else {
        m_weight -= m_blackBullParam->field_0xA0 * arg;
        if (m_weight < 0.0f) {
            m_weight = 0.0f;
        }
    }
    return false;
}

void BlackBullCtrlUnit_AdjustNeck::fn_803365D4(_stMtnCallbackParam &param) {
    Fn8040Matrix34 node;
    fn_80016370(&node, param.matrix);
    Fn8040Matrix34 turned = node;
    Fn8040Vector3 target(m_blackBullParam->field_0x138);
    Fn8040Vector3 position(*fn_8040C17C(&node, 0, 3), *fn_8040C17C(&node, 1, 3),
                           *fn_8040C17C(&node, 2, 3));

    /* The target may be no higher than the node, less so the further away it is. */
    Fn8040Vector3 offset(target - position);
    offset.y = 0.0f;
    float scale = (1000.0f - fn_8040CF50(offset)) / 1000.0f;
    float limit = scale < 0.0f ? 0.0f : position.y * scale;
    if (target.y > limit) {
        target.y = limit;
    }

    fn_8040B884(&turned, m_blackBullParam->field_0x16C * (lbl_805FAD38 / 180.0f));
    fn_80242F0C(&turned, target, lbl_805FAD38 / 6.0f);
    fn_8040B884(&turned, -m_blackBullParam->field_0x16C * (lbl_805FAD38 / 180.0f));
    Fn8040Matrix34 blended = fn_8040EFA4(&node, &turned, m_weight);
    fn_800163F4(param.matrix, &blended);
}

BlackBullCtrlUnit_FireBall::BlackBullCtrlUnit_FireBall(BlackBullVarParam *param,
                                                       const Fn8040Vector3 *position,
                                                       const Fn8040Vector3 *velocity, int kind)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_position = m_start = *position;
    m_velocity = *velocity;
    m_radius = m_blackBullParam->field_0xCC;
    field_0x14 = 0.0f;
    m_kind = kind;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackBullParam->field_0x6C), 9);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        Fn8040Matrix34 matrix;
        fn_8040C148(&matrix, &lbl_805E0720);
        float scale = m_radius / 20.0f;
        fn_8040B720(&matrix, scale, scale, scale);
        fn_80425E68(effect.get(), matrix);
        effect->SetTranslationSource(&m_position);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }

    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    m_probe = fn_800C7EA8(world, m_position, m_radius, 0, 4, 0,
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
            attack->field_0x3C = 4;
            attack->field_0x55 = 1;
            attack->field_0x1C = fn_80335A80();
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
    Fn8040Vector3 previous(m_position);
    m_position += m_velocity * arg;

    Line segment(previous, m_position);
    CollisionResultList *hits = fn_80021FE4(ProbeWorldSingleton::Instance(), &segment, 1, 6, 0, 0);
    if (hits != 0) {
        m_position = *fn_8001E9BC(hits->fn_8002735C()->hit);
        landed = true;
        delete hits;
    }

    if (fn_8040CF50(m_position - m_start) > m_blackBullParam->field_0xD4) {
        return true;
    }
    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B37, &m_position, this, 3, 0, 3);
    if (landed) {
        switch (m_kind) {
        case 0:
            m_blackBullParam->AddCtrlUnit(new BlackBullCtrlUnit_FireExplosion(
                m_blackBullParam, &m_position, m_blackBullParam->field_0xD8));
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

void BlackBullCtrlUnit_FireBall::fn_80233574(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.field_0x0;
    param.field_0x34 = param.field_0x18 - m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.field_0x50 = attackWeak.lock()->field_0x34;
}

void BlackBullCtrlUnit_FireBall::fn_8023357C(AttackCallbackParam &param) {
    param.field_0x54 = 5;
}

BlackBullCtrlUnit_FireExplosion::BlackBullCtrlUnit_FireExplosion(BlackBullVarParam *param,
                                                                 const Fn8040Vector3 *center,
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
        Fn8040Matrix34 matrix;
        fn_8040C148(&matrix, &lbl_805E0720);
        fn_8040B59C(&matrix, m_center);
        float scale = m_maxRadius / 50.0f;
        fn_8040B720(&matrix, scale, scale, scale);
        fn_80425E68(effect.get(), matrix);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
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
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B38, &m_center, 0, 1);
    }
    if (m_time > 0.5f) {
        return true;
    }

    Fn8040Vector3 offset(m_blackBullParam->field_0x150 - m_center);
    if (fn_8040CF50(offset) < m_radius) {
        UnkWorld_80021B08 *world = WorldSingleton::Instance();
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B39,
                    &m_blackBullParam->field_0x150, 0, 1);
        m_probe = fn_800C7EA8(world, m_blackBullParam->field_0x150, 10.0f, 0, 4, 0,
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

void BlackBullCtrlUnit_FireExplosion::fn_80233574(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.field_0x0;
    param.field_0x34 = param.field_0x18 - m_center;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.field_0x50 = attackWeak.lock()->field_0x34;
}

BlackBullCtrlUnit_WaveRingFire::BlackBullCtrlUnit_WaveRingFire(BlackBullVarParam *param,
                                                               const Fn8040Vector3 *center,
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
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }
    m_scale = 0.0f;
    m_growth = m_blackBullParam->field_0xB4 / 120.0f;
    fn_8040C148(&m_matrix, &lbl_805E0720);
    fn_8040B720(&m_matrix, m_scale, 1.0f, m_scale);
    fn_8040B59C(&m_matrix, m_center);
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B38, &m_center, 0, 1);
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
    fn_8040C148(&m_matrix, &lbl_805E0720);
    fn_8040B59C(&m_matrix, m_center);
    fn_8040B720(&m_matrix, m_scale, 1.0f, m_scale);
    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B3A, &m_center, this, 3, 0, 3);

    Fn8040Vector3 offset(m_blackBullParam->field_0x150 - m_center);
    float height = offset.y;
    offset.y = 0.0f;
    float distance = fn_8040CF50(offset);
    if (120.0f * m_scale > distance && 120.0f * m_scale - m_blackBullParam->field_0xC0 < distance &&
        fn_8000A980(height) < m_blackBullParam->field_0xBC) {
        UnkWorld_80021B08 *world = WorldSingleton::Instance();
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B39,
                    &m_blackBullParam->field_0x150, 0, 1);
        m_probe = fn_800C7EA8(world, m_blackBullParam->field_0x150, 10.0f, 0, 4, 0,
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

    if (120.0f * m_scale > m_blackBullParam->field_0xB8) {
        if (m_spawnWalls) {
            Fn8040Vector3 position;
            Fn8040Vector3 velocity;
            position = m_center;
            velocity = lbl_805E07A0;
            if (m_blackBullParam->m_charInfo->m_position.z < 0.0f) {
                position.z += m_blackBullParam->field_0xB8 - 60.0f;
                velocity.z = m_blackBullParam->field_0xB4;
            } else {
                position.z -= m_blackBullParam->field_0xB8 - 60.0f;
                velocity.z = -m_blackBullParam->field_0xB4;
            }
            m_blackBullParam->AddCtrlUnit(
                new BlackBullCtrlUnit_WallFire(m_blackBullParam, &position, &velocity));

            position = m_center;
            velocity = lbl_805E07A0;
            if (m_blackBullParam->m_charInfo->m_position.x < 0.0f) {
                position.x += m_blackBullParam->field_0xB8 - 60.0f;
                velocity.x = m_blackBullParam->field_0xB4;
            } else {
                position.x -= m_blackBullParam->field_0xB8 - 60.0f;
                velocity.x = -m_blackBullParam->field_0xB4;
            }
            m_blackBullParam->AddCtrlUnit(
                new BlackBullCtrlUnit_WallFire(m_blackBullParam, &position, &velocity));
        }
        return true;
    }
    return false;
}

void BlackBullCtrlUnit_WaveRingFire::fn_80233574(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.field_0x0;
    param.field_0x34 = param.field_0x18 - m_center;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.field_0x50 = attackWeak.lock()->field_0x34;
}

BlackBullCtrlUnit_WallFire::BlackBullCtrlUnit_WallFire(BlackBullVarParam *param,
                                                       const Fn8040Vector3 *position,
                                                       const Fn8040Vector3 *velocity)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_position = m_start = *position;
    m_velocity = *velocity;

    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_blackBullParam->field_0x6C), 0xD);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        Fn8040Vector3 rotation(lbl_805E07A0);
        rotation.y = m_yaw = fn_80016260(-velocity->x, -velocity->z);
        fn_80425D94(effect.get(), rotation);
        effect->SetTranslationSource(&m_position);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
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
    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B3A, &m_position, this, 3, 0, 3);
    if (m_probe) {
        m_probe.reset();
    }

    Fn8040Matrix34 matrix;
    fn_8040C148(&matrix, &lbl_805E0720);
    fn_8040B59C(&matrix, m_position);
    fn_8040B848(&matrix, m_yaw);
    /* The variables' field_0x150 in the wall's frame. */
    Fn8040Vector3 local = fn_8040B67C(fn_8040BEF8(&matrix), m_blackBullParam->field_0x150);
    if (fn_8000A980(local.x) < 100.0f) {
        if (fn_8000A980(local.y) < m_blackBullParam->field_0xBC &&
            local.z < m_blackBullParam->field_0xC0 - 60.0f && local.z > -60.0f) {
            UnkWorld_80021B08 *world = WorldSingleton::Instance();
            m_probe = fn_800C7EA8(world, m_blackBullParam->field_0x150, 10.0f, 0, 4, 0,
                                  boost::weak_ptr<CharInfo>(lbl_805EE698), lbl_805E07A0);
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B39,
                        &m_blackBullParam->field_0x150, 0, 1);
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
    }
    return fn_8040CF50(m_position) > std::sqrt(1280000.0f);
}

void BlackBullCtrlUnit_WallFire::fn_80233574(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.field_0x0;
    param.field_0x34 = m_velocity;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.field_0x50 = attackWeak.lock()->field_0x34;
}

BlackBullCtrlUnit_Dizzy::BlackBullCtrlUnit_Dizzy(BlackBullVarParam *param)
    : BossCtrlUnit(param), BlackBullCtrlUnit(param) {
    field_0x4 = 2;
    m_time = m_blackBullParam->field_0xEC;
    m_rate = m_blackBullParam->field_0xF0 / m_time;
}

BlackBullCtrlUnit_Dizzy::~BlackBullCtrlUnit_Dizzy() {}

bool BlackBullCtrlUnit_Dizzy::Update(float arg) {
    m_time -= arg;
    m_blackBullParam->m_charInfo->m_position.y -= arg * m_rate;
    if (m_time < 0.0f) {
        m_blackBullParam->field_0x125 = 1;
        return true;
    }
    if (m_blackBullParam->field_0x174 > m_blackBullParam->field_0xE8) {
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
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B2E,
                        &m_blackBullParam->m_charInfo->m_position, 0, 1);
            break;
        case 0x30:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B30,
                        &m_blackBullParam->m_charInfo->m_position, 0, 1);
            break;
        case 0x31:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B31,
                        &m_blackBullParam->m_charInfo->m_position, 0, 1);
            break;
        case 0x32:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B32,
                        &m_blackBullParam->m_charInfo->m_position, 0, 1);
            break;
        case 0x34:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B34,
                        &m_blackBullParam->m_charInfo->m_position, 0, 1);
            break;
        case 0x3C:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B3C,
                        &m_blackBullParam->m_charInfo->m_position, 0, 1);
            break;
        case 0x3D:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B3D,
                        &m_blackBullParam->m_charInfo->m_position, 0, 1);
            break;
        case 0x3E:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B3E,
                        &m_blackBullParam->m_charInfo->m_position, 0, 1);
            break;
        case 0x3F:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7B3F,
                        &m_blackBullParam->m_charInfo->m_position, 0, 1);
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
