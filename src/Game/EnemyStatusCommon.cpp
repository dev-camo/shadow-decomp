#include "Game/EnemyStatusCommon.h"
#include "boost/bind.hpp"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/Enemy.h"
#include "Game/EnemyMoveFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/Singleton.h"
#include "Game/fn_801A1FA0.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyTarget.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/UnkSphere_80035CEC.h"
#include "Game/UnkRangeDesc_80037668.h"
#include "Game/SharedConstants.h"
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include "Game/fn_801A4430.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResultList;

void EnemyStatusCommon::fn_801A7F64(bool enable) {
    if (m_targets) {
        if (enable) {
            m_targets->fn_803199D0();
        } else {
            m_targets->fn_80319964();
        }
    }
}

void EnemyStatusCommon::fn_801A7FA0() {
    /* USA (GUPE8P) only does this while the enemy is inside its boundary; Japan (GUPJ8P) and PAL
     * (GUPP8P) always do. */
#if defined(VERSION_GUPE8P)
    const Fn8040Vector3 *position = fn_8017C690(m_enemy);
    if (m_enemy->m_boundary.fn_801A68C0(*position)) {
        fn_8017B710(1);
        fn_8017B718(0);
    }
#else
    fn_8017B710(1);
    fn_8017B718(0);
#endif
}

void EnemyStatusCommon::fn_801A8020(AttackCallbackParam *param) {
    param->field_0x54 = 1;
    boost::shared_ptr<CharInfo> attacker = param->field_0x0.lock()->m_owner.lock();

    float before = field_0x7C;
    if (!field_0x76 && fn_801A8388(param->field_0x50)) {
        field_0x76 = 1;
        if (attacker) {
            fn_801A85B4(attacker);
            if (fn_8021C958(attacker)) {
                field_0x80.Set(0xC);
            }
        }
        field_0x75 = 1;
    }
    float threshold = fn_8017B8D4();
    if (before > threshold && field_0x7C <= threshold) {
        field_0x75 = 1;
    }

    if (field_0x74) {
        m_enemy->m_display->fn_8019B414(param->field_0x18, param->field_0x34);
    }
    if (fn_8000A980(fn_8019B184(m_enemy, &param->field_0x34)) < 0.75f * lbl_805FAD38) {
        field_0x84 = 0;
        if (fn_801A84AC()) {
            fn_8017C684(m_enemy)->y = fn_8019B1D8(m_enemy, param->field_0x34);
        }
    } else {
        field_0x84 = 1;
        if (fn_801A84AC()) {
            fn_8017C684(m_enemy)->y = fn_8019B1D8(m_enemy, fn_80016284(param->field_0x34));
        }
    }
}

void EnemyStatusCommon::fn_801A8258(EnemyColliDetectArgs &args) {
    if (field_0x77) {
        UnkProbeHit_8001E9BC *hit;
        CollisionResultList *hits = args.m_hits;
        for (UnkProbeIterator_80027374 iterator = hits->fn_8001EE04();
             iterator != hits->fn_8001EDEC(); fn_80027398(&iterator)) {
            hit = iterator.node->hit;
            if (hit != 0 && fn_80026588(iterator.node) != 0 &&
                !(fn_80026588(iterator.node) & 0x40000) &&
                !(fn_80026588(iterator.node) & 0x100000)) {
                Fn8040Vector3 push(*fn_8001E9C4(hit));
                fn_8040CE38(&push, -fn_8001E9E8(&hit->field_0xC));
                push.y = 0.0f;
                fn_8040CFF8(fn_80181F0C(m_enemy), &push);
            }
        }
    }
}

void EnemyStatusCommon::fn_801A833C(float) {
    if (m_targets) {
        m_targets->UpdatePositions();
    }
    field_0x74 = 0;
    field_0x75 = 0;
    field_0x84 = -1;
}

bool EnemyStatusCommon::fn_801A8388(float damage) {
    if (damage > 0.0f) {
        field_0x74 = 1;
        field_0x94 += 1.0f;
        if ((field_0x7C -= damage) <= 0.0f) {
            field_0x7C = 0.0f;
            return true;
        }
    }
    return false;
}

void EnemyStatusCommon::fn_801A83D8(float dt) {
    Unk801A4430 *model = m_enemy->m_display->fn_8017CC74();
    m_motionSequence.fn_800C9178(model->m_control, model->m_firstMotionId, dt);
}

void EnemyStatusCommon::fn_801A8440(float) {
    m_motionSequence.fn_800C9554(m_enemy->m_display->fn_8017CC74()->m_control);
}

bool EnemyStatusCommon::fn_801A8494() {
    return field_0x94 > 0.0f;
}

bool EnemyStatusCommon::fn_801A84AC() {
    if (field_0x75 || field_0x76) {
        return true;
    }
    return false;
}

void EnemyStatusCommon::fn_801A84D4() {}

void EnemyStatusCommon::fn_801A84D8() {}

void EnemyStatusCommon::fn_801A84DC() {
    field_0x8.fn_801A9578(0x100000);
}

void EnemyStatusCommon::fn_801A8504(const boost::shared_ptr<CharInfo> &charInfo) {
    switch (m_enemy->m_parameter->fn_8019B464()) {
    case 0:
        fn_8020642C(charInfo, 0x57);
        break;
    case 1:
        if (fn_801A2030()) {
            fn_8020642C(charInfo, 0x6E);
        } else {
            fn_8020642C(charInfo, 0x68);
        }
        break;
    case 2:
        fn_8020642C(charInfo, 0x62);
        break;
    }
}

/* Not matching: the original saves r31 before it reads the pointer, and moves slot 0xB8's result
 * into r4 through r0 where this build moves it directly (11 of the 20 paired words differ, and the
 * original has one extra word). */
void EnemyStatusCommon::fn_801A85B4(const boost::shared_ptr<CharInfo> &charInfo) {
    if (charInfo) {
        fn_8020642C(charInfo, fn_80191A58());
    }
}

void EnemyStatusCommon::fn_801A8608(int kind) {
    unsigned int flags = kind;
    if (flags == 1 && field_0x80.Test(0xC)) {
        flags |= 4;
    }
    UnkGadgetOwner_800C9CD0 *owner = m_enemy->m_set->fn_8017D788();
    int category = m_enemy->m_parameter->fn_8019B464();
    Singleton<Unk801A2AF4, CreateStatic<Unk801A2AF4> >::Instance()->fn_801A2150(owner, category,
                                                                                flags);
}

void EnemyStatusCommon::fn_801A86A8(float dt) {
    *fn_801A89F0(m_enemy) = *fn_8017C690(m_enemy);
    fn_8040CE60(fn_80181F0C(m_enemy));

    if ((field_0x94 -= dt) < 0.0f) {
        field_0x94 = 0.0f;
    }

    field_0x8.fn_801A9910();

    field_0x8E.Set(!m_enemy->m_movement->fn_8019588C());
    field_0x8A.Set(field_0x74);

    if (field_0x75) {
        fn_801A84D4();
        m_enemy->m_movement->fn_8019B460();
        field_0x8C.Set(true);
    } else {
        field_0x8C.Set(false);
    }

    if (m_enemy->m_movement->fn_80187CBC() && m_enemy->m_status->fn_8017B720()) {
        field_0x7C = 0.0f;
    }
    if (field_0x7C > 0.0f) {
        field_0x90.Set(true);
    } else {
        field_0x90.Set(false);
    }

    if (fn_8017B750() && !fn_8017B778()) {
        if (!fn_8017B8CC()) {
            fn_801A8608(1);
        }
        fn_801A84DC();
        if (m_enemy->field_0x20 == 0) {
            fn_801A89CC(false, true);
        } else {
            m_enemy->m_set->fn_8019B358();
            fn_801A89CC(false, false);
        }
/* Japan (GUPJ8P) and PAL (GUPP8P) create the target list in fn_801A8CE8 and check it here. */
#if defined(VERSION_GUPE8P)
        m_targets->fn_80319964();
#else
        if (m_targets) {
            m_targets->fn_80319964();
        }
#endif
    } else if (!fn_8017B750() && fn_8017B778()) {
        fn_801A8608(2);
        field_0x76 = 0;
        field_0x80.Reset(0xC);
        fn_801A84D8();
        fn_801A89CC(true, true);
#if defined(VERSION_GUPE8P)
        m_targets->fn_803199D0();
#else
        if (m_targets) {
            m_targets->fn_803199D0();
        }
#endif
    }
}

void EnemyStatusCommon::fn_801A89CC(bool arg0, bool arg1) {
    field_0x8.fn_801A9844(arg0, arg1);
}

void EnemyStatusCommon::fn_801A8CE8() {
#if !defined(VERSION_GUPE8P)
    m_targets = EnemyTarget::Create(m_enemy, m_enemy->m_parameter->fn_8019B4F8());
#endif
    field_0x8.fn_801A9C70();
    field_0x8.m_detectCallback = boost::function1<void, EnemyColliDetectArgs &>(
        boost::bind(&EnemyStatusCommon::fn_801A8258, this, _1));
}

void EnemyStatusCommon::fn_801A9138() {
    m_motionSequence.fn_801A9214();
    field_0x78 = field_0x7C = m_enemy->m_parameter->fn_8019B4E8();
    /* USA (GUPE8P) creates the target list here; Japan (GUPJ8P) and PAL (GUPP8P) create it in
     * fn_801A8CE8. */
#if defined(VERSION_GUPE8P)
    m_targets = EnemyTarget::Create(m_enemy, m_enemy->m_parameter->fn_8019B4F8());
#endif
}

void EnemyMotionSequenceModule::fn_801A9214() {
    m_data = m_enemy->m_parameter->fn_8019B4C0();
    field_0x24 = m_enemy->m_parameter->fn_8017E14C();
    fn_800C9528();
}

bool EnemyMotionSequenceModule::fn_800C9528() {
    field_0x40 = false;
    return fn_800C9484(m_enemy->m_parameter->fn_8017E14C());
}

/* Not matching: the original keeps this in r3 and reads field_0x30 into r31 before the random
 * call, where this build copies this into r30 and reads the field after the call. The original
 * also loads the flags byte with an indexed load (index * 8 + 7) where this build adds the
 * offset to the entry's address (33 of the 39 paired words differ, and this build has one extra
 * word). */
bool EnemyMotionSequenceModule::fn_800C954C() {
    bool result = false;
    signed char flags = m_group->entries[m_entryIndex].field_0x7;
    if (flags & 0x2) {
        if (!m_enemy->m_status->fn_8017B748()) {
            result = true;
        }
    } else if (flags & 0x4) {
        if (field_0x30 > (int)(fn_8040EA90(4) + 2)) {
            result = true;
        }
    }
    return result;
}

void EnemyCharaColliModule::fn_801A93B0(AttackCallbackParam &param) {
    param.field_0x54 = 5;
    m_enemy->m_status->fn_801A8020(&param);
}

void EnemyCharaColliModule::fn_801A93EC(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> attacker = param.field_0x0.lock()->m_owner.lock();
    param.field_0x34 = fn_8040CD74(&param.field_0x18, &attacker->m_position);

    if (m_enemy->m_status->fn_801A8494()) {
        boost::shared_ptr<CharInfo> other = param.field_0x8.lock()->m_owner.lock();
        if (other && other->field_0x5C == 1) {
            param.field_0x30 = 1;
        }
    }
}

void EnemyCharaColliModule::fn_801A9508(int selector) {
    if (m_collision) {
        m_collision->UnkSlot2(selector);
    }
}

void EnemyCharaColliModule::fn_801A9540(int selector) {
    if (m_collision) {
        m_collision->UnkSlot1(selector);
    }
}

void EnemyCharaColliModule::fn_801A9578(unsigned int flags) {
    if (m_collision) {
        m_collision->UnkSlot20(flags, -1);
    }
}

void EnemyCharaColliModule::fn_801A95B4(float size) {
    if (m_collision) {
        m_collision->SetSize(size, -2, 0.0f, 0.0f);
    }
}

void EnemyCharaColliModule::fn_801A95F8(unsigned char arg0, unsigned char arg1) {
    if (m_collision) {
        CharaColliBaseCharInfo *info = dynamic_cast<CharaColliBaseCharInfo *>(m_collision.get());

        if (info != 0) {
            boost::weak_ptr<CharaColliAttack> attackRef(fn_8005AFC0(info));
            boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());

            if (attack) {
                attack->field_0x54 = arg0;
                attack->field_0x55 = arg1;
            }
        }
    }
}

void EnemyCharaColliModule::fn_801A96C4(unsigned int value) {
    if (m_collision) {
        CharaColliBaseCharInfo *info = dynamic_cast<CharaColliBaseCharInfo *>(m_collision.get());

        if (info != 0) {
            boost::weak_ptr<CharaColliAttack> attackRef(fn_8005AFC0(info));
            boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());

            if (attack) {
                attack->field_0x3C = value;
            }
        }
    }
}

void EnemyCharaColliModule::fn_801A9784(unsigned int value) {
    if (m_collision) {
        CharaColliBaseCharInfo *info = dynamic_cast<CharaColliBaseCharInfo *>(m_collision.get());

        if (info != 0) {
            boost::weak_ptr<CharaColliAttack> attackRef(fn_8005AFC0(info));
            boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());

            if (attack) {
                attack->field_0x38 = value;
            }
        }
    }
}

void EnemyCharaColliModule::fn_801A9844(bool arg0, bool arg1) {
    if (m_collision) {
        CharaColliBaseCharInfo *info = dynamic_cast<CharaColliBaseCharInfo *>(m_collision.get());

        if (info != 0) {
            boost::weak_ptr<CharaColliAttack> attackRef(fn_8005AFC0(info));
            boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());

            if (attack) {
                attack->field_0x54 = arg0;
                attack->field_0x55 = arg1;
            }
        }
    }
}

void EnemyCharaColliModule::fn_801A9910() {
    SonicteamUSA::System::CharaColli::CharaColliBase *collision = m_collision.get();
    if (collision) {
        SonicteamUSA::System::Collision::CollisionResultList *hits = &collision->hits;
        if (hits && hits->Size() > 0) {
            EnemyColliDetectArgs args;
            args.m_hits = hits;
            args.m_collision = collision;
            m_detectCallback.Call(args);
        }
    }
}

/* Not matching: the original loads arg5's 5 after the first virtual call, where this build loads
 * it before, and puts the sphere above its centre vector in the frame, where this build puts it
 * below (13 of 326 words differ, same length). */
void EnemyCharaColliModule::fn_801A9C70() {
    boost::shared_ptr<CharaColliBase> collision;
    int arg5 = 5;
    if (m_enemy->m_movement->fn_8019B450()) {
        arg5 = 4;
    }

    int index = m_enemy->m_parameter->fn_8019B4B4();
    if (index >= 0) {
        void *data = fn_8019A890(m_enemy->field_0x24, index);
        if (data != 0) {
            collision = fn_800C7F7C(WorldSingleton::Instance(),
                                    boost::weak_ptr<CharInfo>(fn_8017D014(m_enemy)), data,
                                    m_enemy->m_display->fn_8017CC74()->m_control, arg5, 0);
        }
    }

    if (!collision) {
        Fn8040Vector3 center(0.0f, 0.0f, 0.0f);
        UnkSphere_80035CEC sphere(center, *m_enemy->m_parameter->fn_8019B48C());
        UnkRangeDesc_80037668 ranges[2] = {};
        ranges[0].shape.data = &sphere;
        ranges[0].field_0xC = m_enemy->m_parameter->fn_80192B58();

        if (m_enemy->m_display->fn_8017CC74() != 0) {
            collision = fn_800C7F7C(WorldSingleton::Instance(),
                                    boost::weak_ptr<CharInfo>(fn_8017D014(m_enemy)), ranges,
                                    m_enemy->m_display->fn_8017CC74()->m_control, arg5, 0);
        } else {
            collision = fn_800C7DEC(WorldSingleton::Instance(),
                                    boost::weak_ptr<CharInfo>(fn_8017D014(m_enemy)), 0, arg5, 0,
                                    &lbl_805E07A0, *m_enemy->m_parameter->fn_8019B48C());
        }
    }

    if (collision) {
        collision->SetField0x2C(1);
        m_collision = collision;

        boost::weak_ptr<CharaColliAttack> attackRef =
            fn_800C4374(WorldSingleton::Instance(), collision);
        if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
            attack->field_0x34 = 1.0f;
            attack->field_0x38 = 1;
            attack->field_0x3C = 1;
            attack->field_0x40 = 1;
            attack->field_0x54 = 1;
            attack->field_0x55 = 1;
            attack->field_0x10 =
                AttackCallback(boost::bind(&EnemyCharaColliModule::fn_801A93EC, this, _1));
            attack->field_0x1C =
                AttackCallback(boost::bind(&EnemyCharaColliModule::fn_801A93B0, this, _1));
        }
    }
}

void EnemyCharaColliModule::fn_801AA344() {
    if (m_collision) {
        fn_800C78B0(WorldSingleton::Instance(), &m_collision);
    }
}

EnemyCharaColliModule::~EnemyCharaColliModule() {
    fn_801AA344();
}

EnemyCharaColliModule::EnemyCharaColliModule() : m_enemy(0) {}
