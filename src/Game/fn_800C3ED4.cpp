/* The collision world (UnkWorld_80021B08): probe creation, attack dispatch to the probes' hits and
 * the world's constructor and destructor, with the inline copies the file emits. File name from
 * its first function; the original name is unknown. */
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
#include "Game/CharaColliManageTask.h"
#include "Game/fn_801DDDD4.h"
#include "Game/UnkWorldEntry_800C7768.h"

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

bool fn_800C3ED4(UnkWorld_80021B08 *world, CollisionResult *node) {
    boost::weak_ptr<CharaColliBase> target = fn_800587A0(&node->target);
    if (!target.expired()) {
        boost::shared_ptr<CharaColliBase> probe(target);
        if (probe) {
            boost::weak_ptr<CharaColliAttack> attack = fn_800C42D0(world, probe);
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

/* The entries are not released (behaviour from the bytes: only the bit table is destroyed). */
UnkWorld_80021B08::~UnkWorld_80021B08() {}

UnkWorld_80021B08::UnkWorld_80021B08() : field_0x4(1), field_0x8(1, 1, true) {
    field_0x0 = new UnkWorldEntry_800C7768[1];
    field_0x0->Clear();
}

void fn_800C4B8C(UnkWorld_80021B08 *world,
                 boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe) {
    SonicteamUSA::System::CharaColli::CharaColliBase *object = probe.get();
    world->field_0x0[object->field_0x4].PushFront(probe);
}

void fn_800C40C4(UnkWorld_80021B08 *world, boost::weak_ptr<CharaColliAttack> attack,
                 CollisionResult *node, void *payload) {
    boost::shared_ptr<CharaColliBase> target = fn_800587A0(&node->target).lock();
    CharaColliBase *object = target.get();
    if (object == 0) {
        return;
    }
    /* The original tests the pointer a second time (USA (GUPE8P) 0x800C413C). */
    if (target) {
        fn_800C6220(world, attack, object, node, payload);
    }
}

void fn_800C4190(UnkWorld_80021B08 *world, boost::weak_ptr<CharaColliAttack> attack,
                 CollisionResultList *hits, void *payload) {
    UnkProbeIterator_80027374 iterator;

    for (iterator = hits->fn_8001EE04(); iterator != hits->fn_8001EDEC();
         fn_80027374(&iterator, 0)) {
        fn_800C40C4(world, attack, iterator.node, payload);
    }
}

boost::weak_ptr<CharaColliAttack> fn_800C42D0(UnkWorld_80021B08 *world,
                                              boost::shared_ptr<CharaColliBase> probe) {
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(probe.get());
    if (colli != 0) {
        return colli->field_0x38;
    }
    return lbl_805EE6A0;
}

bool fn_800C423C(UnkWorld_80021B08 *world, boost::weak_ptr<CharaColliAttack> attack, int arg2,
                 const AttackCallback &callback) {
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

boost::weak_ptr<CharaColliAttack> fn_800C4374(UnkWorld_80021B08 *world,
                                              boost::shared_ptr<CharaColliBase> probe) {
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

boost::weak_ptr<CharInfo> fn_800C4568(UnkWorld_80021B08 *world,
                                      boost::weak_ptr<CharaColliBase> target) {
    CharaColliBase *object;
    if (target.expired() || (object = target.lock().get()) == 0) {
        return lbl_805EE698;
    }
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(object);
    if (colli != 0) {
        return fn_800586EC(colli);
    }
    return lbl_805EE698;
}

/* Not matching (98%): the original keeps the group in one register for the first loop and copies
 * it to another for the second (USA (GUPE8P) 0x800C47F0), and loads it before the first index;
 * ours uses one register throughout. */
void fn_800C46DC(UnkWorld_80021B08 *world, CharaColliBase *probe) {
    UnkWorldEntryIterator_800C4658 it;
    UnkWorldEntryIterator_800C4658 next;

    /* Drop probe and every expired probe from its own group. */
    u32 group = probe->field_0x4;
    for (it = world->field_0x0[group].Begin(); it != world->field_0x0[group].End(); it = next) {
        next = it;
        next++;
        if ((*it).expired()) {
            world->field_0x0[group].Erase(it);
        } else if ((*it).lock().get() == probe) {
            world->field_0x0[group].Erase(it);
        }
    }

    /* Drop probe and every expired target from the hits of the probes in the groups that test
     * against probe's group. */
    for (int i = 0; i < world->field_0x4; i++) {
        if (world->field_0x0[i].field_0x4 == 0 || !world->field_0x8.fn_80039CA0(group, i)) {
            continue;
        }
        UnkProbeIterator_80027374 hit;
        UnkProbeIterator_80027374 nextHit;
        for (it = world->field_0x0[i].Begin(); it != world->field_0x0[i].End(); it = next) {
            next = it;
            next++;
            if ((*it).expired()) {
                world->field_0x0[i].Erase(it);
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
                    fn_80027374(&nextHit, 0);
                    if (fn_800587A0(&hit.node->target).expired()) {
                        hits->fn_80026AAC(hit);
                    } else if (fn_800587A0(&hit.node->target).lock().get() == probe) {
                        hits->fn_80026AAC(hit);
                    }
                }
            }
        }
    }
}

void fn_800C78B0(UnkWorld_80021B08 *world, boost::shared_ptr<CharaColliBase> *probe) {
    probe->reset();
}

boost::shared_ptr<CharaColliBase> fn_800C7F7C(UnkWorld_80021B08 *world,
                                              const boost::weak_ptr<CharInfo> &owner,
                                              const void *collision, _stMtnPlayWork *motion,
                                              int arg4, s16 arg5) {
    boost::shared_ptr<CharaColliBase> probe(new CharaColliGeneralBone(
        owner, static_cast<const UnkRangeDesc_80037668 *>(collision), motion, arg4, arg5));
    probe->UnkSlot19(probe);
    fn_800C4B8C(world, probe);
    return probe;
}

/* Not matching (86%): the original reads the second entry's data before it saves its arguments
 * and keeps collision in a lower register than arg3 and arg4 (USA (GUPE8P) 0x800C8200), and passes
 * arg4 to the probe constructors without the sign extension that their s16 parameter gives here.
 * arg4 is an int: the shape probe creators zero-extend their halfword for it. */
boost::shared_ptr<CharaColliBase> fn_800C81F4(UnkWorld_80021B08 *world,
                                              const boost::weak_ptr<CharInfo> &owner,
                                              void *collision, int arg3, int arg4) {
    const UnkRangeDesc_80037668 *descs = static_cast<const UnkRangeDesc_80037668 *>(collision);
    /* A description list whose second entry has no shape data gives a single-body probe. */
    if (descs[1].shape.data == 0) {
        boost::shared_ptr<CharaColliBase> probe(
            new CharaColliBodyCharInfo(owner, descs, arg3, arg4));
        probe->UnkSlot19(probe);
        fn_800C4B8C(world, probe);
        return probe;
    } else {
        boost::shared_ptr<CharaColliBase> probe(
            new CharaColliGeneralCharInfo(owner, descs, arg3, arg4));
        probe->UnkSlot19(probe);
        fn_800C4B8C(world, probe);
        return probe;
    }
}

/* Not matching (86%): the same register order difference as fn_800C81F4 (USA (GUPE8P)
 * 0x800C86B4). */
boost::shared_ptr<CharaColliBase> fn_800C86A8(UnkWorld_80021B08 *world, void *collision,
                                              const Fn8040Vector3 *position,
                                              const UnkRotation3 *rotation, int arg4, int arg5,
                                              u16 arg6, const boost::weak_ptr<CharInfo> &owner) {
    const UnkRangeDesc_80037668 *descs = static_cast<const UnkRangeDesc_80037668 *>(collision);
    /* A description list whose second entry has no shape data gives a single-body probe. */
    if (descs[1].shape.data == 0) {
        boost::shared_ptr<CharaColliBase> probe(
            new CharaColliBody(descs, *position, *rotation, arg4, arg5, arg6, owner));
        probe->UnkSlot19(probe);
        fn_800C4B8C(world, probe);
        return probe;
    } else {
        boost::shared_ptr<CharaColliBase> probe(
            new CharaColliGeneral(descs, *position, *rotation, arg4, arg5, arg6, owner));
        probe->UnkSlot19(probe);
        fn_800C4B8C(world, probe);
        return probe;
    }
}

CollisionResultList *fn_800C4DE0(UnkWorld_80021B08 *world, const UnkSphere_80021C04 *sphere,
                                 Fn8040Vector3 *motion, u32 group, bool withHit,
                                 CollisionResultList *hits, UnkProbePredicate predicate,
                                 void *context, boost::weak_ptr<CharaColliAttack> attack,
                                 CollisionResultList *previous) {
    /* Once the sphere does not move, the probes are tested in place and only one result list is
     * kept. A first result that already holds a type 1 hit starts that mode. */
    bool stationary = false;
    if (hits != 0 && withHit) {
        UnkProbeHit_8001E9BC *firstHit = hits->fn_8001EE04()->hit;
        if (firstHit != 0 && fn_80099080(firstHit) == 1) {
            stationary = true;
        }
    }

    for (int i = 0; i < world->field_0x4; i++) {
        if (world->field_0x0[i].field_0x4 == 0 || !world->field_0x8.fn_80039CA0(group, i)) {
            continue;
        }
        UnkWorldEntryIterator_800C4658 it;
        UnkWorldEntryIterator_800C4658 next;
        for (it = world->field_0x0[i].Begin(); it != world->field_0x0[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                world->field_0x0[i].Erase(it);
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
                for (; hit != previous->fn_8001EDEC(); fn_80027374(&hit, 0)) {
                    if (fn_800587A0(&hit.node->target).expired()) {
                        continue;
                    }
                    boost::shared_ptr<CharaColliBase> held(fn_800587A0(&hit.node->target));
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
                    if (!stationary && fn_8040CF2C(*motion) == 0.0f) {
                        stationary = true;
                        if (hits != 0) {
                            delete hits;
                            hits = 0;
                        }
                    }
                    UnkProbeHit_8001E9BC *hit =
                        new UnkProbeHit_8001E9BC(range, info, fn_8040CF2C(*motion));
                    CollisionResult *node = new CollisionResult(target, range, hit, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            fn_800C6220(world, attack, probe, node, 0);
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
                    if (!stationary && fn_8040CF2C(*motion) == 0.0f) {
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
                            fn_800C6220(world, attack, probe, node, 0);
                        }
                    }
                    hits->fn_80026BB4(node);
                }
            }
        }
    }
    return hits;
}

CollisionResultList *fn_800C5478(UnkWorld_80021B08 *world, const UnkSphere_80021C04 *sphere,
                                 u32 group, bool withHit, CollisionResultList *hits,
                                 UnkProbePredicate predicate, void *context,
                                 boost::weak_ptr<CharaColliAttack> attack) {
    for (int i = 0; i < world->field_0x4; i++) {
        if (world->field_0x0[i].field_0x4 == 0 || !world->field_0x8.fn_80039CA0(group, i)) {
            continue;
        }
        UnkWorldEntryIterator_800C4658 it;
        UnkWorldEntryIterator_800C4658 next;
        for (it = world->field_0x0[i].Begin(); it != world->field_0x0[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                world->field_0x0[i].Erase(it);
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
                            fn_800C6220(world, attack, probe, node, 0);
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
                            fn_800C6220(world, attack, probe, node, 0);
                        }
                    }
                    hits->fn_80026BB4(node);
                }
            }
        }
    }
    return hits;
}

CollisionResultList *fn_800C5D74(UnkWorld_80021B08 *world, const UnkSegment_80020A20 *segment,
                                 u32 group, bool withHit, CollisionResultList *hits,
                                 UnkProbePredicate predicate, void *context,
                                 boost::weak_ptr<CharaColliAttack> attack) {
    for (int i = 0; i < world->field_0x4; i++) {
        if (world->field_0x0[i].field_0x4 == 0 || !world->field_0x8.fn_80039CA0(group, i)) {
            continue;
        }
        UnkWorldEntryIterator_800C4658 it;
        UnkWorldEntryIterator_800C4658 next;
        for (it = world->field_0x0[i].Begin(); it != world->field_0x0[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                world->field_0x0[i].Erase(it);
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
                            fn_800C6220(world, attack, probe, node, 0);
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
                            fn_800C6220(world, attack, probe, node, 0);
                        }
                    }
                    hits->fn_80026BB4(node);
                }
            }
        }
    }
    return hits;
}

/* Not matching (99.8%): the original gives nearestRange r26 and the group index r27; ours swaps
 * the two (USA (GUPE8P) 0x800C596C and 0x800C5980). */
CollisionResult *fn_800C5938(UnkWorld_80021B08 *world, const UnkSegment_80020A20 *segment,
                             u32 group, bool withHit, UnkProbePredicate predicate, void *context,
                             boost::weak_ptr<CharaColliAttack> attack) {
    CollisionResult *result = 0;
    boost::shared_ptr<CharaColliBase> nearest;
    Range::RangeBase *nearestRange = 0;
    UnkProbeHitPart_8001E9E8 nearestInfo;
    /* Each hit shortens the segment to its point, so that later tests find only nearer hits. */
    UnkSegment_80020A20 ray(*segment);

    for (int i = 0; i < world->field_0x4; i++) {
        if (world->field_0x0[i].field_0x4 == 0 || !world->field_0x8.fn_80039CA0(group, i)) {
            continue;
        }
        UnkWorldEntryIterator_800C4658 it;
        UnkWorldEntryIterator_800C4658 next;
        for (it = world->field_0x0[i].Begin(); it != world->field_0x0[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                world->field_0x0[i].Erase(it);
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
                    ray.end = info.field_0x0;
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
                fn_800C6220(world, attack, nearest.get(), result, 0);
            }
        }
    }
    return result;
}

bool fn_800C5878(UnkWorld_80021B08 *world, const UnkSphere_80021C04 *sphere,
                 const boost::weak_ptr<CharaColliBase> &probe, UnkProbeHitPart_8001E9E8 *info) {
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

bool fn_800C6174(UnkWorld_80021B08 *world, const UnkSegment_80020A20 *segment,
                 const boost::weak_ptr<CharaColliBase> &probe, UnkProbeHitPart_8001E9E8 *info) {
    CharaColliBase *object;
    if (probe.expired() || (object = probe.lock().get()) == 0) {
        return false;
    }
    object->UnkSlot29();
    return object->UnkSlot22(segment, info, 0, 0) != 0;
}

void fn_800C6220(UnkWorld_80021B08 *world, boost::weak_ptr<CharaColliAttack> attack,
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

    /* fn_8005AFC0 reads the attack pointer at 0x38 of colli before the null test below, so target
     * must be a CharaColliBaseCharInfo; the test does not protect that read. The five probe
     * classes this file creates all derive from it, and any probe added to the world elsewhere
     * must as well. */
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(target);
    boost::shared_ptr<CharaColliAttack> defending = fn_8005AFC0(colli).lock();
    CharaColliAttack *defender = defending.get();
    if (colli != 0 && defender != 0) {
        AttackCallbackParam param;
        /* The attacker hits the target's attack object. */
        if (attacker->field_0x54 && defender->field_0x55 && !attacker->HasHit(fn_8005AFC0(colli)) &&
            !attacker->field_0x10.IsEmpty() && !defender->field_0x1C.IsEmpty() &&
            attacker->field_0x38 > defender->field_0x3C) {
            param.field_0x50 = attacker->field_0x34;
            param.field_0x0 = attack;
            param.field_0x8 = defending;
            param.field_0x14 = node->field_0xC;
            param.field_0x18 = fn_800C6BF8(world, node);
            param.field_0x24 = fn_800C6B84(world, node);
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

Fn8040Vector3 fn_800C6B84(UnkWorld_80021B08 *world, const CollisionResult *node) {
    if (node == 0) {
        return lbl_805E07A0;
    }
    if (node->hit != 0) {
        return *fn_800266D4(node->hit);
    }
    return Fn8040Vector3(0.0f, 1.0f, 0.0f);
}

Fn8040Vector3 fn_800C6BF8(UnkWorld_80021B08 *world, const CollisionResult *node) {
    if (node == 0) {
        return lbl_805E07A0;
    }
    if (node->hit != 0) {
        return *fn_8001E9BC(node->hit);
    }
    if (node->field_0xC != 0) {
        return node->field_0xC->field_0x4;
    }
    return lbl_805E07A0;
}

void fn_800C6664(UnkWorld_80021B08 *world, CharaColliBase *probe, CharaColliBase *target,
                 CollisionResult *node, CollisionResult *reverse, void *payload) {
    if (lbl_8057D6A0.field_0xA8.field_0x20) {
        return;
    }
    /* As in fn_800C6220, both probes must be CharaColliBaseCharInfo objects: fn_8005AFC0 reads 0x38
     * of each cast result before the null tests below. */
    CharaColliBaseCharInfo *probeColli = dynamic_cast<CharaColliBaseCharInfo *>(probe);
    CharaColliBaseCharInfo *targetColli = dynamic_cast<CharaColliBaseCharInfo *>(target);
    if (fn_8005AFC0(probeColli).expired() || fn_8005AFC0(targetColli).expired()) {
        return;
    }

    boost::shared_ptr<CharaColliAttack> probeAttack = fn_8005AFC0(probeColli).lock();
    CharaColliAttack *attacker = probeAttack.get();
    boost::shared_ptr<CharaColliAttack> targetAttack = fn_8005AFC0(targetColli).lock();
    CharaColliAttack *defender = targetAttack.get();
    if (probeColli != 0 && attacker != 0 && targetColli != 0 && defender != 0) {
        AttackCallbackParam param;
        /* The probe's attack object hits the target's. */
        if (attacker->field_0x54 && defender->field_0x55 &&
            !attacker->HasHit(fn_8005AFC0(targetColli)) && !attacker->field_0x10.IsEmpty() &&
            !defender->field_0x1C.IsEmpty() && attacker->field_0x38 > defender->field_0x3C) {
            param.field_0x50 = attacker->field_0x34;
            param.field_0x0 = probeAttack;
            param.field_0x8 = targetAttack;
            param.field_0x10 = node->field_0x8;
            /* fn_800C6AA0 returns 0 when target's hit list has no result for probe, and
             * reverse->field_0x8 is read unchecked: target's list must hold that result. */
            if (reverse == 0) {
                reverse = fn_800C6AA0(world, target, probe);
            }
            param.field_0x14 = reverse->field_0x8;
            param.field_0x18 = fn_800C6BF8(world, node);
            param.field_0x24 = fn_800C6B84(world, node);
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
            !defender->HasHit(fn_8005AFC0(probeColli)) && !defender->field_0x10.IsEmpty() &&
            !attacker->field_0x1C.IsEmpty() && attacker->field_0x3C < defender->field_0x38) {
            param.field_0x50 = defender->field_0x34;
            param.field_0x0 = targetAttack;
            param.field_0x8 = probeAttack;
            param.field_0x10 = node->field_0x8;
            /* Same requirement as above: target's hit list must hold a result for probe. */
            if (reverse == 0) {
                reverse = fn_800C6AA0(world, target, probe);
            }
            param.field_0x14 = reverse->field_0x8;
            param.field_0x18 = fn_800C6BF8(world, reverse);
            param.field_0x24 = fn_800C6B84(world, reverse);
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

CollisionResult *fn_800C6AA0(UnkWorld_80021B08 *world, CharaColliBase *probe,
                             CharaColliBase *other) {
    CollisionResultList &hits = probe->hits;
    UnkProbeIterator_80027374 it;
    it = hits.fn_8001EE04();
    for (; it != hits.fn_8001EDEC(); fn_80027374(&it, 0)) {
        boost::shared_ptr<CharaColliBase> target(fn_800587A0(&it.node->target));
        if (!target) {
            continue;
        }
        if (target.get() == other) {
            return it.node;
        }
    }
    return 0;
}

/* Tests every pair of active probes whose groups collide, once per frame (behaviour inferred), and
 * keeps both probes' result lists and the attack callbacks up to date.
 * Not matching (99.1%): the instructions and their order match; the original gives the saved
 * registers r21 to r29 to the probe, the result lists, the loop counters and the two flags in
 * another order. */
void fn_800C6C80(UnkWorld_80021B08 *world) {
    UnkWorldEntryIterator_800C4658 it;
    UnkWorldEntryIterator_800C4658 other;
    UnkWorldEntryIterator_800C4658 next;
    UnkWorldEntryIterator_800C4658 otherNext;
    UnkProbeIterator_80027374 hit;
    UnkProbeIterator_80027374 hitNext;

    for (int i = 0; i < world->field_0x4; i++) {
        if (world->field_0x0[i].field_0x4 == 0) {
            continue;
        }
        for (it = world->field_0x0[i].Begin(); it != world->field_0x0[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            bool updated = false;
            if (target.expired()) {
                next = it;
                next++;
                world->field_0x0[i].Erase(it);
                it = next;
                continue;
            }
            CharaColliBase *probe = target.lock().get();
            it++;
            if (!probe->field_0x2A && !probe->field_0x2B) {
                continue;
            }

            CollisionResultList &hits = probe->hits;
            hit = hits.fn_8001EE04();
            /* Pair the probe with the probes after it in its own group, then with the probes of
             * the later groups that its group collides with. */
            int j = i;
            if (it == world->field_0x0[i].End()) {
                j = i + 1;
            }
            for (; j < world->field_0x4; j++) {
                if (world->field_0x0[j].field_0x4 == 0 || !world->field_0x8.fn_80039CA0(j, i)) {
                    continue;
                }
                if (j == i) {
                    other = it;
                } else {
                    other = world->field_0x0[j].Begin();
                }
                while (other != world->field_0x0[j].End()) {
                    boost::weak_ptr<CharaColliBase> otherTarget(*other);
                    if (otherTarget.expired()) {
                        otherNext = other;
                        otherNext++;
                        world->field_0x0[j].Erase(other);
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
                    for (hit = hits.fn_8001EE04(); hit != hits.fn_8001EDEC(); hit = hitNext) {
                        hitNext = hit;
                        fn_80027374(&hitNext, 0);
                        CollisionResult *node = hit.node;
                        boost::shared_ptr<CharaColliBase> holder =
                            fn_800587A0(&node->target).lock();
                        if (!holder) {
                            hits.fn_80026AAC(hit);
                            continue;
                        }
                        if (holder.get() == otherProbe) {
                            held = true;
                            if (!probe->field_0x29 && !otherProbe->field_0x29 &&
                                probe->field_0x2A && otherProbe->field_0x2A) {
                                fn_800C6664(world, probe, otherProbe, node, 0, 0);
                            }
                            break;
                        }
                    }

                    CollisionResultList &otherHits = otherProbe->hits;
                    if ((!probe->field_0x2A && probe->field_0x2B) ||
                        (!otherProbe->field_0x2A && otherProbe->field_0x2B)) {
                        if (held) {
                            hits.fn_80026AAC(hit);
                            fn_800C73F0(world, &otherHits, probe);
                        }
                        continue;
                    }
                    if (!probe->field_0x29 && !otherProbe->field_0x29) {
                        continue;
                    }

                    /* Drop the pair unless the probes' bounding spheres overlap. */
                    float reach = 0.0001f + (probe->UnkSlot12() + otherProbe->UnkSlot12());
                    if (!(fn_8040D180(*probe->GetPosition(), *otherProbe->GetPosition()) <=
                          reach * reach)) {
                        if (held) {
                            hits.fn_80026AAC(hit);
                            fn_800C73F0(world, &otherHits, probe);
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
                            hits.fn_80026B20(hit, node);
                            hits.fn_80026AAC(hit);
                        } else {
                            fn_800C74F8(world, &hits, node);
                        }
                        fn_800C74F8(world, &otherHits, otherNode);
                        fn_800C6664(world, probe, otherProbe, node, otherNode, 0);
                    } else if (held) {
                        hits.fn_80026AAC(hit);
                        fn_800C73F0(world, &otherHits, probe);
                    }
                }
            }
            probe->field_0x29 = 0;
            probe->field_0x2B = probe->field_0x2A;
        }
    }
}

void fn_800C73F0(UnkWorld_80021B08 *world, CollisionResultList *hits, CharaColliBase *probe) {
    UnkProbeIterator_80027374 it = hits->fn_8001EE04();
    UnkProbeIterator_80027374 next;
    for (; it != hits->fn_8001EDEC(); it = next) {
        next = it;
        fn_80027374(&next, 0);
        boost::shared_ptr<CharaColliBase> target = fn_800587A0(&it.node->target).lock();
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

void fn_800C74F8(UnkWorld_80021B08 *world, CollisionResultList *hits, CollisionResult *node) {
    UnkProbeIterator_80027374 it = hits->fn_8001EE04();
    UnkProbeIterator_80027374 next;
    boost::shared_ptr<CharaColliBase> object = fn_800587A0(&node->target).lock();
    if (!object) {
        return;
    }
    for (; it != hits->fn_8001EDEC(); it = next) {
        next = it;
        fn_80027374(&next, 0);
        boost::shared_ptr<CharaColliBase> target = fn_800587A0(&it.node->target).lock();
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

void fn_800C76C0(UnkWorld_80021B08 *world, u32 count) {
    if (world->field_0x4 != count) {
        world->field_0x4 = count;
        world->field_0x8 = SonicteamUSA::System::BitTable(count, count, false);
        if (world->field_0x0 != 0) {
            delete[] world->field_0x0;
        }
        world->field_0x0 = new UnkWorldEntry_800C7768[world->field_0x4];
    }
}

boost::shared_ptr<CharaColliBase> fn_800C78D4(UnkWorld_80021B08 *world,
                                              const boost::weak_ptr<CharInfo> &owner, int flags,
                                              int arg4, u16 arg5, const Fn8040Vector3 *position,
                                              const UnkRotation3 &rotation, int arg7,
                                              float halfLength, float radius) {
    UnkCapsule_80030A5C capsule(position, &rotation, arg7, halfLength, radius);
    /* One capsule shape and the end of the list. */
    UnkRangeDesc_80037668 descs[2] = {{{2, 0}, 0, 0}};
    descs[0].shape.data = &capsule;
    descs[0].field_0x8 = flags;
    descs[0].field_0xC = arg5;
    return fn_800C81F4(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(owner), descs, arg4,
                       arg5);
}

boost::shared_ptr<CharaColliBase>
fn_800C799C(UnkWorld_80021B08 *world, const Fn8040Vector3 &position, const UnkRotation3 &rotation,
            int arg3, int arg4, int arg5, u16 arg6, const boost::weak_ptr<CharInfo> &owner,
            const Fn8040Vector3 &arg8, const UnkRotation3 *arg9, int arg10, float arg11,
            float arg12) {
    UnkCapsule_80030A5C capsule(&arg8, arg9, arg10, arg11, arg12);
    UnkRangeDesc_80037668 descs[2] = {{{2, 0}, 0, 0}};
    descs[0].shape.data = &capsule;
    descs[0].field_0x8 = arg4;
    descs[0].field_0xC = arg6;
    return fn_800C86A8(WorldSingleton::Instance(), descs, &position, &rotation, arg3, arg5, arg6,
                       boost::weak_ptr<CharInfo>(owner));
}

boost::shared_ptr<CharaColliBase> fn_800C7A84(UnkWorld_80021B08 *world,
                                              const boost::weak_ptr<CharInfo> &owner, float arg2,
                                              float arg3, int arg4, int arg5, u16 arg6,
                                              const Fn8040Vector3 *arg7, const UnkRotation3 *arg8,
                                              int arg9) {
    UnkCylinder_80034854 cylinder(arg7, arg8, arg9, arg2, arg3);
    UnkRangeDesc_80037668 descs[2] = {{{3, 0}, 0, 0}};
    descs[0].shape.data = &cylinder;
    descs[0].field_0x8 = arg4;
    descs[0].field_0xC = arg6;
    return fn_800C81F4(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(owner), descs, arg5,
                       arg6);
}

boost::shared_ptr<CharaColliBase>
fn_800C7B4C(UnkWorld_80021B08 *world, const Fn8040Vector3 &position, const UnkRotation3 &rotation,
            int arg3, int arg4, int arg5, u16 arg6, const boost::weak_ptr<CharInfo> &owner,
            const Fn8040Vector3 *arg8, const UnkRotation3 *arg9, int arg10, float arg11,
            float arg12) {
    UnkCylinder_80034854 cylinder(arg8, arg9, arg10, arg11, arg12);
    UnkRangeDesc_80037668 descs[2] = {{{3, 0}, 0, 0}};
    descs[0].shape.data = &cylinder;
    descs[0].field_0x8 = arg4;
    descs[0].field_0xC = arg6;
    return fn_800C86A8(WorldSingleton::Instance(), descs, &position, &rotation, arg3, arg5, arg6,
                       boost::weak_ptr<CharInfo>(owner));
}

boost::shared_ptr<CharaColliBase> fn_800C7C34(UnkWorld_80021B08 *world,
                                              const boost::weak_ptr<CharInfo> &owner,
                                              const Fn8040Vector3 &halfExtents, int flags, int arg4,
                                              u16 arg5, const Fn8040Vector3 *arg6,
                                              const UnkRotation3 *arg7, int arg9) {
    UnkBox_8002DBC8 box(arg6, &halfExtents, arg7, arg9);
    UnkRangeDesc_80037668 descs[2] = {{{1, 0}, 0, 0}};
    descs[0].shape.data = &box;
    descs[0].field_0x8 = flags;
    descs[0].field_0xC = arg5;
    return fn_800C81F4(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(owner), descs, arg4,
                       arg5);
}

boost::shared_ptr<CharaColliBase>
fn_800C7D04(UnkWorld_80021B08 *world, const Fn8040Vector3 &position,
            const Fn8040Vector3 &halfExtents, const UnkRotation3 &rotation, int arg4, int arg5,
            int arg6, u16 arg7, const boost::weak_ptr<CharInfo> &owner, const Fn8040Vector3 &arg9,
            const UnkRotation3 *arg10, int arg11) {
    UnkBox_8002DBC8 box(&arg9, &halfExtents, arg10, arg11);
    UnkRangeDesc_80037668 descs[2] = {{{1, 0}, 0, 0}};
    descs[0].shape.data = &box;
    descs[0].field_0x8 = arg5;
    descs[0].field_0xC = arg7;
    return fn_800C86A8(WorldSingleton::Instance(), descs, &position, &rotation, arg4, arg6, arg7,
                       boost::weak_ptr<CharInfo>(owner));
}

boost::shared_ptr<CharaColliBase> fn_800C7DEC(UnkWorld_80021B08 *world,
                                              const boost::weak_ptr<CharInfo> &owner, int arg2,
                                              int arg3, u16 arg4, const Fn8040Vector3 *arg5,
                                              float radius) {
    UnkSphere_80035CEC sphere(*arg5, radius);
    UnkRangeDesc_80037668 descs[2] = {{{0, 0}, 0, 0}};
    descs[0].shape.data = &sphere;
    descs[0].field_0x8 = arg2;
    descs[0].field_0xC = arg4;
    return fn_800C81F4(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(owner), descs, arg3,
                       arg4);
}

boost::shared_ptr<CharaColliBase>
fn_800C7EA8(UnkWorld_80021B08 *world, const Fn8040Vector3 &position, float radius, int flags,
            int arg3, u16 arg4, boost::weak_ptr<CharInfo> owner, const Fn8040Vector3 &center) {
    UnkSphere_80035CEC sphere(center, radius);
    UnkRangeDesc_80037668 descs[2] = {{{0, 0}, 0, 0}};
    descs[0].shape.data = &sphere;
    descs[0].field_0x8 = flags;
    descs[0].field_0xC = arg4;
    return fn_800C86A8(WorldSingleton::Instance(), descs, &position, &lbl_805E07B8, 0, arg3, arg4,
                       boost::weak_ptr<CharInfo>(owner));
}

void fn_800C8B80(UnkWorld_80021B08 *world) {
    delete[] world->field_0x0;
    /* The original destroys the table in place through its virtual destructor. */
    world->field_0x8.~BitTable();
    world->field_0x0 = 0;
    world->field_0x4 = 0;
}

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

const char *CharaColliManageTask::s_name = "CharaColliManageTask";

CharaColliManageTask::CharaColliManageTask(Task *parent) : Task(parent) {
    m_name = s_name;
    fn_801DDDD4();
}

CharaColliManageTask::~CharaColliManageTask() {}

void CharaColliManageTask::Update(float) {
    fn_800C6C80(WorldSingleton::Instance());
}

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA
