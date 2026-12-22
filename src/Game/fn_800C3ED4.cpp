/* The collision world (UnkWorld_80021B08): probe creation, attack dispatch to the probes' hits and
 * the world's constructor and destructor, with the inline copies the file emits. File name from
 * its first function; the original name is unknown. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/UnkWorld_80021B08.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliAttackInline.h"
#include "Game/CharaColliBody.h"
#include "Game/CharaColliGeneral.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharaColliBodyCharInfo.h"
#include "Game/CharaColliGeneralCharInfo.h"
#include "Game/UnkBox_8002DBC8.h"
#include "Game/UnkCapsule_80030A5C.h"
#include "Game/UnkCylinder_80034854.h"
#include "Game/UnkSphere_80035CEC.h"
#include "Game/UnkRangeDesc_80037668.h"
#include "Game/CharaColliGeneralBone.h"
#include "Game/CharInfo.h"
#include "Game/RangeBase.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkWorldEntry_800C7768.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::CharaColli::CharaColliBody;
using SonicteamUSA::System::CharaColli::CharaColliBodyCharInfo;
using SonicteamUSA::System::CharaColli::CharaColliGeneral;
using SonicteamUSA::System::CharaColli::CharaColliGeneralBone;
using SonicteamUSA::System::CharaColli::CharaColliGeneralCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;
namespace Range = SonicteamUSA::System::Range;

UnkWorld_80021B08::UnkWorld_80021B08() : field_0x4(1), field_0x8(1, 1, true) {
    field_0x0 = new UnkWorldEntry_800C7768[1];
    field_0x0->Clear();
}

/* The entries are not released (behaviour from the bytes: only the bit table is destroyed). */
UnkWorld_80021B08::~UnkWorld_80021B08() {}

void UnkWorld_80021B08::fn_800C8B80() {
    delete[] field_0x0;
    /* The original destroys the table in place through its virtual destructor. */
    field_0x8.~BitTable();
    field_0x0 = 0;
    field_0x4 = 0;
}

boost::shared_ptr<CharaColliBase> UnkWorld_80021B08::fn_800C86A8(const void *collision,
                                                                 const Vector3 &position,
                                                                 const UnkRotation3 &rotation,
                                                                 int order, int group, u16 arg6,
                                                                 boost::weak_ptr<CharInfo> owner) {
    /* A description list whose second entry has no shape data gives a single-body probe. Cast
     * inline rather than into a local pointer, which changes argument register order. */
    if (static_cast<const UnkRangeDesc_80037668 *>(collision)[1].shape.data == 0) {
        boost::shared_ptr<CharaColliBase> probe(
            new CharaColliBody(static_cast<const UnkRangeDesc_80037668 *>(collision), position,
                               rotation, order, group, arg6, owner));
        probe->UnkSlot19(probe);
        fn_800C4B8C(probe);
        return probe;
    } else {
        boost::shared_ptr<CharaColliBase> probe(
            new CharaColliGeneral(static_cast<const UnkRangeDesc_80037668 *>(collision), position,
                                  rotation, order, group, arg6, owner));
        probe->UnkSlot19(probe);
        fn_800C4B8C(probe);
        return probe;
    }
}

boost::shared_ptr<CharaColliBase> UnkWorld_80021B08::fn_800C81F4(boost::weak_ptr<CharInfo> owner,
                                                                 const void *collision, int group,
                                                                 u16 arg4) {
    /* A description list whose second entry has no shape data gives a single-body probe. Cast
     * inline rather than into a local pointer, which changes argument register order. */
    if (static_cast<const UnkRangeDesc_80037668 *>(collision)[1].shape.data == 0) {
        boost::shared_ptr<CharaColliBase> probe(new CharaColliBodyCharInfo(
            owner, static_cast<const UnkRangeDesc_80037668 *>(collision), group, arg4));
        probe->UnkSlot19(probe);
        fn_800C4B8C(probe);
        return probe;
    } else {
        boost::shared_ptr<CharaColliBase> probe(new CharaColliGeneralCharInfo(
            owner, static_cast<const UnkRangeDesc_80037668 *>(collision), group, arg4));
        probe->UnkSlot19(probe);
        fn_800C4B8C(probe);
        return probe;
    }
}

boost::shared_ptr<CharaColliBase> UnkWorld_80021B08::fn_800C7F7C(boost::weak_ptr<CharInfo> owner,
                                                                 const void *collision,
                                                                 _stMtnPlayWork *motion, int group,
                                                                 u16 arg5) {
    boost::shared_ptr<CharaColliBase> probe(new CharaColliGeneralBone(
        owner, static_cast<const UnkRangeDesc_80037668 *>(collision), motion, group, arg5));
    probe->UnkSlot19(probe);
    fn_800C4B8C(probe);
    return probe;
}

boost::shared_ptr<CharaColliBase>
UnkWorld_80021B08::fn_800C7EA8(const Vector3 &position, float radius, int flags, int group,
                               u16 arg4, boost::weak_ptr<CharInfo> owner, const Vector3 &center) {
    UnkSphere_80035CEC sphere(center, radius);
    UnkRangeDesc_80037668 descs[2] = {{{0, 0}, 0, 0}};
    descs[0].shape.data = &sphere;
    descs[0].field_0x8 = flags;
    descs[0].field_0xC = arg4;
    return WorldSingleton::Instance()->fn_800C86A8(descs, position, lbl_805E07B8, 0, group, arg4,
                                                   owner);
}

boost::shared_ptr<CharaColliBase> UnkWorld_80021B08::fn_800C7DEC(boost::weak_ptr<CharInfo> owner,
                                                                 float radius, int flags, int group,
                                                                 u16 arg5, const Vector3 &center) {
    UnkSphere_80035CEC sphere(center, radius);
    UnkRangeDesc_80037668 descs[2] = {{{0, 0}, 0, 0}};
    descs[0].shape.data = &sphere;
    descs[0].field_0x8 = flags;
    descs[0].field_0xC = arg5;
    return WorldSingleton::Instance()->fn_800C81F4(owner, descs, group, arg5);
}

boost::shared_ptr<CharaColliBase>
UnkWorld_80021B08::fn_800C7D04(const Vector3 &position, const Vector3 &halfExtents,
                               const UnkRotation3 &rotation, int order, int flags, int group,
                               u16 arg7, boost::weak_ptr<CharInfo> owner, const Vector3 &center,
                               const UnkRotation3 &shapeRotation, int shapeOrder) {
    UnkBox_8002DBC8 box(center, halfExtents, shapeRotation, shapeOrder);
    UnkRangeDesc_80037668 descs[2] = {{{1, 0}, 0, 0}};
    descs[0].shape.data = &box;
    descs[0].field_0x8 = flags;
    descs[0].field_0xC = arg7;
    return WorldSingleton::Instance()->fn_800C86A8(descs, position, rotation, order, group, arg7,
                                                   owner);
}

boost::shared_ptr<CharaColliBase>
UnkWorld_80021B08::fn_800C7C34(boost::weak_ptr<CharInfo> owner, const Vector3 &halfExtents,
                               int flags, int group, u16 arg5, const Vector3 &center,
                               const UnkRotation3 &shapeRotation, int shapeOrder) {
    UnkBox_8002DBC8 box(center, halfExtents, shapeRotation, shapeOrder);
    UnkRangeDesc_80037668 descs[2] = {{{1, 0}, 0, 0}};
    descs[0].shape.data = &box;
    descs[0].field_0x8 = flags;
    descs[0].field_0xC = arg5;
    return WorldSingleton::Instance()->fn_800C81F4(owner, descs, group, arg5);
}

boost::shared_ptr<CharaColliBase>
UnkWorld_80021B08::fn_800C7B4C(const Vector3 &position, const UnkRotation3 &rotation, int order,
                               int flags, int group, u16 arg6, boost::weak_ptr<CharInfo> owner,
                               const Vector3 &center, const UnkRotation3 &shapeRotation,
                               int shapeOrder, float halfLength, float radius) {
    UnkCylinder_80034854 cylinder(center, shapeRotation, shapeOrder, halfLength, radius);
    UnkRangeDesc_80037668 descs[2] = {{{3, 0}, 0, 0}};
    descs[0].shape.data = &cylinder;
    descs[0].field_0x8 = flags;
    descs[0].field_0xC = arg6;
    return WorldSingleton::Instance()->fn_800C86A8(descs, position, rotation, order, group, arg6,
                                                   owner);
}

boost::shared_ptr<CharaColliBase>
UnkWorld_80021B08::fn_800C7A84(boost::weak_ptr<CharInfo> owner, float halfLength, float radius,
                               int flags, int group, u16 arg6, const Vector3 &center,
                               const UnkRotation3 &shapeRotation, int shapeOrder) {
    UnkCylinder_80034854 cylinder(center, shapeRotation, shapeOrder, halfLength, radius);
    UnkRangeDesc_80037668 descs[2] = {{{3, 0}, 0, 0}};
    descs[0].shape.data = &cylinder;
    descs[0].field_0x8 = flags;
    descs[0].field_0xC = arg6;
    return WorldSingleton::Instance()->fn_800C81F4(owner, descs, group, arg6);
}

boost::shared_ptr<CharaColliBase>
UnkWorld_80021B08::fn_800C799C(const Vector3 &position, const UnkRotation3 &rotation, int order,
                               int flags, int group, u16 arg6, boost::weak_ptr<CharInfo> owner,
                               const Vector3 &center, const UnkRotation3 &shapeRotation,
                               int shapeOrder, float halfLength, float radius) {
    UnkCapsule_80030A5C capsule(center, shapeRotation, shapeOrder, halfLength, radius);
    UnkRangeDesc_80037668 descs[2] = {{{2, 0}, 0, 0}};
    descs[0].shape.data = &capsule;
    descs[0].field_0x8 = flags;
    descs[0].field_0xC = arg6;
    return WorldSingleton::Instance()->fn_800C86A8(descs, position, rotation, order, group, arg6,
                                                   owner);
}

boost::shared_ptr<CharaColliBase>
UnkWorld_80021B08::fn_800C78D4(boost::weak_ptr<CharInfo> owner, int flags, int group, u16 arg5,
                               const Vector3 &center, const UnkRotation3 &shapeRotation,
                               int shapeOrder, float halfLength, float radius) {
    UnkCapsule_80030A5C capsule(center, shapeRotation, shapeOrder, halfLength, radius);
    /* One capsule shape and the end of the list. */
    UnkRangeDesc_80037668 descs[2] = {{{2, 0}, 0, 0}};
    descs[0].shape.data = &capsule;
    descs[0].field_0x8 = flags;
    descs[0].field_0xC = arg5;
    return WorldSingleton::Instance()->fn_800C81F4(owner, descs, group, arg5);
}

void UnkWorld_80021B08::fn_800C78B0(boost::shared_ptr<CharaColliBase> *probe) {
    probe->reset();
}

void UnkWorld_80021B08::fn_800C76C0(u32 count) {
    if (field_0x4 != count) {
        field_0x4 = count;
        field_0x8 = SonicteamUSA::System::BitTable(count, count, false);
        if (field_0x0 != 0) {
            delete[] field_0x0;
        }
        field_0x0 = new UnkWorldEntry_800C7768[field_0x4];
    }
}

void UnkWorld_80021B08::fn_800C74F8(CollisionResultList *hits, CollisionResult *node) {
    UnkProbeIterator_80027374 it = hits->fn_8001EE04();
    UnkProbeIterator_80027374 next;
    boost::shared_ptr<CharaColliBase> object = node->GetTarget().lock();
    if (!object) {
        return;
    }
    for (; it != hits->fn_8001EDEC(); it = next) {
        next = it;
        next++;
        boost::shared_ptr<CharaColliBase> target = it.node->GetTarget().lock();
        if (!target) {
            hits->fn_80026AAC(it);
            continue;
        }
        if (target.get() > object.get()) {
            hits->fn_80026B20(it, node);
            return;
        } else if (target.get() == object.get()) {
            hits->fn_80026B20(it, node);
            hits->fn_80026AAC(it);
            return;
        }
    }
    hits->fn_80026B64(node);
}

void UnkWorld_80021B08::fn_800C73F0(CollisionResultList *hits, CharaColliBase *probe) {
    UnkProbeIterator_80027374 it = hits->fn_8001EE04();
    UnkProbeIterator_80027374 next;
    for (; it != hits->fn_8001EDEC(); it = next) {
        next = it;
        next++;
        boost::shared_ptr<CharaColliBase> target = it.node->GetTarget().lock();
        if (!target) {
            hits->fn_80026AAC(it);
            continue;
        }
        if (target.get() == probe) {
            hits->fn_80026AAC(it);
            return;
        }
    }
}

/* Tests every pair of active probes whose groups collide, once per frame (behaviour inferred), and
 * keeps both probes' result lists and the attack callbacks up to date. */
void UnkWorld_80021B08::fn_800C6C80() {
    UnkWorldEntryIterator_800C4658 it;
    UnkWorldEntryIterator_800C4658 other;
    UnkWorldEntryIterator_800C4658 next;
    UnkWorldEntryIterator_800C4658 otherNext;
    UnkProbeIterator_80027374 hit;
    UnkProbeIterator_80027374 hitNext;

    for (int i = 0; i < field_0x4; i++) {
        int j;
        if (field_0x0[i].field_0x4 == 0) {
            continue;
        }
        for (it = field_0x0[i].Begin(); it != field_0x0[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            bool updated = false;
            if (target.expired()) {
                next = it;
                next++;
                field_0x0[i].Erase(it);
                it = next;
                continue;
            }
            CharaColliBase *probe = target.lock().get();
            it++;
            if (!probe->field_0x2A && !probe->field_0x2B) {
                continue;
            }

            CollisionResultList *hits = probe->GetHits();
            hit = hits->fn_8001EE04();
            /* Pair the probe with the probes after it in its own group, then with the probes of
             * the later groups that its group collides with. */
            j = i;
            if (it == field_0x0[i].End()) {
                j = i + 1;
            }
            for (; j < field_0x4; j++) {
                if (field_0x0[j].field_0x4 == 0 || !field_0x8.fn_80039CA0(j, i)) {
                    continue;
                }
                if (j == i) {
                    other = it;
                } else {
                    other = field_0x0[j].Begin();
                }
                while (other != field_0x0[j].End()) {
                    boost::weak_ptr<CharaColliBase> otherTarget(*other);
                    if (otherTarget.expired()) {
                        otherNext = other;
                        otherNext++;
                        field_0x0[j].Erase(other);
                        other = otherNext;
                        continue;
                    }
                    CharaColliBase *otherProbe = otherTarget.lock().get();
                    other++;
                    if (!otherProbe->field_0x2A && !otherProbe->field_0x2B) {
                        continue;
                    }
                    if (!updated) {
                        probe->UnkSlot29();
                        updated = true;
                    }
                    otherProbe->UnkSlot29();

                    /* Find the result the probe already holds for the other probe, dropping
                     * results whose probe no longer exists. */
                    bool held = false;
                    for (hit = hits->fn_8001EE04(); hit != hits->fn_8001EDEC(); hit = hitNext) {
                        hitNext = hit;
                        hitNext++;
                        CollisionResult *node = *hit;
                        boost::shared_ptr<CharaColliBase> holder = node->GetTarget().lock();
                        if (!holder) {
                            hits->fn_80026AAC(hit);
                            continue;
                        }
                        if (holder.get() == otherProbe) {
                            held = true;
                            if (!probe->field_0x29 && !otherProbe->field_0x29 &&
                                probe->field_0x2A && otherProbe->field_0x2A) {
                                fn_800C6664(probe, otherProbe, node, 0, 0);
                            }
                            break;
                        }
                    }

                    CollisionResultList *otherHits = otherProbe->GetHits();
                    if ((!probe->field_0x2A && probe->field_0x2B) ||
                        (!otherProbe->field_0x2A && otherProbe->field_0x2B)) {
                        if (held) {
                            hits->fn_80026AAC(hit);
                            fn_800C73F0(otherHits, probe);
                        }
                        continue;
                    }
                    if (!probe->field_0x29 && !otherProbe->field_0x29) {
                        continue;
                    }

                    if (!DoSpheresOverlap(probe, otherProbe)) {
                        if (held) {
                            hits->fn_80026AAC(hit);
                            fn_800C73F0(otherHits, probe);
                        }
                        continue;
                    }

                    Range::RangeBase *range = 0;
                    Range::RangeBase *otherRange = 0;
                    UnkProbeHit_8001E9BC *probeHit = 0;
                    UnkProbeHit_8001E9BC *otherHit = 0;
                    if (probe->UnkSlot30(otherProbe, &range, &otherRange, &probeHit, &otherHit)) {
                        CollisionResult *node =
                            new CollisionResult(otherTarget, otherRange, probeHit, range);
                        CollisionResult *otherNode =
                            new CollisionResult(target, range, otherHit, otherRange);
                        if (held) {
                            hits->fn_80026B20(hit, node);
                            hits->fn_80026AAC(hit);
                        } else {
                            fn_800C74F8(hits, node);
                        }
                        fn_800C74F8(otherHits, otherNode);
                        fn_800C6664(probe, otherProbe, node, otherNode, 0);
                    } else if (held) {
                        hits->fn_80026AAC(hit);
                        fn_800C73F0(otherHits, probe);
                    }
                }
            }
            probe->field_0x29 = 0;
            probe->field_0x2B = probe->field_0x2A;
        }
    }
}

Vector3 UnkWorld_80021B08::fn_800C6BF8(const CollisionResult *node) {
    if (node == 0) {
        return lbl_805E07A0;
    }
    if (node->GetHit() != 0) {
        return node->GetHit()->GetPoint();
    }
    if (node->field_0xC != 0) {
        return node->field_0xC->field_0x4;
    }
    return lbl_805E07A0;
}

Vector3 UnkWorld_80021B08::fn_800C6B84(const CollisionResult *node) {
    if (node == 0) {
        return lbl_805E07A0;
    }
    if (node->GetHit() != 0) {
        return node->GetHit()->GetNormal();
    }
    return Vector3(0.0f, 1.0f, 0.0f);
}

CollisionResult *UnkWorld_80021B08::fn_800C6AA0(CharaColliBase *probe, CharaColliBase *other) {
    CollisionResultList &hits = probe->hits;
    UnkProbeIterator_80027374 it;
    it = hits.fn_8001EE04();
    for (; it != hits.fn_8001EDEC(); it++) {
        boost::shared_ptr<CharaColliBase> target(it.node->GetTarget());
        if (!target) {
            continue;
        }
        if (target.get() == other) {
            return it.node;
        }
    }
    return 0;
}

void UnkWorld_80021B08::fn_800C6664(CharaColliBase *probe, CharaColliBase *target,
                                    CollisionResult *node, CollisionResult *reverse,
                                    void *payload) {
    if (lbl_8057D6A0.field_0xA8.field_0x20) {
        return;
    }
    /* As in fn_800C6220, both probes must be CharaColliBaseCharInfo objects: GetAttack reads 0x38
     * of each cast result before the null tests below. */
    CharaColliBaseCharInfo *probeColli = dynamic_cast<CharaColliBaseCharInfo *>(probe);
    CharaColliBaseCharInfo *targetColli = dynamic_cast<CharaColliBaseCharInfo *>(target);
    if (probeColli->GetAttack().expired() || targetColli->GetAttack().expired()) {
        return;
    }

    boost::shared_ptr<CharaColliAttack> probeAttack = probeColli->GetAttack().lock();
    CharaColliAttack *attacker = probeAttack.get();
    boost::shared_ptr<CharaColliAttack> targetAttack = targetColli->GetAttack().lock();
    CharaColliAttack *defender = targetAttack.get();
    if (probeColli != 0 && attacker != 0 && targetColli != 0 && defender != 0) {
        AttackCallbackParam param;
        /* The probe's attack object hits the target's. */
        if (attacker->field_0x54 && defender->field_0x55 &&
            !attacker->HasHit(targetColli->GetAttack()) && !attacker->field_0x10.IsEmpty() &&
            !defender->field_0x1C.IsEmpty() && attacker->field_0x38 > defender->field_0x3C) {
            param.field_0x50 = attacker->field_0x34;
            param.field_0x0 = probeAttack;
            param.field_0x8 = targetAttack;
            param.field_0x10 = node->field_0x8;
            /* fn_800C6AA0 returns 0 when target's hit list has no result for probe, and
             * reverse->field_0x8 is read unchecked: target's list must hold that result. */
            if (reverse == 0) {
                reverse = fn_800C6AA0(target, probe);
            }
            param.field_0x14 = reverse->field_0x8;
            param.field_0x18 = fn_800C6BF8(node);
            param.field_0x24 = fn_800C6B84(node);
            param.field_0x30 = 0;
            param.field_0x58 = payload;
            attacker->field_0x10.Invoke(param);
            if (!param.field_0x30) {
                defender->field_0x1C.Invoke(param);
            }
            if (!param.field_0x30) {
                attacker->field_0x28.Invoke(param);
            }
        }
        /* The target's attack object hits the probe's, seen from the target's result. */
        if (attacker->field_0x55 && defender->field_0x54 &&
            !defender->HasHit(probeColli->GetAttack()) && !defender->field_0x10.IsEmpty() &&
            !attacker->field_0x1C.IsEmpty() && attacker->field_0x3C < defender->field_0x38) {
            param.field_0x50 = defender->field_0x34;
            param.field_0x0 = targetAttack;
            param.field_0x8 = probeAttack;
            param.field_0x10 = node->field_0x8;
            /* Same requirement as above: target's hit list must hold a result for probe. */
            if (reverse == 0) {
                reverse = fn_800C6AA0(target, probe);
            }
            param.field_0x14 = reverse->field_0x8;
            param.field_0x18 = fn_800C6BF8(reverse);
            param.field_0x24 = fn_800C6B84(reverse);
            param.field_0x30 = 0;
            param.field_0x58 = payload;
            defender->field_0x10.Invoke(param);
            if (!param.field_0x30) {
                attacker->field_0x1C.Invoke(param);
            }
            if (!param.field_0x30) {
                defender->field_0x28.Invoke(param);
            }
        }
    }
}

void UnkWorld_80021B08::fn_800C6220(boost::weak_ptr<CharaColliAttack> attack,
                                    CharaColliBase *target, CollisionResult *node, void *payload) {
    if (lbl_8057D6A0.field_0xA8.field_0x20) {
        return;
    }
    if (attack.expired()) {
        return;
    }
    CharaColliAttack *attacker = attack.lock().get();
    if (attacker == 0) {
        return;
    }

    /* GetAttack reads the attack pointer at 0x38 of colli before the null test below, so target
     * must be a CharaColliBaseCharInfo; the test does not protect that read. The five probe
     * classes this file creates all derive from it, and any probe added to the world elsewhere
     * must as well. */
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(target);
    boost::shared_ptr<CharaColliAttack> defending = colli->GetAttack().lock();
    CharaColliAttack *defender = defending.get();
    if (colli != 0 && defender != 0) {
        AttackCallbackParam param;
        /* The attacker hits the target's attack object. */
        if (attacker->field_0x54 && defender->field_0x55 && !attacker->HasHit(colli->GetAttack()) &&
            !attacker->field_0x10.IsEmpty() && !defender->field_0x1C.IsEmpty() &&
            attacker->field_0x38 > defender->field_0x3C) {
            param.field_0x50 = attacker->field_0x34;
            param.field_0x0 = attack;
            param.field_0x8 = defending;
            param.field_0x14 = node->field_0xC;
            param.field_0x18 = fn_800C6BF8(node);
            param.field_0x24 = fn_800C6B84(node);
            param.field_0x30 = 0;
            param.field_0x58 = payload;
            attacker->field_0x10.Invoke(param);
            if (!param.field_0x30) {
                defender->field_0x1C.Invoke(param);
            }
            if (!param.field_0x30) {
                attacker->field_0x28.Invoke(param);
            }
        }
        /* The target's attack object hits the attacker. The point and normal are not refreshed. */
        if (attacker->field_0x55 && defender->field_0x54 && !defender->HasHit(attack) &&
            !defender->field_0x10.IsEmpty() && !attacker->field_0x1C.IsEmpty() &&
            attacker->field_0x3C < defender->field_0x38) {
            param.field_0x50 = defender->field_0x34;
            param.field_0x0 = defending;
            param.field_0x8 = attack;
            param.field_0x10 = node->field_0xC;
            param.field_0x30 = 0;
            param.field_0x58 = payload;
            defender->field_0x10.Invoke(param);
            if (!param.field_0x30) {
                attacker->field_0x1C.Invoke(param);
            }
            if (!param.field_0x30) {
                defender->field_0x28.Invoke(param);
            }
        }
    }
}

bool UnkWorld_80021B08::fn_800C6174(const Line *segment, boost::weak_ptr<CharaColliBase> probe,
                                    UnkProbeHitPart_8001E9E8 *info) {
    CharaColliBase *object;
    if (probe.expired() || (object = probe.lock().get()) == 0) {
        return false;
    }
    object->UnkSlot29();
    return object->UnkSlot22(segment, info, 0, 0) != 0;
}

CollisionResultList *UnkWorld_80021B08::fn_800C5D74(const Line *segment, u32 group, bool withHit,
                                                    CollisionResultList *hits,
                                                    UnkProbePredicate predicate,
                                                    std::intptr_t context,
                                                    boost::weak_ptr<CharaColliAttack> attack) {
    for (int i = 0; i < field_0x4; i++) {
        if (field_0x0[i].field_0x4 == 0 || !field_0x8.fn_80039CA0(group, i)) {
            continue;
        }
        UnkWorldEntryIterator_800C4658 it;
        UnkWorldEntryIterator_800C4658 next;
        for (it = field_0x0[i].Begin(); it != field_0x0[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                field_0x0[i].Erase(it);
                it = next;
                continue;
            }
            CharaColliBase *probe = target.lock().get();
            it++;
            if (!probe->field_0x2A) {
                continue;
            }
            if (withHit) {
                UnkProbeHitPart_8001E9E8 info;
                Range::RangeBase *range = probe->UnkSlot22(segment, &info, predicate, context);
                if (range != 0) {
                    UnkProbeHit_8001E9BC *hit = new UnkProbeHit_8001E9BC(range, info);
                    CollisionResult *node = new CollisionResult(target, range, hit, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            fn_800C6220(attack, probe, node, 0);
                        }
                    }
                    hits->fn_80026D8C(node);
                }
            } else {
                Range::RangeBase *range = probe->UnkSlot22(segment, 0, 0, 0);
                if (range != 0) {
                    CollisionResult *node = new CollisionResult(target, range, 0, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            fn_800C6220(attack, probe, node, 0);
                        }
                    }
                    hits->fn_80026BB4(node);
                }
            }
        }
    }
    return hits;
}

CollisionResult *UnkWorld_80021B08::fn_800C5938(const Line *segment, u32 group, bool withHit,
                                                UnkProbePredicate predicate, std::intptr_t context,
                                                boost::weak_ptr<CharaColliAttack> attack) {
    CollisionResult *result = 0;
    boost::shared_ptr<CharaColliBase> nearest;
    int i;
    Range::RangeBase *nearestRange = 0;
    UnkProbeHitPart_8001E9E8 nearestInfo;
    /* Each hit shortens the segment to its point, so that later tests find only nearer hits. */
    Line ray(*segment);

    for (i = 0; i < field_0x4; i++) {
        if (field_0x0[i].field_0x4 == 0 || !field_0x8.fn_80039CA0(group, i)) {
            continue;
        }
        UnkWorldEntryIterator_800C4658 it;
        UnkWorldEntryIterator_800C4658 next;
        for (it = field_0x0[i].Begin(); it != field_0x0[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                field_0x0[i].Erase(it);
                it = next;
                continue;
            }
            CharaColliBase *probe = target.lock().get();
            it++;
            if (!probe->field_0x2A) {
                continue;
            }
            if (withHit) {
                UnkProbeHitPart_8001E9E8 info;
                Range::RangeBase *range = probe->UnkSlot22(&ray, &info, predicate, context);
                if (range != 0) {
                    nearestRange = range;
                    nearest = target.lock();
                    nearestInfo = info;
                    ray.end = info.m_point;
                    /* A hit at the start: nothing nearer can follow in this group. */
                    if (ray.start == ray.end) {
                        break;
                    }
                }
            } else {
                Range::RangeBase *range = probe->UnkSlot22(&ray, 0, 0, 0);
                if (range != 0) {
                    nearestRange = range;
                    nearest = target.lock();
                }
            }
        }
    }

    if (nearestRange != 0) {
        if (withHit) {
            UnkProbeHit_8001E9BC *hit = new UnkProbeHit_8001E9BC(nearestRange, nearestInfo);
            result = new CollisionResult(nearest, nearestRange, hit, 0);
        } else {
            result = new CollisionResult(nearest, nearestRange, 0, 0);
        }
        if (!attack.expired()) {
            CharaColliAttack *attacker = attack.lock().get();
            if (attacker != 0) {
                fn_800C6220(attack, nearest.get(), result, 0);
            }
        }
    }
    return result;
}

bool UnkWorld_80021B08::fn_800C5878(const UnkSphere_80021C04 *sphere,
                                    boost::weak_ptr<CharaColliBase> probe,
                                    UnkProbeHitPart_8001E9E8 *info) {
    CharaColliBase *object;
    if (probe.expired() || (object = probe.lock().get()) == 0) {
        return false;
    }
    if (!object->field_0x2A) {
        return false;
    }
    object->UnkSlot29();
    return object->UnkSlot24(sphere, info, 0, 0) != 0;
}

CollisionResultList *UnkWorld_80021B08::fn_800C5478(const UnkSphere_80021C04 *sphere, u32 group,
                                                    bool withHit, CollisionResultList *hits,
                                                    UnkProbePredicate predicate,
                                                    std::intptr_t context,
                                                    boost::weak_ptr<CharaColliAttack> attack) {
    for (int i = 0; i < field_0x4; i++) {
        if (field_0x0[i].field_0x4 == 0 || !field_0x8.fn_80039CA0(group, i)) {
            continue;
        }
        UnkWorldEntryIterator_800C4658 it;
        UnkWorldEntryIterator_800C4658 next;
        for (it = field_0x0[i].Begin(); it != field_0x0[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                field_0x0[i].Erase(it);
                it = next;
                continue;
            }
            CharaColliBase *probe = target.lock().get();
            it++;
            if (!probe->field_0x2A) {
                continue;
            }
            if (withHit) {
                UnkProbeHitPart_8001E9E8 info;
                Range::RangeBase *range = probe->UnkSlot24(sphere, &info, predicate, context);
                if (range != 0) {
                    UnkProbeHit_8001E9BC *hit = new UnkProbeHit_8001E9BC(range, info);
                    CollisionResult *node = new CollisionResult(target, range, hit, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            fn_800C6220(attack, probe, node, 0);
                        }
                    }
                    hits->fn_80026D8C(node);
                }
            } else {
                Range::RangeBase *range = probe->UnkSlot24(sphere, 0, 0, 0);
                if (range != 0) {
                    CollisionResult *node = new CollisionResult(target, range, 0, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            fn_800C6220(attack, probe, node, 0);
                        }
                    }
                    hits->fn_80026BB4(node);
                }
            }
        }
    }
    return hits;
}

CollisionResultList *
UnkWorld_80021B08::fn_800C4DE0(const UnkSphere_80021C04 *sphere, Vector3 *motion, u32 group,
                               bool withHit, CollisionResultList *hits, UnkProbePredicate predicate,
                               std::intptr_t context, boost::weak_ptr<CharaColliAttack> attack,
                               CollisionResultList *previous) {
    /* Once the sphere does not move, the probes are tested in place and only one result list is
     * kept. A first result that already holds a type 1 hit starts that mode. */
    bool stationary = false;
    if (hits != 0 && withHit) {
        UnkProbeIterator_80027374 first(hits->fn_8001EE04());
        UnkProbeHit_8001E9BC *firstHit = (*first)->GetHit();
        if (firstHit != 0 && firstHit->fn_80099080() == 1) {
            stationary = true;
        }
    }

    for (int i = 0; i < field_0x4; i++) {
        if (field_0x0[i].field_0x4 == 0 || !field_0x8.fn_80039CA0(group, i)) {
            continue;
        }
        UnkWorldEntryIterator_800C4658 it;
        UnkWorldEntryIterator_800C4658 next;
        for (it = field_0x0[i].Begin(); it != field_0x0[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                field_0x0[i].Erase(it);
                it = next;
                continue;
            }
            CharaColliBase *probe = target.lock().get();
            it++;
            if (!probe->field_0x2A) {
                continue;
            }

            /* Skip the probes that the previous results already hold. */
            if (previous != 0) {
                bool found = false;
                UnkProbeIterator_80027374 hit;
                hit = previous->fn_8001EE04();
                for (; hit != previous->fn_8001EDEC(); hit++) {
                    if (hit.node->GetTarget().expired()) {
                        continue;
                    }
                    boost::shared_ptr<CharaColliBase> held(hit.node->GetTarget());
                    if (held.get() == probe) {
                        found = true;
                        break;
                    }
                }
                if (found) {
                    continue;
                }
            }

            if (withHit) {
                UnkProbeHitPart_8001E9E8 info;
                Range::RangeBase *range;
                if (stationary) {
                    range = probe->UnkSlot24(sphere, &info, predicate, context);
                } else {
                    range = probe->UnkSlot25(sphere, motion, &info, predicate, context);
                }
                if (range != 0) {
                    if (!stationary && motion->LengthSquared() == 0.0f) {
                        stationary = true;
                        if (hits != 0) {
                            delete hits;
                            hits = 0;
                        }
                    }
                    UnkProbeHit_8001E9BC *hit =
                        new UnkProbeHit_8001E9BC(range, info, motion->LengthSquared());
                    CollisionResult *node = new CollisionResult(target, range, hit, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            fn_800C6220(attack, probe, node, 0);
                        }
                    }
                    hits->fn_80026BF4(node);
                }
            } else {
                Range::RangeBase *range;
                if (stationary) {
                    range = probe->UnkSlot24(sphere, 0, 0, 0);
                } else {
                    range = probe->UnkSlot25(sphere, motion, 0, 0, 0);
                }
                if (range != 0) {
                    if (!stationary && motion->LengthSquared() == 0.0f) {
                        stationary = true;
                        if (hits != 0) {
                            delete hits;
                            hits = 0;
                        }
                    }
                    CollisionResult *node = new CollisionResult(target, range, 0, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            fn_800C6220(attack, probe, node, 0);
                        }
                    }
                    hits->fn_80026BB4(node);
                }
            }
        }
    }
    return hits;
}

void UnkWorld_80021B08::fn_800C4B8C(
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe) {
    SonicteamUSA::System::CharaColli::CharaColliBase *object = probe.get();
    field_0x0[object->field_0x4].PushFront(probe);
}

void UnkWorld_80021B08::fn_800C46DC(CharaColliBase *probe) {
    UnkWorldEntryIterator_800C4658 it;
    /* Drop probe and every expired probe from its own group. */
    int group = probe->field_0x4;
    UnkWorldEntryIterator_800C4658 next;
    for (it = field_0x0[group].Begin(); it != field_0x0[group].End(); it = next) {
        next = it;
        next++;
        if ((*it).expired()) {
            field_0x0[group].Erase(it);
        } else if ((*it).lock().get() == probe) {
            field_0x0[group].Erase(it);
        }
    }

    /* Drop probe and every expired target from the hits of the probes in the groups that test
     * against probe's group. */
    for (int i = 0; i < field_0x4; i++) {
        if (field_0x0[i].field_0x4 == 0 || !field_0x8.fn_80039CA0(group, i)) {
            continue;
        }
        UnkProbeIterator_80027374 hit;
        UnkProbeIterator_80027374 nextHit;
        for (it = field_0x0[i].Begin(); it != field_0x0[i].End(); it = next) {
            next = it;
            next++;
            if ((*it).expired()) {
                field_0x0[i].Erase(it);
                continue;
            }
            CharaColliBase *other = (*it).lock().get();
            if (other == 0) {
                continue;
            }
            if (other != 0) {
                CollisionResultList *hits = &other->hits;
                for (hit = hits->fn_8001EE04(); hit != hits->fn_8001EDEC(); hit = nextHit) {
                    nextHit = hit;
                    nextHit++;
                    if (hit.node->GetTarget().expired()) {
                        hits->fn_80026AAC(hit);
                    } else if (hit.node->GetTarget().lock().get() == probe) {
                        hits->fn_80026AAC(hit);
                    }
                }
            }
        }
    }
}

void UnkWorld_80021B08::DrawProbes() {
    for (int i = 0; i < field_0x4; i++) {
        UnkWorldEntryIterator_800C4658 it;
        for (it = field_0x0[i].Begin(); it != field_0x0[i].End(); it++) {
            (*it).lock()->UnkSlot26();
        }
    }
}

boost::weak_ptr<CharInfo> UnkWorld_80021B08::fn_800C4568(boost::weak_ptr<CharaColliBase> target) {
    CharaColliBase *object;
    if (target.expired() || (object = target.lock().get()) == 0) {
        return lbl_805EE698;
    }
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(object);
    if (colli != 0) {
        return colli->GetOwner();
    }
    return lbl_805EE698;
}

boost::weak_ptr<CharaColliAttack>
UnkWorld_80021B08::fn_800C4374(boost::shared_ptr<CharaColliBase> probe) {
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(probe.get());
    if (colli != 0) {
        boost::shared_ptr<CharaColliAttack> attack(new CharaColliAttack());
        colli->field_0x38 = attack;
        attack->field_0x0 = probe;
        attack->m_owner = colli->m_owner;
        return attack;
    }
    return lbl_805EE6A0;
}

boost::weak_ptr<CharaColliAttack>
UnkWorld_80021B08::fn_800C42D0(boost::shared_ptr<CharaColliBase> probe) {
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(probe.get());
    if (colli != 0) {
        return colli->field_0x38;
    }
    return lbl_805EE6A0;
}

bool UnkWorld_80021B08::fn_800C423C(boost::weak_ptr<CharaColliAttack> attack, int arg2,
                                    AttackCallback callback) {
    boost::shared_ptr<CharaColliAttack> locked = attack.lock();
    CharaColliAttack *object = locked.get();
    if (object == 0) {
        return false;
    }
    object->field_0x55 = 1;
    object->field_0x3C = arg2;
    object->field_0x1C = callback;
    return true;
}

void UnkWorld_80021B08::fn_800C4190(boost::weak_ptr<CharaColliAttack> attack,
                                    CollisionResultList *hits, void *payload) {
    UnkProbeIterator_80027374 iterator;

    for (iterator = hits->fn_8001EE04(); iterator != hits->fn_8001EDEC(); iterator++) {
        fn_800C40C4(attack, iterator.node, payload);
    }
}

void UnkWorld_80021B08::fn_800C40C4(boost::weak_ptr<CharaColliAttack> attack, CollisionResult *node,
                                    void *payload) {
    boost::shared_ptr<CharaColliBase> target = node->GetTarget().lock();
    CharaColliBase *object = target.get();
    if (object == 0) {
        return;
    }
    /* The original tests the pointer a second time (USA (GUPE8P) 0x800C413C). */
    if (target) {
        fn_800C6220(attack, object, node, payload);
    }
}

bool UnkWorld_80021B08::fn_800C3ED4(CollisionResult *node) {
    boost::weak_ptr<CharaColliBase> target = node->GetTarget();
    if (!target.expired()) {
        boost::shared_ptr<CharaColliBase> probe(target);
        if (probe) {
            boost::weak_ptr<CharaColliAttack> attack = fn_800C42D0(probe);
            if (!attack.expired()) {
                boost::shared_ptr<CharaColliAttack> locked(attack);
                if (locked) {
                    return !locked->field_0x1C.IsEmpty();
                }
            }
        }
    }
    return false;
}

/* Matching workaround: an inferred function (name inferred). The original contains it only expanded
 * into fn_800C6C80. The compiler generates the functions of a file from the last definition to the
 * first and adds their constants to .sdata2 in that order. There 0.0001 stands before the 0.0 and
 * 1.0 of fn_800C4DE0, although only fn_800C6C80, which comes later, uses it. So a function defined
 * after fn_800C4DE0 used it as well, and the linker removed that function because nothing calls
 * it. Revisit if a build that still contains it is found. */
bool UnkWorld_80021B08::DoSpheresOverlap(CharaColliBase *probe, CharaColliBase *other) {
    float reach = probe->UnkSlot12() + other->UnkSlot12() + 0.0001f;
    return DistanceSquared(*probe->GetPosition(), *other->GetPosition()) <= reach * reach;
}
