/* Vehicle collision sweep: VehicleCharaColli, which sweeps a vehicle's collision sphere through
 * the world (USA (GUPE8P) 0x803334F0-0x80334480; file name and translation unit boundary inferred
 * from the class, the player's versions in Game/PlayerCharaColli.cpp, and the North American Xbox
 * release, where SweepSphere starts at 0x24E780 and ResolveOverlap at 0x24F430, confirmed by calls
 * at 0x24F975 and 0x24FA3D, separate from CharaColliMovePose::Sample at 0x157040). The names of
 * the helpers in the unnamed namespace are inferred from the player's versions. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/MetersToUnits.h"
#include "Game/VehicleCharaColli.h"

#include "Game/CharInfo.h"
#include "Game/CharaColliBase.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharaColliMoveRecord.h"
#include "Game/NearZero.h"
#include "Game/RangeBase.h"
#include "Game/CollisionManager.h"
#include "Game/CharaColliManager.h"
#include "Game/VehicleCollision.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResultIterator;

namespace {

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;
using SonicteamUSA::System::Range::RangeBase;

/* What the queries pass to FilterCallback (name inferred; constructor at USA (GUPE8P) 0x80333AE4,
 * destructor 0x80333A88). */
struct CollisionFilterParam {
    /* 0x00 */ boost::weak_ptr<CharInfo> driver;
    /* 0x08 */ u32 mask;
    /* 0x0C */ CharaColliList ignored;
};
CHECK_SIZEOF(CollisionFilterParam, 0x18);

/* How far a hit pushes the sphere out, and the sphere's radius (names inferred). */
static const float s_depeneMargin = MetersToUnits(0.002f);
static const float s_sphereRadius = MetersToUnits(0.7f);

/* Accepts what has one of the flags in mask, unless it belongs to the vehicle's driver or is one of
 * the ignored objects. */
static bool FilterCallback(const CollisionFilterRecord *record) {
    const CollisionFilterParam *param =
        reinterpret_cast<const CollisionFilterParam *>(record->context);
    if (record->target != NULL) {
        if (!param->driver.expired()) {
            CharaColliBaseCharInfo *colliInfo =
                dynamic_cast<CharaColliBaseCharInfo *>(record->target);
            if (colliInfo != NULL && colliInfo->GetOwner().lock() == param->driver.lock()) {
                return false;
            }
        }
        for (CharaColliList::const_iterator it = param->ignored.begin(); it != param->ignored.end();
             it++) {
            if (record->target == it->get()) {
                return false;
            }
        }
    }
    return (record->flags & param->mask) != 0;
}

/* Moves a sphere of radius s_sphereRadius from *position along *motion, sliding along what it
 * meets, in passes that each probe the remaining motion. maxSteps counts hits and is checked only
 * between passes, so one pass can take the count past it. A surface that faces against the
 * motion takes the motion's perpendicular part; a steep one (within 5 degrees of vertical) pushes
 * the vehicle back along the wall instead. Surfaces whose normal is within 55 degrees of up count
 * as ground. *outNormal is cleared for each pass with hits and receives the normalized sum of that
 * pass's ground normals, or (0, 1, 0) when the last such pass had none; the last ground's
 * character, if any, is stored in outMoveRecord. Returns whether any pass met ground, so the
 * result can be true while *outNormal points up and the final position is off the ground. */
static bool SweepSphere(Vector3 *outNormal, Vehicle::TVehicleBase *vehicle, Vector3 *position,
                        Vector3 *motion, CollisionEffect *effect,
                        CharaColliMoveRecord *outMoveRecord, const CharaColliList *ignored,
                        int maxSteps) {
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    CollisionResultList *hits;
    CollisionResultList *prevHits = NULL;
    Sphere sphere(position, s_sphereRadius);
    Vector3 curMotion(*motion);
    int group = CULLING_GROUP_1;
    u32 groundAttr = 0;
    u32 groundKind = 0;
    CollisionFilterParam filterParam;
    filterParam.mask = 0x3A93;
    if (vehicle != NULL) {
        boost::shared_ptr<CharaColliBase> colli;
        colli = vehicle->GetRideColli();
        if (colli) {
            filterParam.ignored.push_back(colli);
        }
        colli = vehicle->GetHitColli();
        if (colli) {
            filterParam.ignored.push_back(colli);
        }
        if (ignored != NULL) {
            filterParam.ignored.insert(filterParam.ignored.end(), ignored->begin(), ignored->end());
        }
        filterParam.driver = vehicle->GetDriver();
        if (vehicle->m_vehicleFlags.Test(Vehicle::TVehicleBase::FLAG_DRIVEN)) {
            group = CULLING_GROUP_PLAYER;
        }
    }

    float normalCount = 0.0f;
    Vector3 groundPoint;
    bool onGround = false;
    bool keepGoing;
    do {
        keepGoing = false;
        Vector3 stepMotion(curMotion);
        hits = collisionManager->FindHitsAlongMotion(
            &sphere, &curMotion, COLLISION_QUERY_ALL, group, prevHits, FilterCallback,
            reinterpret_cast<std::intptr_t>(&filterParam), false);
        if (prevHits != NULL) {
            delete prevHits;
            prevHits = NULL;
        }
        sphere.center += curMotion;
        if (hits != NULL) {
            if (outMoveRecord != NULL) {
                outMoveRecord->ClearTarget();
            }
            outNormal->Clear();
            normalCount = 0.0f;
            Vector3 slideMotion(stepMotion - curMotion);
            Vector3 pushSum;
            pushSum.x = 0.0f;
            pushSum.y = 0.0f;
            pushSum.z = 0.0f;
            float pushCount = 0.0f;
            for (CollisionResultIterator it(hits->Begin()); it != hits->End(); it++) {
                CollisionResult *node = *it;
                CollisionDetail *detail = node->GetDetail();
                Vector3 hitNormal(detail->GetNormal());
                float dot = Dot(hitNormal, slideMotion);
                if (dot <= 0.0f) {
                    slideMotion -= dot * hitNormal;
                }
                if (Dot(hitNormal, *motion) <= 0.0f) {
                    Vector3 along;
                    Vector3 perpendicular;
                    SplitVector(&along, &perpendicular, *motion, hitNormal);
                    if (vehicle != NULL) {
                        Vehicle::CollisionEventArgs args;
                        args.result = node;
                        vehicle->OnCollision(args);
                    }
                    if (!IsNearZero(perpendicular) && Dot(perpendicular, *motion) <= 0.0f) {
                        motion->Clear();
                    } else {
                        float upDot = Dot(hitNormal, Vector3(0.0f, 1.0f, 0.0f));
                        if (std::fabs(upDot) < 0.087155744f) {
                            /* A wall: push back along it, harder the more the motion ran into
                             * it. */
                            float alignment = Dot(motion->Normalized(), along.Normalized());
                            float halfAlignment = 0.5f * alignment;
                            Vector3 pushBack(-along * (1.0f + halfAlignment));
                            *motion += pushBack;
                        } else {
                            *motion = perpendicular;
                            if (upDot > 0.57357645f) {
                                *outNormal += hitNormal;
                                normalCount += 1.0f;
                                groundPoint = detail->GetPoint();
                                groundAttr = node->GetRangeAttr();
                                groundKind = node->GetSurfaceKind();
                                onGround = true;
                                boost::shared_ptr<CharaColliBase> colliBase =
                                    node->GetTarget().lock();
                                boost::weak_ptr<CharInfo> hitCharInfo;
                                if (colliBase) {
                                    boost::shared_ptr<CharaColliBaseCharInfo> colliCharInfo =
                                        boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(
                                            colliBase);
                                    /* The original assumes that a live ground collider is a
                                     * CharaColliBaseCharInfo: GetOwner reads the owner
                                     * through the cast's result without a null check. */
                                    hitCharInfo = colliCharInfo->GetOwner();
                                    if (outMoveRecord != NULL && !hitCharInfo.expired()) {
                                        outMoveRecord->Set(hitCharInfo, node->GetTarget(),
                                                           node->m_range);
                                    }
                                }
                            }
                        }
                    }
                }
                sphere.center += hitNormal * s_depeneMargin;
                if (detail->GetContact() == COLLISION_CONTACT_OVERLAPPING) {
                    Vector3 diff(sphere.center - detail->GetPoint());
                    float proj = Dot(diff, hitNormal);
                    if (proj >= 0.0f && diff.LengthSquared() < sphere.radius * sphere.radius) {
                        Vector3 push(hitNormal * (sphere.radius - proj));
                        sphere.center += push;
                        pushSum += push;
                        pushCount += 1.0f;
                    }
                }
                maxSteps--;
            }
            if (pushCount > 1.0f) {
                Vector3 avgPush(pushSum * (1.0f / pushCount));
                sphere.center -= avgPush;
            }
            if (slideMotion.LengthSquared() > 0.001f) {
                keepGoing = true;
                curMotion = slideMotion;
            }
        }
        if (keepGoing) {
            prevHits = hits;
            hits = NULL;
        }
    } while (keepGoing && maxSteps > 0);

    if (hits != NULL) {
        delete hits;
    }
    if (prevHits != NULL) {
        delete prevHits;
    }
    if (normalCount >= 1.0f) {
        outNormal->Normalize();
        if (effect != NULL) {
            effect->PlayContinuous(&groundPoint, outNormal, groundAttr, groundKind);
        }
    } else {
        *outNormal = Vector3(0.0f, 1.0f, 0.0f);
    }
    *position = sphere.center;
    return onGround;
}

/* Returns position moved out of the surfaces that a sphere of the given radius overlaps, in up to
 * three passes, as the player's version does. up is not read. */
static Vector3 ResolveOverlap(const Vector3 *position, const Vector3 &up, float radius) {
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    CollisionFilterParam filterParam;
    filterParam.mask = 0x3A93;

    Vector3 pos(*position);
    float probeRadius = radius;
    probeRadius += 1.0f;
    float pushRadius = radius + s_depeneMargin;
    for (int i = 3; i > 0; i--) {
        CollisionResultList extraHits;
        Sphere sphere(&pos, probeRadius);
        CollisionResultList *hits = collisionManager->FindHits(
            &sphere, COLLISION_QUERY_LAND, CULLING_GROUP_PLAYER, FilterCallback,
            reinterpret_cast<std::intptr_t>(&filterParam), &extraHits);
        if (hits != NULL) {
            CollisionDetail *detail = hits->GetFirst()->GetDetail();
            if (detail->GetDistance() < radius) {
                pos = detail->GetPoint() + detail->GetNormal() * pushRadius;
                delete hits;
                extraHits.Clear();
                continue;
            }
            delete hits;
        }
        bool done = true;
        for (CollisionResultIterator it(extraHits.Begin()); it != extraHits.End(); it++) {
            CollisionDetail *detail = (*it)->GetDetail();
            Line seg;
            seg.start = pos;
            seg.end = detail->GetPoint();
            CollisionResult *ray = collisionManager->FindNearestHit(
                &seg, COLLISION_QUERY_LAND, CULLING_GROUP_PLAYER, FilterCallback,
                reinterpret_cast<std::intptr_t>(&filterParam));
            if (ray != NULL) {
                delete ray;
            } else {
                pos = detail->GetPoint() + detail->GetNormal() * pushRadius;
                done = false;
                break;
            }
        }
        extraHits.Clear();
        if (done) {
            break;
        }
    }
    return pos;
}

} // namespace

VehicleCharaColli::VehicleCharaColli(Vehicle::TVehicleBase *vehicle) : m_vehicle(vehicle) {
    field_0x0.Clear();
    m_groundNormal = Vector3(0.0f, 1.0f, 0.0f);
    m_effectEnabled = false;
}

VehicleCharaColli::~VehicleCharaColli() {}

void VehicleCharaColli::UpdateEffect(float dt) {
    m_effect.Update(dt);
}

void VehicleCharaColli::SetEffectEnabled(bool enabled) {
    m_effectEnabled = enabled;
}

bool VehicleCharaColli::Move(Vector3 *position, Vector3 *movement, bool checkLanding,
                             const CharaColliList *ignored) {
    CharaColliMoveRecord record;
    Vector3 start(*position);
    bool onGround = SweepSphere(&m_groundNormal, m_vehicle, position, movement,
                                m_effectEnabled ? &m_effect : NULL, &record, ignored, 8);
    m_flags.Reset(FLAG_JUST_LANDED);
    if (checkLanding) {
        if (onGround) {
            if (!m_flags.Test(FLAG_ON_GROUND)) {
                m_flags.Set(FLAG_JUST_LANDED);
            }
            m_flags.Set(FLAG_ON_GROUND);
            m_vehicle->SetMoveRecord(record);
        } else {
            m_flags.Reset(FLAG_ON_GROUND);
            m_vehicle->ClearMoveRecord();
        }
        m_flags.Reset(FLAG_HIT_DEAD_SURFACE);
        if (HitsDeadSurface(Line(start, *position))) {
            m_flags.Set(FLAG_HIT_DEAD_SURFACE);
        }
    }
    *position = ResolveOverlap(position, Vector3(0.0f, 1.0f, 0.0f), s_sphereRadius);
    return onGround;
}

void VehicleCharaColli::ClearOnGround() {
    m_flags.Reset(FLAG_ON_GROUND);
}

bool VehicleCharaColli::IsJustLanded() {
    return m_flags.Test(FLAG_JUST_LANDED);
}

bool VehicleCharaColli::IsOnGround() {
    return m_flags.Test(FLAG_ON_GROUND);
}

bool VehicleCharaColli::HitDeadSurface() {
    return m_flags.Test(FLAG_HIT_DEAD_SURFACE);
}
