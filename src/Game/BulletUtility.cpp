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

extern "C" UnkResult_80051B58 fn_8005B490(const UnkParams_80051D10 &params, int group) {
    if (params.m_owner.expired()) {
        return UnkResult_80051B58(false);
    }

    boost::shared_ptr<CharInfo> owner = params.m_owner.lock();
    Vector3 dir = params.field_0x1C.Normalized();
    float dist = Dot(params.field_0x10 - owner->m_position, dir);
    Vector3 start = params.field_0x10 - dir * dist;
    return fn_8005B2F0(group, &start, &params.field_0x10, params.m_owner.lock()->GetUserID());
}

extern "C" UnkResult_80051B58 fn_8005B2F0(int group, const Vector3 *start, const Vector3 *end,
                                          int userID) {
    Line segment(*start, *end);
    /* The original emits both stores (USA (GUPE8P) 0x8005B334); MWCC keeps the first store because
     * &context is passed to fn_80021FE4. */
    int context = -1;
    context = userID;
    CollisionResultList *hits = ProbeWorldSingleton::Instance()->fn_80021FE4(
        &segment, 3, group, fn_8005B5A0, reinterpret_cast<std::intptr_t>(&context));
    if (hits != 0) {
        UnkResult_80051B58 result(false);
        for (UnkProbeIterator_80027374 it(hits->Begin()); it != hits->End(); it++) {
            CollisionResult *node = *it;
            UnkProbeHit_8001E9BC *hit = node->GetHit();
            result.field_0x0 = hit->GetPoint();
            result.field_0xC = hit->GetNormal();
            result.field_0x18 = *end - *start;
            result.field_0x2C = node->GetRangeAttr();
            result.field_0x30 = node->GetRangeKind();
            if (CharaColliManagerSingleton::Instance()->HasDamageCallback(node)) {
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

extern "C" UnkResult_80051B58 fn_8005B1F8(const UnkParams_80051D10 &params, int group,
                                          const boost::shared_ptr<CharaColliAttack> &attack) {
    if (params.m_owner.expired()) {
        return UnkResult_80051B58(false);
    }

    boost::shared_ptr<CharInfo> owner = params.m_owner.lock();
    Vector3 dir = params.field_0x1C.Normalized();
    float dist = Dot(params.field_0x10 - owner->m_position, dir);
    Vector3 start = params.field_0x10 - dir * dist;
    return fn_8005AFE4(group, &start, &params.field_0x10, attack);
}

extern "C" UnkResult_80051B58 fn_8005AFE4(int group, const Vector3 *start, const Vector3 *end,
                                          const boost::shared_ptr<CharaColliAttack> &attack) {
    Line segment(*start, *end);
    int context = -1;
    if (attack.get() != 0 && !attack->m_owner.expired()) {
        context = attack->m_owner.lock()->GetUserID();
    }
    CollisionResultList *hits = ProbeWorldSingleton::Instance()->fn_80021FE4(
        &segment, 3, group, fn_8005B5A0, reinterpret_cast<std::intptr_t>(&context));
    if (hits != 0) {
        UnkResult_80051B58 result(false);
        for (UnkProbeIterator_80027374 it(hits->Begin()); it != hits->End(); it++) {
            CollisionResult *node = *it;
            UnkProbeHit_8001E9BC *hit = node->GetHit();
            result.field_0x0 = hit->GetPoint();
            result.field_0xC = hit->GetNormal();
            result.field_0x18 = *end - *start;
            result.field_0x2C = node->GetRangeAttr();
            result.field_0x30 = node->GetRangeKind();
            CharaColliManager *manager = CharaColliManagerSingleton::Instance();
            if (attack.get() != 0 && manager->HasDamageCallback(node)) {
                manager->RunAttackCallbacks(attack, node, &result);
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

extern "C" UnkResult_80051B58 fn_8005A9D0(int group, const Vector3 *start, const Vector3 *end,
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
        UnkResult_80051B58 result(false);
        for (UnkProbeIterator_80027374 it(hits->Begin()); it != hits->End(); it++) {
            CollisionResult *node = *it;
            UnkProbeHit_8001E9BC *hit = node->GetHit();
            boost::shared_ptr<CharInfo> hitCharInfo;
            result.field_0x35 = 1;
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
                    result.field_0x35 = 0;
                }
            }
            result.field_0x34 = 0;
            result.field_0x0 = hit->GetPoint();
            result.field_0xC = hit->GetNormal();
            result.field_0x18 = *end - *start;
            result.field_0x2C = node->GetRangeAttr();
            result.field_0x30 = node->GetRangeKind();
            result.field_0x24 = hitCharInfo;
            if (result.field_0x35 != 0) {
                result.field_0x34 = 1;
            } else if (attack.get() != 0) {
                manager->RunAttackCallbacks(attack, node, &result);
                if (stopAtHit) {
                    result.field_0x34 = 1;
                }
            }
            if (result.field_0x34 != 0) {
                if (colliBase.get() != 0) {
                    result.field_0x0 -= result.field_0x18.Normalized() * MetersToUnits(0.01f);
                }
                break;
            }
        }
        delete hits;
        return result;
    }
    return UnkResult_80051B58(false);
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

extern "C" Weapon::Bullet::BulletPosition fn_8005A228(const UnkParams_80051D10 &params,
                                                      float speed) {
    float proj = Dot(params.field_0x28, params.field_0x1C.Normalized());
    float bonus = 0.0f;
    if (proj > bonus) {
        bonus = proj;
    }
    return Weapon::Bullet::BulletPosition(params.field_0x10,
                                          params.field_0x1C.Normalized() * (speed + bonus),
                                          UnkRotation3(ForwardToAngles(-params.field_0x1C), 0.0f));
}
