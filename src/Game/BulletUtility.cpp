/* The motion and the attack object with which a bullet starts, and the tests of what it hits. File
 * name inferred from the alphabetical link order of the North American Xbox release (see
 * Game/Weapon.cpp), where the file follows BulletSatelliteLaser.cpp (0x27BD60), and from
 * Game/WeaponUtility.cpp, its counterpart for the weapons. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/BulletBase.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/Singleton.h"
#include "Game/AttackWeakList.h"
#include "Game/Bullet.h"
#include "Game/BulletHit.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/CharaColliManager.h"
#include "Game/fn_8040_vector_types.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

/* Unchecked contract: record->context is passed as an int * pointing to the CharInfo::m_userID of
 * the owners to ignore (or -1 to accept all owners). */
extern "C" bool fn_8005B5A0(const UnkProbeFilterRecord *record) {
    int *userID = reinterpret_cast<int *>(record->context);
    if ((record->flags & 0xC0018) != 0) {
        return false;
    }
    if (record->target != 0) {
        CharaColliBaseCharInfo *info = dynamic_cast<CharaColliBaseCharInfo *>(record->target);
        if (info != 0) {
            boost::shared_ptr<CharInfo> charInfo = info->GetOwner().lock();
            if (charInfo.get() != 0) {
                int id = *userID;
                if (id != -1 && id == charInfo->GetUserID()) {
                    return false;
                }
            }
        }
    }
    return true;
}

extern "C" Weapon::Bullet::BulletHit fn_8005B490(const Weapon::Bullet::BulletParam &params,
                                                 int group) {
    if (params.m_owner.expired()) {
        return Weapon::Bullet::BulletHit(false);
    }

    boost::shared_ptr<CharInfo> owner = params.m_owner.lock();
    Vector3 dir = params.m_direction.Normalized();
    float dist = Dot(params.m_position - owner->m_position, dir);
    Vector3 start = params.m_position - dir * dist;
    return fn_8005B2F0(group, &start, &params.m_position, params.m_owner.lock()->GetUserID());
}

extern "C" Weapon::Bullet::BulletHit fn_8005B2F0(int group, const Vector3 *start,
                                                 const Vector3 *end, int userID) {
    Line segment(*start, *end);
    /* The original emits both stores (USA (GUPE8P) 0x8005B334); MWCC keeps the first store because
     * &context is passed to fn_80021FE4. */
    int context = -1;
    context = userID;
    CollisionResultList *hits = ProbeWorldSingleton::Instance()->fn_80021FE4(
        &segment, 3, group, fn_8005B5A0, reinterpret_cast<std::intptr_t>(&context));
    if (hits != 0) {
        Weapon::Bullet::BulletHit result(false);
        for (UnkProbeIterator_80027374 it(hits->Begin()); it != hits->End(); it++) {
            CollisionResult *node = *it;
            UnkProbeHit_8001E9BC *hit = node->GetHit();
            result.m_position = hit->GetPoint();
            result.m_normal = hit->GetNormal();
            result.m_movement = *end - *start;
            result.m_rangeAttr = node->GetRangeAttr();
            result.m_rangeKind = node->GetRangeKind();
            if (CharaColliManagerSingleton::Instance()->HasDamageCallback(node)) {
                result.m_isHit = true;
                result.m_isSurface = false;
            } else {
                result.m_isHit = true;
                result.m_isSurface = true;
            }
            /* Both branches set m_isHit, so the loop always breaks on the first hit (matches USA
             * (GUPE8P) 0x8005B3F8..0x8005B418). */
            if (result.m_isHit) {
                break;
            }
        }
        delete hits;
        return result;
    }
    return Weapon::Bullet::BulletHit(false);
}

extern "C" Weapon::Bullet::BulletHit
fn_8005B1F8(const Weapon::Bullet::BulletParam &params, int group,
            const boost::shared_ptr<CharaColliAttack> &attack) {
    if (params.m_owner.expired()) {
        return Weapon::Bullet::BulletHit(false);
    }

    boost::shared_ptr<CharInfo> owner = params.m_owner.lock();
    Vector3 dir = params.m_direction.Normalized();
    float dist = Dot(params.m_position - owner->m_position, dir);
    Vector3 start = params.m_position - dir * dist;
    return fn_8005AFE4(group, &start, &params.m_position, attack);
}

extern "C" Weapon::Bullet::BulletHit
fn_8005AFE4(int group, const Vector3 *start, const Vector3 *end,
            const boost::shared_ptr<CharaColliAttack> &attack) {
    Line segment(*start, *end);
    int context = -1;
    if (attack.get() != 0 && !attack->m_owner.expired()) {
        context = attack->m_owner.lock()->GetUserID();
    }
    CollisionResultList *hits = ProbeWorldSingleton::Instance()->fn_80021FE4(
        &segment, 3, group, fn_8005B5A0, reinterpret_cast<std::intptr_t>(&context));
    if (hits != 0) {
        Weapon::Bullet::BulletHit result(false);
        for (UnkProbeIterator_80027374 it(hits->Begin()); it != hits->End(); it++) {
            CollisionResult *node = *it;
            UnkProbeHit_8001E9BC *hit = node->GetHit();
            result.m_position = hit->GetPoint();
            result.m_normal = hit->GetNormal();
            result.m_movement = *end - *start;
            result.m_rangeAttr = node->GetRangeAttr();
            result.m_rangeKind = node->GetRangeKind();
            CharaColliManager *manager = CharaColliManagerSingleton::Instance();
            if (attack.get() != 0 && manager->HasDamageCallback(node)) {
                manager->RunAttackCallbacks(attack, node, &result);
                result.m_isSurface = false;
            } else {
                result.m_isHit = true;
                result.m_isSurface = true;
            }
            /* Continue if the callback leaves the hit flag clear. */
            if (result.m_isHit) {
                break;
            }
        }
        delete hits;
        return result;
    }
    return Weapon::Bullet::BulletHit(false);
}

extern "C" Weapon::Bullet::BulletHit fn_8005A9D0(int group, const Vector3 *start,
                                                 const Vector3 *end,
                                                 const boost::shared_ptr<CharaColliAttack> &attack,
                                                 bool stopAtHit) {
    Line segment(*start, *end);
    int context = -1;
    if (attack.get() != 0 && !attack->m_owner.expired()) {
        context = attack->m_owner.lock()->GetUserID();
    }
    UnkWorld_80020D40 *probeWorld = ProbeWorldSingleton::Instance();
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    CollisionResultList *hits = probeWorld->fn_80021FE4(&segment, 3, group, fn_8005B5A0,
                                                        reinterpret_cast<std::intptr_t>(&context));
    if (hits != 0) {
        Weapon::Bullet::BulletHit result(false);
        for (UnkProbeIterator_80027374 it(hits->Begin()); it != hits->End(); it++) {
            CollisionResult *node = *it;
            UnkProbeHit_8001E9BC *hit = node->GetHit();
            boost::shared_ptr<CharInfo> hitCharInfo;
            result.m_isSurface = true;
            boost::shared_ptr<CharaColliBase> colliBase = node->GetTarget().lock();
            if (colliBase.get() != 0) {
                boost::shared_ptr<CharaColliBaseCharInfo> colliInfo =
                    boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(colliBase);
                boost::weak_ptr<CharaColliAttack> targetAttack = colliInfo->GetAttack();
                hitCharInfo = colliInfo->GetOwner().lock();
                if (attack.get() != 0 && !targetAttack.expired() && attack->HasHit(targetAttack)) {
                    continue;
                }
                if (manager->HasDamageCallback(node)) {
                    result.m_isSurface = false;
                }
            }
            result.m_isHit = false;
            result.m_position = hit->GetPoint();
            result.m_normal = hit->GetNormal();
            result.m_movement = *end - *start;
            result.m_rangeAttr = node->GetRangeAttr();
            result.m_rangeKind = node->GetRangeKind();
            result.m_charInfo = hitCharInfo;
            if (result.m_isSurface) {
                result.m_isHit = true;
            } else if (attack.get() != 0) {
                manager->RunAttackCallbacks(attack, node, &result);
                if (stopAtHit) {
                    result.m_isHit = true;
                }
            }
            if (result.m_isHit) {
                if (colliBase.get() != 0) {
                    result.m_position -= result.m_movement.Normalized() * MetersToUnits(0.01f);
                }
                break;
            }
        }
        delete hits;
        return result;
    }
    return Weapon::Bullet::BulletHit(false);
}

extern "C" boost::shared_ptr<CharaColliAttack>
fn_8005A300(int arg0, boost::weak_ptr<CharInfo> owner, AttackCallback hitBeforeCallback,
            AttackCallback hitAfterCallback, float damage) {
    boost::shared_ptr<CharaColliAttack> attack =
        boost::shared_ptr<CharaColliAttack>(new CharaColliAttack());

    if (attack.get() != 0) {
        attack->SetAttack(ATTACK_LEVEL_5, damage, ATTACK_KIND_BULLET, hitBeforeCallback,
                          hitAfterCallback);
        attack->m_owner = owner;
    }

    return attack;
}

extern "C" Weapon::Bullet::BulletPosition fn_8005A228(const Weapon::Bullet::BulletParam &params,
                                                      float speed) {
    float proj = Dot(params.m_shooterVelocity, params.m_direction.Normalized());
    float bonus = 0.0f;
    if (proj > bonus) {
        bonus = proj;
    }
    return Weapon::Bullet::BulletPosition(params.m_position,
                                          params.m_direction.Normalized() * (speed + bonus),
                                          UnkRotation3(ForwardToAngles(-params.m_direction), 0.0f));
}
