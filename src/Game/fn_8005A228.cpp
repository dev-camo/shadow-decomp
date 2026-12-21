#include "Game/BulletBase.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/Singleton.h"
#include "Game/UnkAttackList_8005A8C0.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkResult_80051B58.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8005AE20.h"
#include "Game/fn_8040_vector_types.h"

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

/* Matching workaround: UnkAttackList_8005A8C0::~UnkAttackList_8005A8C0, Clear,
 * CharaColliAttack::CharaColliAttack, HasHit, and fn_8005AFC0 are WEAK symbols emitted at
 * first-use order in Game/fn_8005A228.o (USA (GUPE8P) 0x8005A610, 0x8005A790, 0x8005A840,
 * 0x8005AEAC, 0x8005AFC0) and are called out-of-line from later translation units
 * (WeaponStickBase, VehicleResource, DiablonPartsBeam, fn_800C3ED4, PlayerAttack,
 * EnemyStatusCommon, TVehicleCarMove). Moving the class methods into their shared headers shifts
 * anonymous @N literals across ~371 includers (same constraint as CharaColliAttackInline.h), while
 * omitting inline here emits them as GLOBAL symbols at the start of .text instead of WEAK at
 * first-use order. Matching builds mark them inline here; builds without SHADOW_MATCHING emit
 * standard external definitions for cross-TU callers. Revisit if the original header split is
 * recovered. */
#ifdef SHADOW_MATCHING
#define FN_8005A228_WEAK inline
#else
#define FN_8005A228_WEAK
#endif

FN_8005A228_WEAK UnkAttackList_8005A8C0::~UnkAttackList_8005A8C0() {
    Clear();
    if (!field_0x8->m_allocated) {
        field_0x0->Free(field_0x8);
    } else {
        delete field_0x8;
    }
}

FN_8005A228_WEAK void UnkAttackList_8005A8C0::Clear() {
    UnkAttackListNode_800535A4 *node = field_0x8;
    while (node != field_0xC) {
        UnkAttackListNode_800535A4 *next = node->m_next;
        if (!node->m_allocated) {
            field_0x0->Free(node);
        } else {
            delete node;
        }
        node = next;
    }
    field_0xC->m_prev = 0;
    field_0x8 = field_0xC;
    field_0x4 = 0;
}

FN_8005A228_WEAK CharaColliAttack::CharaColliAttack()
    : field_0x34(0.0f), field_0x38(3), field_0x3C(0), field_0x40(0), field_0x54(0), field_0x55(0) {}

FN_8005A228_WEAK bool CharaColliAttack::HasHit(boost::weak_ptr<CharaColliAttack> attack) {
    if (attack.expired()) {
        return true;
    }
    for (UnkAttackListIterator_80054D4C it(field_0x44.Begin()); it != field_0x44.End(); it++) {
        if (!(*it).expired() && (*it).lock().get() == attack.lock().get()) {
            return true;
        }
    }
    return false;
}

extern "C" FN_8005A228_WEAK boost::weak_ptr<CharaColliAttack>
fn_8005AFC0(CharaColliBaseCharInfo *colli) {
    return boost::weak_ptr<CharaColliAttack>(colli->field_0x38);
}

/* Unchecked contract: record->context is passed as an int * pointing to the owner id to ignore
 * (or -1 to accept all owners). */
extern "C" bool fn_8005B5A0(const UnkProbeFilterRecord *record) {
    int *ownerId = static_cast<int *>(record->context);
    if ((record->flags & 0xC0018) != 0) {
        return false;
    }
    if (record->target != 0) {
        CharaColliBaseCharInfo *info = dynamic_cast<CharaColliBaseCharInfo *>(record->target);
        if (info != 0) {
            boost::shared_ptr<CharInfo> charInfo = fn_800586EC(info).lock();
            if (charInfo.get() != 0) {
                int id = *ownerId;
                if (id != -1 && id == charInfo->field_0x54) {
                    return false;
                }
            }
        }
    }
    return true;
}

extern "C" UnkResult_80051B58 fn_8005B490(const UnkParams_80051D10 &params, int arg0) {
    if (params.m_owner.expired()) {
        return UnkResult_80051B58(false);
    }

    boost::shared_ptr<CharInfo> owner = params.m_owner.lock();
    Fn8040Vector3 dir = fn_8040CEE8(params.field_0x1C);
    float dist = fn_8040CF90(params.field_0x10 - owner->m_position, dir);
    Fn8040Vector3 start = params.field_0x10 - dir * dist;
    return fn_8005B2F0(arg0, &start, &params.field_0x10, params.m_owner.lock()->field_0x54);
}

extern "C" UnkResult_80051B58 fn_8005B2F0(int arg0, const Fn8040Vector3 *start,
                                          const Fn8040Vector3 *end, int ownerId) {
    UnkSegment_80020A20 segment(*start, *end);
    /* The original emits both stores (USA (GUPE8P) 0x8005B334); MWCC keeps the first store because
     * &context is passed to fn_80021FE4. */
    int context = -1;
    context = ownerId;
    CollisionResultList *hits =
        fn_80021FE4(ProbeWorldSingleton::Instance(), &segment, 3, arg0, fn_8005B5A0, &context);
    if (hits != 0) {
        UnkResult_80051B58 result(false);
        for (UnkProbeIterator_80027374 it(hits->fn_8001EE04()); it != hits->fn_8001EDEC();
             fn_80027374(&it, 0)) {
            CollisionResult *node = *it;
            UnkProbeHit_8001E9BC *hit = node->GetHit();
            result.field_0x0 = *fn_8001E9BC(hit);
            result.field_0xC = *fn_800266D4(hit);
            result.field_0x18 = *end - *start;
            result.field_0x2C = fn_80026588(node) & 0x0FFFFFFF;
            result.field_0x30 = fn_80026588(node) >> 28;
            if (fn_800C3ED4(WorldSingleton::Instance(), node)) {
                result.field_0x34 = 1;
                result.field_0x35 = 0;
            } else {
                result.field_0x34 = 1;
                result.field_0x35 = 1;
            }
            /* Both branches set field_0x34 = 1, so the loop always breaks on the first hit
             * (matches USA (GUPE8P) 0x8005B3F8..0x8005B418). */
            if (result.field_0x34 != 0) {
                break;
            }
        }
        delete hits;
        return result;
    }
    return UnkResult_80051B58(false);
}

extern "C" UnkResult_80051B58 fn_8005B1F8(const UnkParams_80051D10 &params, int arg0,
                                          const boost::shared_ptr<CharaColliAttack> &attack) {
    if (params.m_owner.expired()) {
        return UnkResult_80051B58(false);
    }

    boost::shared_ptr<CharInfo> owner = params.m_owner.lock();
    Fn8040Vector3 dir = fn_8040CEE8(params.field_0x1C);
    float dist = fn_8040CF90(params.field_0x10 - owner->m_position, dir);
    Fn8040Vector3 start = params.field_0x10 - dir * dist;
    return fn_8005AFE4(arg0, &start, &params.field_0x10, attack);
}

extern "C" UnkResult_80051B58 fn_8005AFE4(int arg0, const Fn8040Vector3 *start,
                                          const Fn8040Vector3 *end,
                                          const boost::shared_ptr<CharaColliAttack> &attack) {
    UnkSegment_80020A20 segment(*start, *end);
    int context = -1;
    if (attack.get() != 0 && !attack->m_owner.expired()) {
        context = attack->m_owner.lock()->field_0x54;
    }
    CollisionResultList *hits =
        fn_80021FE4(ProbeWorldSingleton::Instance(), &segment, 3, arg0, fn_8005B5A0, &context);
    if (hits != 0) {
        UnkResult_80051B58 result(false);
        for (UnkProbeIterator_80027374 it(hits->fn_8001EE04()); it != hits->fn_8001EDEC();
             fn_80027374(&it, 0)) {
            CollisionResult *node = *it;
            UnkProbeHit_8001E9BC *hit = node->GetHit();
            result.field_0x0 = *fn_8001E9BC(hit);
            result.field_0xC = *fn_800266D4(hit);
            result.field_0x18 = *end - *start;
            result.field_0x2C = fn_80026588(node) & 0x0FFFFFFF;
            result.field_0x30 = fn_80026588(node) >> 28;
            UnkWorld_80021B08 *world = WorldSingleton::Instance();
            if (attack.get() != 0 && fn_800C3ED4(world, node)) {
                fn_800C40C4(world, boost::weak_ptr<CharaColliAttack>(attack), node, &result);
                result.field_0x35 = 0;
            } else {
                result.field_0x34 = 1;
                result.field_0x35 = 1;
            }
            /* Continue if the callback leaves the hit flag clear. */
            if (result.field_0x34 != 0) {
                break;
            }
        }
        delete hits;
        return result;
    }
    return UnkResult_80051B58(false);
}

extern "C" UnkResult_80051B58 fn_8005A9D0(int arg0, const Fn8040Vector3 *start,
                                          const Fn8040Vector3 *end,
                                          const boost::shared_ptr<CharaColliAttack> &attack,
                                          bool stopAtHit) {
    UnkSegment_80020A20 segment(*start, *end);
    int context = -1;
    if (attack.get() != 0 && !attack->m_owner.expired()) {
        context = attack->m_owner.lock()->field_0x54;
    }
    UnkWorld_80020D40 *probeWorld = ProbeWorldSingleton::Instance();
    UnkWorld_80021B08 *colliWorld = WorldSingleton::Instance();
    CollisionResultList *hits = fn_80021FE4(probeWorld, &segment, 3, arg0, fn_8005B5A0, &context);
    if (hits != 0) {
        UnkResult_80051B58 result(false);
        for (UnkProbeIterator_80027374 it(hits->fn_8001EE04()); it != hits->fn_8001EDEC();
             fn_80027374(&it, 0)) {
            CollisionResult *node = *it;
            UnkProbeHit_8001E9BC *hit = node->GetHit();
            boost::shared_ptr<CharInfo> hitCharInfo;
            result.field_0x35 = 1;
            boost::shared_ptr<CharaColliBase> colliBase = fn_800587A0(&node->target).lock();
            if (colliBase.get() != 0) {
                boost::shared_ptr<CharaColliBaseCharInfo> colliInfo =
                    boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(colliBase);
                boost::weak_ptr<CharaColliAttack> targetAttack = fn_8005AFC0(colliInfo.get());
                hitCharInfo = fn_800586EC(colliInfo.get()).lock();
                if (attack.get() != 0 && !targetAttack.expired() && attack->HasHit(targetAttack)) {
                    continue;
                }
                if (fn_800C3ED4(colliWorld, node)) {
                    result.field_0x35 = 0;
                }
            }
            result.field_0x34 = 0;
            result.field_0x0 = *fn_8001E9BC(hit);
            result.field_0xC = *fn_800266D4(hit);
            result.field_0x18 = *end - *start;
            result.field_0x2C = fn_80026588(node) & 0x0FFFFFFF;
            result.field_0x30 = fn_80026588(node) >> 28;
            result.field_0x24 = hitCharInfo;
            if (result.field_0x35 != 0) {
                result.field_0x34 = 1;
            } else if (attack.get() != 0) {
                fn_800C40C4(colliWorld, boost::weak_ptr<CharaColliAttack>(attack), node, &result);
                if (stopAtHit) {
                    result.field_0x34 = 1;
                }
            }
            if (result.field_0x34 != 0) {
                if (colliBase.get() != 0) {
                    SubtractVector(&result.field_0x0,
                                   fn_8040CEE8(result.field_0x18) * fn_8005AE20(0.01f));
                }
                break;
            }
        }
        delete hits;
        return result;
    }
    return UnkResult_80051B58(false);
}

extern "C" boost::shared_ptr<CharaColliAttack> fn_8005A300(int arg0,
                                                           boost::weak_ptr<CharInfo> owner,
                                                           AttackCallback callback0,
                                                           AttackCallback callback1, float arg4) {
    boost::shared_ptr<CharaColliAttack> attack =
        boost::shared_ptr<CharaColliAttack>(new CharaColliAttack());

    if (attack.get() != 0) {
        attack->fn_80054DD0(5, arg4, 0x40, callback0, callback1);
        attack->m_owner = owner;
    }

    return attack;
}

extern "C" Weapon::Bullet::BulletPosition fn_8005A228(const UnkParams_80051D10 &params,
                                                      float speed) {
    float proj = fn_8040CF90(params.field_0x28, fn_8040CEE8(params.field_0x1C));
    float bonus = 0.0f;
    if (proj > bonus) {
        bonus = proj;
    }
    return Weapon::Bullet::BulletPosition(
        params.field_0x10, fn_8040CEE8(params.field_0x1C) * (speed + bonus),
        UnkRotation3(fn_8040F760(fn_80016284(params.field_0x1C)), 0.0f));
}
