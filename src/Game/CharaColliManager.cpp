/* CharaColliManager: creates the collision objects, tests them against each other, against segments
 * and against spheres, and runs the attack callbacks of those that touch. The file also has the
 * inline copies that it emits. It is named after the class; the original name is unknown.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CharaColliManager.h"
#include "Game/AllocateMemory.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBody.h"
#include "Game/CharaColliGeneral.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharaColliBodyCharInfo.h"
#include "Game/CharaColliGeneralCharInfo.h"
#include "Game/RangeBoxShape.h"
#include "Game/RangeCapsuleShape.h"
#include "Game/RangeCylinderShape.h"
#include "Game/RangeSphereShape.h"
#include "Game/RangeDesc.h"
#include "Game/CharaColliGeneralBone.h"
#include "Game/CharInfo.h"
#include "Game/RangeBase.h"
#include "Game/GameState.h"
#include "Game/CharaColliWeakList.h"

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilter;
using SonicteamUSA::System::Collision::CollisionHitInfo;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Range::RangeBoxShape;
using SonicteamUSA::System::Range::RangeCapsuleShape;
using SonicteamUSA::System::Range::RangeCylinderShape;
using SonicteamUSA::System::Range::RangeDesc;
using SonicteamUSA::System::Range::RangeSphereShape;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

using Collision::CollisionResult;
using Collision::CollisionResultList;

CharaColliManager::CharaColliManager() : m_groupCount(1), m_groupTable(1, 1, true) {
    m_groups = new CharaColliWeakList[1];
    m_groups->Clear();
}

/* The lists are not released (behaviour from the bytes: only the bit table is destroyed). */
CharaColliManager::~CharaColliManager() {}

void CharaColliManager::Finalize() {
    delete[] m_groups;
    //! @bug The original destroys the table in place through its virtual destructor, but the
    //! manager lives on, and SetGroupCount assigns to the table for the next stage. That works only
    //! because the destructor clears m_bits. A compiler may leave that store out, since the table
    //! is gone afterwards, and then the assignment frees the bits a second time. Builds without
    //! SHADOW_MATCHING free the bits and keep the table.
#ifdef SHADOW_MATCHING
    m_groupTable.~BitTable();
#else
    FreeMemory(m_groupTable.m_bits);
    m_groupTable.m_bits = 0;
#endif
    m_groups = 0;
    m_groupCount = 0;
}

boost::shared_ptr<CharaColliBase>
CharaColliManager::Create(const void *descs, const Vector3 &position, const Angle3 &rotation,
                          RotateOrder order, int group, u16 id, boost::weak_ptr<CharInfo> owner) {
    /* Without shape data in its second entry the list has one range. The cast is repeated because a
     * local pointer changes the order of the argument registers. */
    if (static_cast<const RangeDesc *>(descs)[1].shape.data == 0) {
        boost::shared_ptr<CharaColliBase> collision(new CharaColliBody(
            static_cast<const RangeDesc *>(descs), position, rotation, order, group, id, owner));
        collision->SetRangeOwner(collision);
        Add(collision);
        return collision;
    } else {
        boost::shared_ptr<CharaColliBase> collision(new CharaColliGeneral(
            static_cast<const RangeDesc *>(descs), position, rotation, order, group, id, owner));
        collision->SetRangeOwner(collision);
        Add(collision);
        return collision;
    }
}

boost::shared_ptr<CharaColliBase> CharaColliManager::Create(boost::weak_ptr<CharInfo> owner,
                                                            const void *descs, int group, u16 id) {
    /* Without shape data in its second entry the list has one range. The cast is repeated because a
     * local pointer changes the order of the argument registers. */
    if (static_cast<const RangeDesc *>(descs)[1].shape.data == 0) {
        boost::shared_ptr<CharaColliBase> collision(
            new CharaColliBodyCharInfo(owner, static_cast<const RangeDesc *>(descs), group, id));
        collision->SetRangeOwner(collision);
        Add(collision);
        return collision;
    } else {
        boost::shared_ptr<CharaColliBase> collision(
            new CharaColliGeneralCharInfo(owner, static_cast<const RangeDesc *>(descs), group, id));
        collision->SetRangeOwner(collision);
        Add(collision);
        return collision;
    }
}

boost::shared_ptr<CharaColliBase>
CharaColliManager::CreateGeneralBone(boost::weak_ptr<CharInfo> owner, const void *descs,
                                     _stMtnPlayWork *motion, int group, u16 id) {
    boost::shared_ptr<CharaColliBase> collision(
        new CharaColliGeneralBone(owner, static_cast<const RangeDesc *>(descs), motion, group, id));
    collision->SetRangeOwner(collision);
    Add(collision);
    return collision;
}

boost::shared_ptr<CharaColliBase>
CharaColliManager::CreateSphere(const Vector3 &position, float radius, int flags, int group, u16 id,
                                boost::weak_ptr<CharInfo> owner, const Vector3 &center) {
    RangeSphereShape sphere(center, radius);
    RangeDesc descs[2] = {{{RANGE_SPHERE, 0}, 0, 0}};
    descs[0].shape.data = &sphere;
    descs[0].flags = flags;
    descs[0].id = id;
    return CharaColliManagerSingleton::Instance()->Create(descs, position, g_zeroRotation,
                                                          ROTATE_ORDER_XYZ, group, id, owner);
}

boost::shared_ptr<CharaColliBase> CharaColliManager::CreateSphere(boost::weak_ptr<CharInfo> owner,
                                                                  float radius, int flags,
                                                                  int group, u16 id,
                                                                  const Vector3 &center) {
    RangeSphereShape sphere(center, radius);
    RangeDesc descs[2] = {{{RANGE_SPHERE, 0}, 0, 0}};
    descs[0].shape.data = &sphere;
    descs[0].flags = flags;
    descs[0].id = id;
    return CharaColliManagerSingleton::Instance()->Create(owner, descs, group, id);
}

boost::shared_ptr<CharaColliBase>
CharaColliManager::CreateBox(const Vector3 &position, const Vector3 &halfExtents,
                             const Angle3 &rotation, RotateOrder order, int flags, int group,
                             u16 id, boost::weak_ptr<CharInfo> owner, const Vector3 &center,
                             const Angle3 &shapeRotation, RotateOrder shapeOrder) {
    RangeBoxShape box(center, halfExtents, shapeRotation, shapeOrder);
    RangeDesc descs[2] = {{{RANGE_BOX, 0}, 0, 0}};
    descs[0].shape.data = &box;
    descs[0].flags = flags;
    descs[0].id = id;
    return CharaColliManagerSingleton::Instance()->Create(descs, position, rotation, order, group,
                                                          id, owner);
}

boost::shared_ptr<CharaColliBase>
CharaColliManager::CreateBox(boost::weak_ptr<CharInfo> owner, const Vector3 &halfExtents, int flags,
                             int group, u16 id, const Vector3 &center, const Angle3 &shapeRotation,
                             RotateOrder shapeOrder) {
    RangeBoxShape box(center, halfExtents, shapeRotation, shapeOrder);
    RangeDesc descs[2] = {{{RANGE_BOX, 0}, 0, 0}};
    descs[0].shape.data = &box;
    descs[0].flags = flags;
    descs[0].id = id;
    return CharaColliManagerSingleton::Instance()->Create(owner, descs, group, id);
}

boost::shared_ptr<CharaColliBase>
CharaColliManager::CreateCylinder(const Vector3 &position, float halfLength, float radius,
                                  const Angle3 &rotation, RotateOrder order, int flags, int group,
                                  u16 id, boost::weak_ptr<CharInfo> owner, const Vector3 &center,
                                  const Angle3 &shapeRotation, RotateOrder shapeOrder) {
    RangeCylinderShape cylinder(center, shapeRotation, shapeOrder, halfLength, radius);
    RangeDesc descs[2] = {{{RANGE_CYLINDER, 0}, 0, 0}};
    descs[0].shape.data = &cylinder;
    descs[0].flags = flags;
    descs[0].id = id;
    return CharaColliManagerSingleton::Instance()->Create(descs, position, rotation, order, group,
                                                          id, owner);
}

boost::shared_ptr<CharaColliBase>
CharaColliManager::CreateCylinder(boost::weak_ptr<CharInfo> owner, float halfLength, float radius,
                                  int flags, int group, u16 id, const Vector3 &center,
                                  const Angle3 &shapeRotation, RotateOrder shapeOrder) {
    RangeCylinderShape cylinder(center, shapeRotation, shapeOrder, halfLength, radius);
    RangeDesc descs[2] = {{{RANGE_CYLINDER, 0}, 0, 0}};
    descs[0].shape.data = &cylinder;
    descs[0].flags = flags;
    descs[0].id = id;
    return CharaColliManagerSingleton::Instance()->Create(owner, descs, group, id);
}

boost::shared_ptr<CharaColliBase>
CharaColliManager::CreateCapsule(const Vector3 &position, float halfLength, float radius,
                                 const Angle3 &rotation, RotateOrder order, int flags, int group,
                                 u16 id, boost::weak_ptr<CharInfo> owner, const Vector3 &center,
                                 const Angle3 &shapeRotation, RotateOrder shapeOrder) {
    RangeCapsuleShape capsule(center, shapeRotation, shapeOrder, halfLength, radius);
    RangeDesc descs[2] = {{{RANGE_CAPSULE, 0}, 0, 0}};
    descs[0].shape.data = &capsule;
    descs[0].flags = flags;
    descs[0].id = id;
    return CharaColliManagerSingleton::Instance()->Create(descs, position, rotation, order, group,
                                                          id, owner);
}

boost::shared_ptr<CharaColliBase>
CharaColliManager::CreateCapsule(boost::weak_ptr<CharInfo> owner, float halfLength, float radius,
                                 int flags, int group, u16 id, const Vector3 &center,
                                 const Angle3 &shapeRotation, RotateOrder shapeOrder) {
    RangeCapsuleShape capsule(center, shapeRotation, shapeOrder, halfLength, radius);
    /* One capsule shape and the end of the list. */
    RangeDesc descs[2] = {{{RANGE_CAPSULE, 0}, 0, 0}};
    descs[0].shape.data = &capsule;
    descs[0].flags = flags;
    descs[0].id = id;
    return CharaColliManagerSingleton::Instance()->Create(owner, descs, group, id);
}

void CharaColliManager::Release(boost::shared_ptr<CharaColliBase> *collision) {
    collision->reset();
}

void CharaColliManager::SetGroupCount(u32 count) {
    if (m_groupCount != count) {
        m_groupCount = count;
        m_groupTable = BitTable(count, count, false);
        if (m_groups != 0) {
            delete[] m_groups;
        }
        m_groups = new CharaColliWeakList[m_groupCount];
    }
}

void CharaColliManager::InsertResult(CollisionResultList *hits, CollisionResult *result) {
    CollisionResultIterator it = hits->Begin();
    CollisionResultIterator next;
    boost::shared_ptr<CharaColliBase> object = result->GetTarget().lock();
    if (!object) {
        return;
    }
    for (; it != hits->End(); it = next) {
        next = it;
        next++;
        boost::shared_ptr<CharaColliBase> target = (*it)->GetTarget().lock();
        if (!target) {
            hits->Erase(it);
            continue;
        }
        if (target.get() > object.get()) {
            hits->Insert(it, result);
            return;
        } else if (target.get() == object.get()) {
            hits->Insert(it, result);
            hits->Erase(it);
            return;
        }
    }
    hits->PushBack(result);
}

void CharaColliManager::RemoveResult(CollisionResultList *hits, CharaColliBase *collision) {
    CollisionResultIterator it = hits->Begin();
    CollisionResultIterator next;
    for (; it != hits->End(); it = next) {
        next = it;
        next++;
        boost::shared_ptr<CharaColliBase> target = (*it)->GetTarget().lock();
        if (!target) {
            hits->Erase(it);
            continue;
        }
        if (target.get() == collision) {
            hits->Erase(it);
            return;
        }
    }
}

void CharaColliManager::Update() {
    CharaColliWeakListIterator it;
    CharaColliWeakListIterator otherIt;
    CharaColliWeakListIterator next;
    CharaColliWeakListIterator otherNext;
    CollisionResultIterator resultIt;
    CollisionResultIterator resultNext;

    for (int i = 0; i < m_groupCount; i++) {
        int j;
        if (m_groups[i].m_count == 0) {
            continue;
        }
        for (it = m_groups[i].Begin(); it != m_groups[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            bool updated = false;
            if (target.expired()) {
                next = it;
                next++;
                m_groups[i].Erase(it);
                it = next;
                continue;
            }
            CharaColliBase *collision = target.lock().get();
            it++;
            if (!collision->m_enabled && !collision->m_wasEnabled) {
                continue;
            }

            CollisionResultList *hits = collision->GetHits();
            resultIt = hits->Begin();
            /* Pair the object with those after it in its own group, then with those of the later
             * groups that its group collides with. */
            j = i;
            if (it == m_groups[i].End()) {
                j = i + 1;
            }
            for (; j < m_groupCount; j++) {
                if (m_groups[j].m_count == 0 || !m_groupTable.Test(j, i)) {
                    continue;
                }
                if (j == i) {
                    otherIt = it;
                } else {
                    otherIt = m_groups[j].Begin();
                }
                while (otherIt != m_groups[j].End()) {
                    boost::weak_ptr<CharaColliBase> otherTarget(*otherIt);
                    if (otherTarget.expired()) {
                        otherNext = otherIt;
                        otherNext++;
                        m_groups[j].Erase(otherIt);
                        otherIt = otherNext;
                        continue;
                    }
                    CharaColliBase *other = otherTarget.lock().get();
                    otherIt++;
                    if (!other->m_enabled && !other->m_wasEnabled) {
                        continue;
                    }
                    if (!updated) {
                        collision->UpdateTransform();
                        updated = true;
                    }
                    other->UpdateTransform();

                    /* Find the result that the object already has for the other one, dropping
                     * results whose object no longer exists. */
                    bool held = false;
                    for (resultIt = hits->Begin(); resultIt != hits->End(); resultIt = resultNext) {
                        resultNext = resultIt;
                        resultNext++;
                        CollisionResult *result = *resultIt;
                        boost::shared_ptr<CharaColliBase> holder = result->GetTarget().lock();
                        if (!holder) {
                            hits->Erase(resultIt);
                            continue;
                        }
                        if (holder.get() == other) {
                            held = true;
                            if (!collision->m_rangesChanged && !other->m_rangesChanged &&
                                collision->m_enabled && other->m_enabled) {
                                RunAttackCallbacks(collision, other, result, 0, 0);
                            }
                            break;
                        }
                    }

                    CollisionResultList *otherHits = other->GetHits();
                    if ((!collision->m_enabled && collision->m_wasEnabled) ||
                        (!other->m_enabled && other->m_wasEnabled)) {
                        if (held) {
                            hits->Erase(resultIt);
                            RemoveResult(otherHits, collision);
                        }
                        continue;
                    }
                    if (!collision->m_rangesChanged && !other->m_rangesChanged) {
                        continue;
                    }

                    if (!DoSpheresOverlap(collision, other)) {
                        if (held) {
                            hits->Erase(resultIt);
                            RemoveResult(otherHits, collision);
                        }
                        continue;
                    }

                    Range::RangeBase *range = 0;
                    Range::RangeBase *otherRange = 0;
                    CollisionDetail *detail = 0;
                    CollisionDetail *otherDetail = 0;
                    if (collision->DetectIntersection(other, &range, &otherRange, &detail,
                                                      &otherDetail)) {
                        CollisionResult *result =
                            new CollisionResult(otherTarget, otherRange, detail, range);
                        CollisionResult *otherResult =
                            new CollisionResult(target, range, otherDetail, otherRange);
                        if (held) {
                            hits->Insert(resultIt, result);
                            hits->Erase(resultIt);
                        } else {
                            InsertResult(hits, result);
                        }
                        InsertResult(otherHits, otherResult);
                        RunAttackCallbacks(collision, other, result, otherResult, 0);
                    } else if (held) {
                        hits->Erase(resultIt);
                        RemoveResult(otherHits, collision);
                    }
                }
            }
            collision->m_rangesChanged = false;
            collision->m_wasEnabled = collision->m_enabled;
        }
    }
}

Vector3 CharaColliManager::GetHitPoint(const CollisionResult *result) {
    if (result == 0) {
        return g_zeroVector;
    }
    if (result->GetDetail() != 0) {
        return result->GetDetail()->GetPoint();
    }
    if (result->m_range != 0) {
        return result->m_range->m_position;
    }
    return g_zeroVector;
}

Vector3 CharaColliManager::GetHitNormal(const CollisionResult *result) {
    if (result == 0) {
        return g_zeroVector;
    }
    if (result->GetDetail() != 0) {
        return result->GetDetail()->GetNormal();
    }
    return Vector3(0.0f, 1.0f, 0.0f);
}

CollisionResult *CharaColliManager::FindResult(CharaColliBase *collision, CharaColliBase *other) {
    CollisionResultList &hits = collision->m_hits;
    CollisionResultIterator it;
    it = hits.Begin();
    for (; it != hits.End(); it++) {
        boost::shared_ptr<CharaColliBase> target((*it)->GetTarget());
        if (!target) {
            continue;
        }
        if (target.get() == other) {
            return *it;
        }
    }
    return 0;
}

void CharaColliManager::RunAttackCallbacks(CharaColliBase *first, CharaColliBase *second,
                                           CollisionResult *firstResult,
                                           CollisionResult *secondResult, void *payload) {
    if (g_gameState.currentStage.IsStopped()) {
        return;
    }
    /* As in the function below, both must be CharaColliBaseCharInfo objects: GetAttack reads 0x38
     * of each cast result before the null tests below. */
    CharaColliBaseCharInfo *firstColli = dynamic_cast<CharaColliBaseCharInfo *>(first);
    CharaColliBaseCharInfo *secondColli = dynamic_cast<CharaColliBaseCharInfo *>(second);
    if (firstColli->GetAttack().expired() || secondColli->GetAttack().expired()) {
        return;
    }

    boost::shared_ptr<CharaColliAttack> firstLocked = firstColli->GetAttack().lock();
    CharaColliAttack *firstAttack = firstLocked.get();
    boost::shared_ptr<CharaColliAttack> secondLocked = secondColli->GetAttack().lock();
    CharaColliAttack *secondAttack = secondLocked.get();
    if (firstColli != 0 && firstAttack != 0 && secondColli != 0 && secondAttack != 0) {
        AttackCallbackParam param;
        /* first hits second. */
        if (firstAttack->m_attackEnabled && secondAttack->m_damageEnabled &&
            !firstAttack->HasHit(secondColli->GetAttack()) &&
            !firstAttack->m_hitBeforeCallback.IsEmpty() &&
            !secondAttack->m_damageCallback.IsEmpty() &&
            firstAttack->m_strength > secondAttack->m_defense) {
            param.m_damage = firstAttack->m_damage;
            param.m_attacker = firstLocked;
            param.m_defender = secondLocked;
            param.m_attackerRange = firstResult->m_ownRange;
            /* FindResult returns null when second has no result for first, and the result is read
             * unchecked: it must exist. */
            if (secondResult == 0) {
                secondResult = FindResult(second, first);
            }
            param.m_defenderRange = secondResult->m_ownRange;
            param.m_point = GetHitPoint(firstResult);
            param.m_normal = GetHitNormal(firstResult);
            param.m_isCancelled = false;
            param.m_payload = payload;
            firstAttack->m_hitBeforeCallback(param);
            if (!param.m_isCancelled) {
                secondAttack->m_damageCallback(param);
            }
            if (!param.m_isCancelled) {
                firstAttack->m_hitAfterCallback(param);
            }
        }
        /* second hits first, seen from second's result. The original stores the two ranges as
         * above, although the attacker is second here: m_attackerRange gets first's range and
         * m_defenderRange second's. */
        if (firstAttack->m_damageEnabled && secondAttack->m_attackEnabled &&
            !secondAttack->HasHit(firstColli->GetAttack()) &&
            !secondAttack->m_hitBeforeCallback.IsEmpty() &&
            !firstAttack->m_damageCallback.IsEmpty() &&
            firstAttack->m_defense < secondAttack->m_strength) {
            param.m_damage = secondAttack->m_damage;
            param.m_attacker = secondLocked;
            param.m_defender = firstLocked;
            param.m_attackerRange = firstResult->m_ownRange;
            /* The same requirement as above: second must have a result for first. */
            if (secondResult == 0) {
                secondResult = FindResult(second, first);
            }
            param.m_defenderRange = secondResult->m_ownRange;
            param.m_point = GetHitPoint(secondResult);
            param.m_normal = GetHitNormal(secondResult);
            param.m_isCancelled = false;
            param.m_payload = payload;
            secondAttack->m_hitBeforeCallback(param);
            if (!param.m_isCancelled) {
                firstAttack->m_damageCallback(param);
            }
            if (!param.m_isCancelled) {
                secondAttack->m_hitAfterCallback(param);
            }
        }
    }
}

void CharaColliManager::RunAttackCallbacks(boost::weak_ptr<CharaColliAttack> attack,
                                           CharaColliBase *target, CollisionResult *result,
                                           void *payload) {
    if (g_gameState.currentStage.IsStopped()) {
        return;
    }
    if (attack.expired()) {
        return;
    }
    CharaColliAttack *ownAttack = attack.lock().get();
    if (ownAttack == 0) {
        return;
    }

    /* GetAttack reads the attack pointer at 0x38 of targetColli before the null test below, so
     * target must be a CharaColliBaseCharInfo; the test does not protect that read. The five
     * classes that this file creates all derive from it, and any object added elsewhere must as
     * well. */
    CharaColliBaseCharInfo *targetColli = dynamic_cast<CharaColliBaseCharInfo *>(target);
    boost::shared_ptr<CharaColliAttack> targetLocked = targetColli->GetAttack().lock();
    CharaColliAttack *targetAttack = targetLocked.get();
    if (targetColli != 0 && targetAttack != 0) {
        AttackCallbackParam param;
        /* attack hits the target. Its own range (m_attackerRange) is not known and stays unset. */
        if (ownAttack->m_attackEnabled && targetAttack->m_damageEnabled &&
            !ownAttack->HasHit(targetColli->GetAttack()) &&
            !ownAttack->m_hitBeforeCallback.IsEmpty() &&
            !targetAttack->m_damageCallback.IsEmpty() &&
            ownAttack->m_strength > targetAttack->m_defense) {
            param.m_damage = ownAttack->m_damage;
            param.m_attacker = attack;
            param.m_defender = targetLocked;
            param.m_defenderRange = result->m_range;
            param.m_point = GetHitPoint(result);
            param.m_normal = GetHitNormal(result);
            param.m_isCancelled = false;
            param.m_payload = payload;
            ownAttack->m_hitBeforeCallback(param);
            if (!param.m_isCancelled) {
                targetAttack->m_damageCallback(param);
            }
            if (!param.m_isCancelled) {
                ownAttack->m_hitAfterCallback(param);
            }
        }
        /* The target's attack hits the object of attack. The range of the object that is hit
         * (m_defenderRange), the point and the normal stay as they are. */
        if (ownAttack->m_damageEnabled && targetAttack->m_attackEnabled &&
            !targetAttack->HasHit(attack) && !targetAttack->m_hitBeforeCallback.IsEmpty() &&
            !ownAttack->m_damageCallback.IsEmpty() &&
            ownAttack->m_defense < targetAttack->m_strength) {
            param.m_damage = targetAttack->m_damage;
            param.m_attacker = targetLocked;
            param.m_defender = attack;
            param.m_attackerRange = result->m_range;
            param.m_isCancelled = false;
            param.m_payload = payload;
            targetAttack->m_hitBeforeCallback(param);
            if (!param.m_isCancelled) {
                ownAttack->m_damageCallback(param);
            }
            if (!param.m_isCancelled) {
                targetAttack->m_hitAfterCallback(param);
            }
        }
    }
}

bool CharaColliManager::IsHit(const Line *segment, boost::weak_ptr<CharaColliBase> collision,
                              CollisionHitInfo *info) {
    CharaColliBase *object;
    if (collision.expired() || (object = collision.lock().get()) == 0) {
        return false;
    }
    object->UpdateTransform();
    return object->TestLine(segment, info, 0, 0) != 0;
}

CollisionResultList *CharaColliManager::FindHits(const Line *segment, u32 group, bool withDetail,
                                                 CollisionResultList *hits, CollisionFilter filter,
                                                 std::intptr_t context,
                                                 boost::weak_ptr<CharaColliAttack> attack) {
    for (int i = 0; i < m_groupCount; i++) {
        if (m_groups[i].m_count == 0 || !m_groupTable.Test(group, i)) {
            continue;
        }
        CharaColliWeakListIterator it;
        CharaColliWeakListIterator next;
        for (it = m_groups[i].Begin(); it != m_groups[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                m_groups[i].Erase(it);
                it = next;
                continue;
            }
            CharaColliBase *collision = target.lock().get();
            it++;
            if (!collision->m_enabled) {
                continue;
            }
            if (withDetail) {
                CollisionHitInfo info;
                Range::RangeBase *range = collision->TestLine(segment, &info, filter, context);
                if (range != 0) {
                    CollisionDetail *detail = new CollisionDetail(range, info);
                    CollisionResult *result = new CollisionResult(target, range, detail, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            RunAttackCallbacks(attack, collision, result, 0);
                        }
                    }
                    hits->InsertByDistance(result);
                }
            } else {
                Range::RangeBase *range = collision->TestLine(segment, 0, 0, 0);
                if (range != 0) {
                    CollisionResult *result = new CollisionResult(target, range, 0, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            RunAttackCallbacks(attack, collision, result, 0);
                        }
                    }
                    hits->PushFront(result);
                }
            }
        }
    }
    return hits;
}

CollisionResult *CharaColliManager::FindNearestHit(const Line *segment, u32 group, bool withDetail,
                                                   CollisionFilter filter, std::intptr_t context,
                                                   boost::weak_ptr<CharaColliAttack> attack) {
    CollisionResult *result = 0;
    boost::shared_ptr<CharaColliBase> nearest;
    int i;
    Range::RangeBase *nearestRange = 0;
    CollisionHitInfo nearestInfo;
    /* Each hit shortens the segment to its point, so that later tests find only nearer hits. */
    Line ray(*segment);

    for (i = 0; i < m_groupCount; i++) {
        if (m_groups[i].m_count == 0 || !m_groupTable.Test(group, i)) {
            continue;
        }
        CharaColliWeakListIterator it;
        CharaColliWeakListIterator next;
        for (it = m_groups[i].Begin(); it != m_groups[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                m_groups[i].Erase(it);
                it = next;
                continue;
            }
            CharaColliBase *collision = target.lock().get();
            it++;
            if (!collision->m_enabled) {
                continue;
            }
            if (withDetail) {
                CollisionHitInfo info;
                Range::RangeBase *range = collision->TestLine(&ray, &info, filter, context);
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
                Range::RangeBase *range = collision->TestLine(&ray, 0, 0, 0);
                if (range != 0) {
                    nearestRange = range;
                    nearest = target.lock();
                }
            }
        }
    }

    if (nearestRange != 0) {
        if (withDetail) {
            CollisionDetail *detail = new CollisionDetail(nearestRange, nearestInfo);
            result = new CollisionResult(nearest, nearestRange, detail, 0);
        } else {
            result = new CollisionResult(nearest, nearestRange, 0, 0);
        }
        if (!attack.expired()) {
            CharaColliAttack *attacker = attack.lock().get();
            if (attacker != 0) {
                RunAttackCallbacks(attack, nearest.get(), result, 0);
            }
        }
    }
    return result;
}

bool CharaColliManager::IsHit(const Sphere *sphere, boost::weak_ptr<CharaColliBase> collision,
                              CollisionHitInfo *info) {
    CharaColliBase *object;
    if (collision.expired() || (object = collision.lock().get()) == 0) {
        return false;
    }
    if (!object->m_enabled) {
        return false;
    }
    object->UpdateTransform();
    return object->TestSphere(sphere, info, 0, 0) != 0;
}

CollisionResultList *CharaColliManager::FindHits(const Sphere *sphere, u32 group, bool withDetail,
                                                 CollisionResultList *hits, CollisionFilter filter,
                                                 std::intptr_t context,
                                                 boost::weak_ptr<CharaColliAttack> attack) {
    for (int i = 0; i < m_groupCount; i++) {
        if (m_groups[i].m_count == 0 || !m_groupTable.Test(group, i)) {
            continue;
        }
        CharaColliWeakListIterator it;
        CharaColliWeakListIterator next;
        for (it = m_groups[i].Begin(); it != m_groups[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                m_groups[i].Erase(it);
                it = next;
                continue;
            }
            CharaColliBase *collision = target.lock().get();
            it++;
            if (!collision->m_enabled) {
                continue;
            }
            if (withDetail) {
                CollisionHitInfo info;
                Range::RangeBase *range = collision->TestSphere(sphere, &info, filter, context);
                if (range != 0) {
                    CollisionDetail *detail = new CollisionDetail(range, info);
                    CollisionResult *result = new CollisionResult(target, range, detail, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            RunAttackCallbacks(attack, collision, result, 0);
                        }
                    }
                    hits->InsertByDistance(result);
                }
            } else {
                Range::RangeBase *range = collision->TestSphere(sphere, 0, 0, 0);
                if (range != 0) {
                    CollisionResult *result = new CollisionResult(target, range, 0, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            RunAttackCallbacks(attack, collision, result, 0);
                        }
                    }
                    hits->PushFront(result);
                }
            }
        }
    }
    return hits;
}

CollisionResultList *CharaColliManager::FindHitsAlongMotion(
    const Sphere *sphere, Vector3 *motion, u32 group, bool withDetail, CollisionResultList *hits,
    CollisionFilter filter, std::intptr_t context, boost::weak_ptr<CharaColliAttack> attack,
    CollisionResultList *previous) {
    /* Once the sphere does not move, the objects are tested in place. That is so from the start
     * when the sphere already overlaps what the first of the given results hit. */
    bool stationary = false;
    if (hits != 0 && withDetail) {
        CollisionResultIterator first(hits->Begin());
        CollisionDetail *firstDetail = (*first)->GetDetail();
        if (firstDetail != 0 && firstDetail->GetContact() == COLLISION_CONTACT_OVERLAPPING) {
            stationary = true;
        }
    }

    for (int i = 0; i < m_groupCount; i++) {
        if (m_groups[i].m_count == 0 || !m_groupTable.Test(group, i)) {
            continue;
        }
        CharaColliWeakListIterator it;
        CharaColliWeakListIterator next;
        for (it = m_groups[i].Begin(); it != m_groups[i].End();) {
            boost::weak_ptr<CharaColliBase> target(*it);
            if (target.expired()) {
                next = it;
                next++;
                m_groups[i].Erase(it);
                it = next;
                continue;
            }
            CharaColliBase *collision = target.lock().get();
            it++;
            if (!collision->m_enabled) {
                continue;
            }

            /* Skip the objects that previous already holds. */
            if (previous != 0) {
                bool found = false;
                CollisionResultIterator hit;
                hit = previous->Begin();
                for (; hit != previous->End(); hit++) {
                    if ((*hit)->GetTarget().expired()) {
                        continue;
                    }
                    boost::shared_ptr<CharaColliBase> held((*hit)->GetTarget());
                    if (held.get() == collision) {
                        found = true;
                        break;
                    }
                }
                if (found) {
                    continue;
                }
            }

            if (withDetail) {
                CollisionHitInfo info;
                Range::RangeBase *range;
                if (stationary) {
                    range = collision->TestSphere(sphere, &info, filter, context);
                } else {
                    range = collision->SweepSphere(sphere, motion, &info, filter, context);
                }
                if (range != 0) {
                    if (!stationary && motion->LengthSquared() == 0.0f) {
                        stationary = true;
                        if (hits != 0) {
                            delete hits;
                            hits = 0;
                        }
                    }
                    CollisionDetail *detail =
                        new CollisionDetail(range, motion->LengthSquared(), info);
                    CollisionResult *result = new CollisionResult(target, range, detail, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            RunAttackCallbacks(attack, collision, result, 0);
                        }
                    }
                    hits->InsertNearest(result);
                }
            } else {
                Range::RangeBase *range;
                if (stationary) {
                    range = collision->TestSphere(sphere, 0, 0, 0);
                } else {
                    range = collision->SweepSphere(sphere, motion, 0, 0, 0);
                }
                if (range != 0) {
                    if (!stationary && motion->LengthSquared() == 0.0f) {
                        stationary = true;
                        if (hits != 0) {
                            delete hits;
                            hits = 0;
                        }
                    }
                    CollisionResult *result = new CollisionResult(target, range, 0, 0);
                    if (hits == 0) {
                        hits = new CollisionResultList();
                    }
                    if (!attack.expired()) {
                        CharaColliAttack *attacker = attack.lock().get();
                        if (attacker != 0) {
                            RunAttackCallbacks(attack, collision, result, 0);
                        }
                    }
                    hits->PushFront(result);
                }
            }
        }
    }
    return hits;
}

void CharaColliManager::Add(boost::shared_ptr<CharaColliBase> collision) {
    CharaColliBase *object = collision.get();
    m_groups[object->m_group].PushFront(collision);
}

void CharaColliManager::Remove(CharaColliBase *collision) {
    CharaColliWeakListIterator it;
    /* Drop the object and the expired ones from the list of its group. */
    int group = collision->m_group;
    CharaColliWeakListIterator next;
    for (it = m_groups[group].Begin(); it != m_groups[group].End(); it = next) {
        next = it;
        next++;
        if ((*it).expired()) {
            m_groups[group].Erase(it);
        } else if ((*it).lock().get() == collision) {
            m_groups[group].Erase(it);
        }
    }

    /* Drop the results for the object and for expired ones from the objects of the groups that
     * collide with its group. */
    for (int i = 0; i < m_groupCount; i++) {
        if (m_groups[i].m_count == 0 || !m_groupTable.Test(group, i)) {
            continue;
        }
        CollisionResultIterator hit;
        CollisionResultIterator nextHit;
        for (it = m_groups[i].Begin(); it != m_groups[i].End(); it = next) {
            next = it;
            next++;
            if ((*it).expired()) {
                m_groups[i].Erase(it);
                continue;
            }
            CharaColliBase *other = (*it).lock().get();
            if (other == 0) {
                continue;
            }
            if (other != 0) {
                CollisionResultList *hits = &other->m_hits;
                for (hit = hits->Begin(); hit != hits->End(); hit = nextHit) {
                    nextHit = hit;
                    nextHit++;
                    if ((*hit)->GetTarget().expired()) {
                        hits->Erase(hit);
                    } else if ((*hit)->GetTarget().lock().get() == collision) {
                        hits->Erase(hit);
                    }
                }
            }
        }
    }
}

void CharaColliManager::DrawDebug() {
    for (int i = 0; i < m_groupCount; i++) {
        CharaColliWeakListIterator it;
        for (it = m_groups[i].Begin(); it != m_groups[i].End(); it++) {
            (*it).lock()->DrawDebug();
        }
    }
}

boost::weak_ptr<CharInfo> CharaColliManager::GetOwner(boost::weak_ptr<CharaColliBase> collision) {
    CharaColliBase *object;
    if (collision.expired() || (object = collision.lock().get()) == 0) {
        return g_noOwner;
    }
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(object);
    if (colli != 0) {
        return colli->GetOwner();
    }
    return g_noOwner;
}

boost::weak_ptr<CharaColliAttack>
CharaColliManager::CreateAttack(boost::shared_ptr<CharaColliBase> collision) {
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(collision.get());
    if (colli != 0) {
        boost::shared_ptr<CharaColliAttack> attack(new CharaColliAttack());
        colli->m_attack = attack;
        attack->m_collision = collision;
        attack->m_owner = colli->m_owner;
        return attack;
    }
    return g_noAttack;
}

boost::weak_ptr<CharaColliAttack>
CharaColliManager::GetAttack(boost::shared_ptr<CharaColliBase> collision) {
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(collision.get());
    if (colli != 0) {
        return colli->m_attack;
    }
    return g_noAttack;
}

bool CharaColliManager::SetDamageCallback(boost::weak_ptr<CharaColliAttack> attack,
                                          AttackLevel defense, AttackCallback callback) {
    boost::shared_ptr<CharaColliAttack> locked = attack.lock();
    CharaColliAttack *object = locked.get();
    if (object == 0) {
        return false;
    }
    object->m_damageEnabled = true;
    object->m_defense = defense;
    object->m_damageCallback = callback;
    return true;
}

void CharaColliManager::RunAttackCallbacks(boost::weak_ptr<CharaColliAttack> attack,
                                           CollisionResultList *hits, void *payload) {
    CollisionResultIterator it;

    for (it = hits->Begin(); it != hits->End(); it++) {
        RunAttackCallbacks(attack, *it, payload);
    }
}

void CharaColliManager::RunAttackCallbacks(boost::weak_ptr<CharaColliAttack> attack,
                                           CollisionResult *result, void *payload) {
    boost::shared_ptr<CharaColliBase> target = result->GetTarget().lock();
    CharaColliBase *object = target.get();
    if (object == 0) {
        return;
    }
    /* The original tests the pointer a second time (USA (GUPE8P) 0x800C413C). */
    if (target) {
        RunAttackCallbacks(attack, object, result, payload);
    }
}

bool CharaColliManager::HasDamageCallback(CollisionResult *result) {
    boost::weak_ptr<CharaColliBase> target = result->GetTarget();
    if (!target.expired()) {
        boost::shared_ptr<CharaColliBase> collision(target);
        if (collision) {
            boost::weak_ptr<CharaColliAttack> attack = GetAttack(collision);
            if (!attack.expired()) {
                boost::shared_ptr<CharaColliAttack> locked(attack);
                if (locked) {
                    return !locked->m_damageCallback.IsEmpty();
                }
            }
        }
    }
    return false;
}

/* Matching workaround: an inferred function (name inferred). The original contains it only expanded
 * into CharaColliManager::Update. The compiler generates the functions of a file from the last
 * definition to the first and adds their constants to .sdata2 in that order. There 0.0001 stands
 * before the 0.0 and 1.0 of FindHitsAlongMotion, although only CharaColliManager::Update, which
 * comes later, uses it. So a function defined after FindHitsAlongMotion used it as well, and the
 * linker removed that function because nothing calls it. Revisit if a build that still contains it
 * is found. */
bool CharaColliManager::DoSpheresOverlap(CharaColliBase *collision, CharaColliBase *other) {
    float reach = collision->GetBoundingRadius() + other->GetBoundingRadius() + 0.0001f;
    return DistanceSquared(*collision->GetPosition(), *other->GetPosition()) <= reach * reach;
}

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA
