/* The ground sweep of the vehicles and the gadgets that fall or are thrown (behaviour inferred; the
 * exported functions are described in Game/fn_801BFC28.h). The original file name is unknown.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first,
 * as in Game/fn_8026EE9C.cpp). */
#include "Game/MetersToUnits.h"
#include "Game/PlayerCharaColli.h"
#include "Game/fn_801BFC28.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/TVehicleBase.h"
#include "Game/CollisionManager.h"
#include "Game/CharaColliManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* What the vehicles' queries pass to IsVehicleObstacle (name inferred): the flags of which an
 * obstacle has at least one, and the two collision objects of the vehicle, which are none. Both
 * shared pointers stay null when there is no vehicle. The constructor and the destructor are the
 * implicit ones (USA (GUPE8P) 0x801BFF9C and 0x801BFF40); mask is left uninitialised until the
 * caller stores it. */
struct VehicleFilterParam {
    /* 0x00 */ u32 mask;
    /* 0x04 */ boost::shared_ptr<CharaColliBase> ignored1; /* TVehicleBase::GetRideColli */
    /* 0x0C */ boost::shared_ptr<CharaColliBase> ignored2; /* TVehicleBase::GetHitColli */
};
CHECK_SIZEOF(VehicleFilterParam, 0x14);

/* How far each hit pushes the sphere out along the hit's normal (name inferred). */
static const float s_hitSeparation = MetersToUnits(0.002f);

/* The filter of both queries (name inferred): everything that has one of the flags in mask is an
 * obstacle, except the vehicle's own two collision objects. The original loads the mask before the
 * null test and compares the object at 0xC before the one at 0x4. */
static bool IsVehicleObstacle(const CollisionFilterRecord *record) {
    const VehicleFilterParam *param = reinterpret_cast<const VehicleFilterParam *>(record->context);
    u32 mask = param->mask;

    if (record->target != 0) {
        if (record->target == param->ignored2.get()) {
            return false;
        }
        if (record->target == param->ignored1.get()) {
            return false;
        }
    }
    return (record->flags & mask) != 0;
}

/* Moves a sphere of the given radius from position along movement against the land and the
 * collision objects (behaviour inferred). Each pass tests the remaining motion with
 * FindHitsAlongMotion, which may shorten it, and moves the sphere by what it returns. For every hit
 * of the pass it:
 * - removes from the motion still to do the part that points against the normal of the hit;
 * - when movement points against the normal, splits movement into its parts along and across the
 *   normal and passes the hit to the vehicle's OnCollision. It then zeroes movement when nothing is
 *   left across, adds -along * (1 + 0.5 * cos) when slide is set, where cos is the cosine between
 *   movement and along, or keeps only the part across;
 * - pushes the sphere out by s_hitSeparation along the normal and, for a hit that it overlaps
 *   (GetContact) and whose point still lies inside it, with the centre on the side that the normal
 *   points to, out of the hit by the missing depth;
 * - counts one of maxHits and stores the hit object's owner in hitOwner.
 * When more than one hit pushed the sphere out by depth, the average of those pushes is taken back
 * off (the division is by that count, so it is at least 2). Another pass follows while motion is
 * left (squared length above 0.001) and maxHits stays positive. maxHits is tested only there: a
 * pass handles every hit in its list, so the count of hits handled can exceed maxHits. It stores
 * the sphere's final centre in position and returns whether any pass hit something.
 *
 * vehicle and hitOwner may be null; position and movement must be valid. hitOwner is reset at the
 * start of every pass and then takes the owner of each hit in turn, so it ends up with the owner of
 * the last hit of the last pass, and empty when that last pass hit nothing (a pass that follows a
 * pass with hits may find none) or the last hit's object is gone or has no owner. The cast of a
 * live hit object to CharaColliBaseCharInfo is not tested: the owner is read through the result
 * (GetOwner), so every collision object that the tests can return must be one. The results and hits
 * that the vehicle sees belong to the pass's list, which is deleted before this function returns.
 *
 * The sweep tests the iterator against the end marker before using the result.
 * Matching workaround: the inline dereference is inferred. Reading iterator.m_node directly in the
 * loop or using a reference return and a reference local changes 21 words. Assigning the result in
 * the condition changes seven. Revisit when the original iterator interface is known. */
static bool fn_801BFFD8(Vehicle::TVehicleBase *vehicle, u32 mask, Vector3 *position,
                        Vector3 *movement, float radius, bool slide,
                        boost::weak_ptr<CharInfo> *hitOwner, int maxHits) {
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    CollisionResultList *hits;
    CollisionResultList *previousHits = 0;
    Sphere sphere(position, radius);
    Vector3 motion(*movement);
    VehicleFilterParam filterParam;

    filterParam.mask = mask;
    if (vehicle != 0) {
        filterParam.ignored1 = vehicle->GetRideColli();
        filterParam.ignored2 = vehicle->GetHitColli();
    }

    bool hit = false;
    bool again;
    do {
        again = false;
        Vector3 start(motion);

        /* The previous pass's list is passed on and deleted after the call. */
        hits = collisionManager->FindHitsAlongMotion(
            &sphere, &motion, COLLISION_QUERY_ALL, CULLING_GROUP_1, previousHits, IsVehicleObstacle,
            reinterpret_cast<std::intptr_t>(&filterParam), false);
        if (previousHits != 0) {
            delete previousHits;
            previousHits = 0;
        }
        sphere.center += motion;
        if (hitOwner != 0) {
            hitOwner->reset();
        }

        if (hits != 0) {
            hit = true;
            Vector3 remaining = start - motion;
            Vector3 push(0.0f, 0.0f, 0.0f);
            float pushCount = 0.0f;

            for (CollisionResultIterator iterator = hits->Begin(); iterator != hits->End();
                 iterator++) {
                CollisionResult *node = *iterator;
                CollisionDetail *detail = node->GetDetail();
                Vector3 normal(detail->GetNormal());
                /* Copied but not used afterwards, as in the original (0x801C0190). */
                Vector3 faceNormal(detail->GetFaceNormal());

                float remainingAlong = Dot(normal, remaining);
                if (remainingAlong <= 0.0f) {
                    remaining -= remainingAlong * normal;
                }

                if (Dot(normal, *movement) <= 0.0f) {
                    Vector3 along;
                    Vector3 across;

                    SplitVector(&along, &across, *movement, normal);
                    if (vehicle != 0) {
                        Vehicle::CollisionEventArgs args;
                        args.result = node;
                        vehicle->OnCollision(args);
                    }
                    if (Dot(across, *movement) <= 0.0f) {
                        movement->Clear();
                    } else if (slide) {
                        float cosine = Dot(movement->Normalized(), along.Normalized());
                        /* The original rounds this product before the addition. */
                        float halfCosine = 0.5f * cosine;
                        Vector3 bounce = -along * (1.0f + halfCosine);

                        *movement += bounce;
                    } else {
                        *movement = across;
                    }
                }

                sphere.center += normal * s_hitSeparation;
                if (detail->GetContact() == COLLISION_CONTACT_OVERLAPPING) {
                    Vector3 offset = sphere.center - detail->GetPoint();
                    float offsetAlong = Dot(offset, normal);

                    if (offsetAlong >= 0.0f &&
                        offset.LengthSquared() < sphere.radius * sphere.radius) {
                        Vector3 depth = normal * (sphere.radius - offsetAlong);

                        sphere.center += depth;
                        push += depth;
                        pushCount += 1.0f;
                    }
                }

                maxHits--;
                boost::shared_ptr<CharaColliBase> colli = node->GetTarget().lock();
                boost::weak_ptr<CharInfo> owner;
                if (colli) {
                    /* The cast is not tested (see the function comment). */
                    boost::shared_ptr<CharaColliBaseCharInfo> info =
                        boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(colli);

                    owner = info->GetOwner();
                }
                if (hitOwner != 0) {
                    *hitOwner = owner;
                }
            }

            if (pushCount > 1.0f) {
                Vector3 excess = push * (1.0f / pushCount);

                sphere.center -= excess;
            }
            if (remaining.LengthSquared() > 0.001f) {
                again = true;
                motion = remaining;
            }
        }

        if (again) {
            previousHits = hits;
            hits = 0;
        }
    } while (again && maxHits > 0);

    if (hits != 0) {
        delete hits;
    }
    if (previousHits != 0) {
        delete previousHits;
    }
    *position = sphere.center;
    return hit;
}

/* Tests the segment with FindHits and returns the distance of the first hit, or -1.0f when there is
 * no hit or that distance is not positive (behaviour inferred). Only for a positive distance does
 * it store the hit's point and normal in hitPoint and hitNormal, each when not null. vehicle may be
 * null. GetFirst returns null for a list without a result. The original reads the first result's
 * detail without a null check, so a returned list must contain a result. */
static float fn_801BFDD0(Vehicle::TVehicleBase *vehicle, Vector3 *hitPoint, Vector3 *hitNormal,
                         const Line *segment, u32 mask, int group) {
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    VehicleFilterParam filterParam;

    filterParam.mask = mask;
    if (vehicle != 0) {
        filterParam.ignored1 = vehicle->GetRideColli();
        filterParam.ignored2 = vehicle->GetHitColli();
    }

    CollisionResultList *hits =
        collisionManager->FindHits(segment, COLLISION_QUERY_ALL, group, IsVehicleObstacle,
                                   reinterpret_cast<std::intptr_t>(&filterParam));
    if (hits != 0) {
        CollisionDetail *detail = hits->GetFirst()->GetDetail();
        float distance = detail->GetDistance();

        if (distance <= 0.0f) {
            distance = -1.0f;
        } else {
            if (hitPoint != 0) {
                *hitPoint = detail->GetPoint();
            }
            if (hitNormal != 0) {
                *hitNormal = detail->GetNormal();
            }
        }
        delete hits;
        return distance;
    }
    return -1.0f;
}

/* The owner that the sweep reports is not used. The up vector is a named local: the original
 * builds (0, 1, 0) in the slot above the scaled copy (0x801BFCFC-0x801BFD1C), where this compiler
 * places a local declared first; the second (0, 1, 0), for the dot product, is built anew. */
bool fn_801BFC68(Vector3 *hitPoint, Vector3 *hitNormal, Vehicle::TVehicleBase *vehicle,
                 Vector3 *position, Vector3 *movement, BitSet32 *flags, float radius, int mask) {
    u32 probeMask = mask | 0x1A93;
    boost::weak_ptr<CharInfo> hitOwner;

    flags->Reset(0);
    bool hit =
        fn_801BFFD8(vehicle, probeMask, position, movement, radius, flags->Test(1), &hitOwner, 8);

    Vector3 up(0.0f, 1.0f, 0.0f);
    Vector3 down = up * -(1.5f * radius);
    Line segment(*position, *position + down);

    if (fn_801BFDD0(vehicle, hitPoint, hitNormal, &segment, probeMask, CULLING_GROUP_1) >= 0.0f &&
        Dot(*movement, Vector3(0.0f, 1.0f, 0.0f)) <= 0.1f) {
        flags->Set(0);
    }
    return hit;
}

bool fn_801BFC28(Vehicle::TVehicleBase *vehicle, Vector3 *position, Vector3 *movement,
                 BitSet32 *flags, float radius, int mask) {
    return fn_801BFC68(0, 0, vehicle, position, movement, flags, radius, mask);
}

/* point, normal and kind receive outputs that are not used. */
bool fn_801BFB70(const Line &segment) {
    if ((segment.start - segment.end).LengthSquared() < 0.0001f) {
        return false;
    }

    u32 attribute = 0;
    u32 kind = 0;
    Vector3 point;
    Vector3 normal;

    FindLineHit(boost::shared_ptr<Player::PlayerBase>(), &point, &normal, 0, &attribute, &kind,
                segment, 0, 0x20, 0x40000, CULLING_GROUP_PLAYER);
    return (attribute >> 5) & 1;
}
