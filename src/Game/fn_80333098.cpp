/* Vehicle collision movement: the collision-move record (Vehicle::UnkCharaColliMoveRecord_803334A4)
 * and UnkObject_8033377C, which sweeps a vehicle's collision sphere through the world (USA (GUPE8P)
 * 0x80333098-0x80334480). The file name and the names of the helpers in the unnamed namespace are
 * placeholders or inferred; the helpers follow the player's versions in Game/PlayerCharaColli.cpp.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * NonMatching residuals (26 of 28 functions match; the nine .sdata2 constants are identical, and
 * this object also carries the two weak sqrtf doubles that the link merges):
 * - ResolveOverlap (167 vs. 166 instructions): the original keeps &filter in a non-volatile
 *   register across the three-step loop; this build recomputes it with addi at both probe calls.
 *   It also adds 1.0f + radius with the operands in the other order. The player's ResolveOverlap
 *   in Game/PlayerCharaColli.cpp has the same difference.
 * - SweepSphere (490 vs. 488 instructions): the original copies the two ground attribute words
 *   through r0 (two extra mr), and this build schedules the zero for onGround one instruction
 *   later; the rest is register and stack-slot numbering. */
#include "Game/UnkObject_8033377C.h"

#include "Game/CharInfo.h"
#include "Game/CharaColliBase.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/RangeBase.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8000AD08_near_equal.h"
#include "Game/fn_801BFC28.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;

namespace {

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;
using SonicteamUSA::System::Range::RangeBase;

/* The filter parameter that the probes pass to FilterCallback (placeholder name after its
 * constructor at USA (GUPE8P) 0x80333AE4; destructor 0x80333A88). */
struct UnkProbeFilterParam_80333AE4 {
    /* 0x00 */ boost::weak_ptr<CharInfo> rider;
    /* 0x08 */ u32 mask;
    /* 0x0C */ UnkContainer_80097D98 ignored;
};
CHECK_SIZEOF(UnkProbeFilterParam_80333AE4, 0x18);

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the runtime initializer (USA (GUPE8P)
 * 0x8033446C) that loads 0.02f (0x3CA3D70B, 0.002f * 10.0f) and 7.0f from .sdata2 into .sbss,
 * as in PlayerCharaColli.cpp. Revisit when the original form of these runtime-initialized
 * floats is identified. */
static float s_depeneMargin = UnkStartupFloat_800E2570(0.002f * 10.0f).value;
static float s_sphereRadius = UnkStartupFloat_800E2570(7.0f).value;

/* Accepts a collision object when its flags meet the filter's mask, unless it belongs to the
 * vehicle's rider or is in the filter's ignore list. */
static bool FilterCallback(const UnkProbeFilterRecord *record) {
    const UnkProbeFilterParam_80333AE4 *param =
        reinterpret_cast<const UnkProbeFilterParam_80333AE4 *>(record->context);
    if (record->target != NULL) {
        if (!param->rider.expired()) {
            CharaColliBaseCharInfo *colliInfo =
                dynamic_cast<CharaColliBaseCharInfo *>(record->target);
            if (colliInfo != NULL && colliInfo->GetOwner().lock() == param->rider.lock()) {
                return false;
            }
        }
        for (UnkContainer_80097D98::const_iterator it = param->ignored.begin();
             it != param->ignored.end(); it++) {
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
                        Vehicle::UnkCharaColliMoveRecord_803334A4 *outMoveRecord,
                        const UnkContainer_80097D98 *ignored, int maxSteps) {
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    CollisionResultList *hits;
    CollisionResultList *prevHits = NULL;
    UnkSphere_80021C04 sphere(position, s_sphereRadius);
    Vector3 curMotion(*motion);
    int probeMode = 1;
    u32 groundAttr = 0;
    u32 groundKind = 0;
    UnkProbeFilterParam_80333AE4 filter;
    filter.mask = 0x3A93;
    if (vehicle != NULL) {
        boost::shared_ptr<CharaColliBase> colli;
        colli = vehicle->fn_801B6350();
        if (colli) {
            filter.ignored.push_back(colli);
        }
        colli = vehicle->fn_801B6380();
        if (colli) {
            filter.ignored.push_back(colli);
        }
        if (ignored != NULL) {
            filter.ignored.insert(filter.ignored.end(), ignored->begin(), ignored->end());
        }
        filter.rider = vehicle->fn_801B67C4();
        if (vehicle->field_0x70.Test(0)) {
            probeMode = 2;
        }
    }

    float normalCount = 0.0f;
    Vector3 groundPoint;
    bool onGround = false;
    bool keepGoing;
    do {
        keepGoing = false;
        Vector3 stepMotion(curMotion);
        hits = world->fn_80021934(&sphere, &curMotion, 3, probeMode, prevHits, FilterCallback,
                                  reinterpret_cast<std::intptr_t>(&filter), 0);
        if (prevHits != NULL) {
            delete prevHits;
            prevHits = NULL;
        }
        sphere.m_center += curMotion;
        if (hits != NULL) {
            if (outMoveRecord != NULL) {
                fn_80333314(outMoveRecord);
            }
            outNormal->Clear();
            normalCount = 0.0f;
            Vector3 slideMotion(stepMotion - curMotion);
            Vector3 pushSum;
            pushSum.x = 0.0f;
            pushSum.y = 0.0f;
            pushSum.z = 0.0f;
            float pushCount = 0.0f;
            for (UnkProbeIterator_80027374 it(hits->fn_8001EE04()); it != hits->fn_8001EDEC();
                 it++) {
                CollisionResult *node = it.node;
                UnkProbeHit_8001E9BC *hit = node->GetHit();
                Vector3 hitNormal(hit->GetNormal());
                float dot = Dot(hitNormal, slideMotion);
                if (dot <= 0.0f) {
                    slideMotion -= dot * hitNormal;
                }
                if (Dot(hitNormal, *motion) <= 0.0f) {
                    Vector3 along;
                    Vector3 perpendicular;
                    fn_8040F990(&along, &perpendicular, *motion, hitNormal);
                    if (vehicle != NULL) {
                        Vehicle::UnkHitArgs_801B6348 args;
                        args.m_result = node;
                        vehicle->fn_801B6348(args);
                    }
                    if (!IsNearZero(perpendicular) && Dot(perpendicular, *motion) <= 0.0f) {
                        motion->Clear();
                    } else {
                        float upDot = Dot(hitNormal, Vector3(0.0f, 1.0f, 0.0f));
                        if (fn_8000A980(upDot) < 0.087155744f) {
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
                                groundPoint = hit->GetPoint();
                                groundAttr = node->GetRangeAttr();
                                groundKind = node->GetRangeKind();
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
                                        fn_80333354(outMoveRecord, hitCharInfo, node->GetTarget(),
                                                    node->field_0xC);
                                    }
                                }
                            }
                        }
                    }
                }
                sphere.m_center += hitNormal * s_depeneMargin;
                if (hit->fn_80099080() == 1) {
                    Vector3 diff(sphere.m_center - hit->GetPoint());
                    float proj = Dot(diff, hitNormal);
                    if (proj >= 0.0f && diff.LengthSquared() < sphere.m_radius * sphere.m_radius) {
                        Vector3 push(hitNormal * (sphere.m_radius - proj));
                        sphere.m_center += push;
                        pushSum += push;
                        pushCount += 1.0f;
                    }
                }
                maxSteps--;
            }
            if (pushCount > 1.0f) {
                Vector3 avgPush(pushSum * (1.0f / pushCount));
                sphere.m_center -= avgPush;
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
            effect->fn_803444E0(&groundPoint, outNormal, groundAttr, groundKind);
        }
    } else {
        *outNormal = Vector3(0.0f, 1.0f, 0.0f);
    }
    *position = sphere.m_center;
    return onGround;
}

/* Returns position moved out of the surfaces that a sphere of the given radius overlaps, in up to
 * three passes, as the player's version does. up is not read. */
static Vector3 ResolveOverlap(const Vector3 *position, const Vector3 &up, float radius) {
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    UnkProbeFilterParam_80333AE4 filter;
    filter.mask = 0x3A93;

    Vector3 pos(*position);
    float probeRadius = radius;
    probeRadius += 1.0f;
    float pushRadius = radius + s_depeneMargin;
    for (int i = 3; i > 0; i--) {
        CollisionResultList extraHits;
        UnkSphere_80021C04 sphere(&pos, probeRadius);
        CollisionResultList *hits = world->fn_80021CA4(
            &sphere, 1, 2, FilterCallback, reinterpret_cast<std::intptr_t>(&filter), &extraHits);
        if (hits != NULL) {
            UnkProbeHit_8001E9BC *hit = hits->fn_8002735C()->GetHit();
            if (hit->GetDistance() < radius) {
                pos = hit->GetPoint() + hit->GetNormal() * pushRadius;
                delete hits;
                extraHits.Clear();
                continue;
            }
            delete hits;
        }
        bool done = true;
        for (UnkProbeIterator_80027374 it(extraHits.fn_8001EE04()); it != extraHits.fn_8001EDEC();
             it++) {
            UnkProbeHit_8001E9BC *hit = it.node->GetHit();
            Line seg;
            seg.start = pos;
            seg.end = hit->GetPoint();
            CollisionResult *ray = world->fn_80021E24(&seg, 1, 2, FilterCallback,
                                                      reinterpret_cast<std::intptr_t>(&filter));
            if (ray != NULL) {
                delete ray;
            } else {
                pos = hit->GetPoint() + hit->GetNormal() * pushRadius;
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

UnkObject_8033377C::UnkObject_8033377C(Vehicle::TVehicleBase *vehicle) : m_vehicle(vehicle) {
    field_0x0.Clear();
    field_0xC = Vector3(0.0f, 1.0f, 0.0f);
    m_effectEnabled = false;
}

UnkObject_8033377C::~UnkObject_8033377C() {}

void UnkObject_8033377C::fn_80333708(float dt) {
    m_effect.fn_80344528(dt);
}

void UnkObject_8033377C::fn_80333700(bool value) {
    m_effectEnabled = value;
}

bool UnkObject_8033377C::fn_80333590(Vector3 *position, Vector3 *movement, bool checkLanding,
                                     const UnkContainer_80097D98 *ignored) {
    Vehicle::UnkCharaColliMoveRecord_803334A4 record;
    Vector3 start(*position);
    bool onGround = SweepSphere(&field_0xC, m_vehicle, position, movement,
                                m_effectEnabled ? &m_effect : NULL, &record, ignored, 8);
    m_flags.Reset(2);
    if (checkLanding) {
        if (onGround) {
            if (!m_flags.Test(0)) {
                m_flags.Set(2);
            }
            m_flags.Set(0);
            m_vehicle->fn_801B61B0(record);
        } else {
            m_flags.Reset(0);
            m_vehicle->fn_801B6184();
        }
        m_flags.Reset(1);
        if (fn_801BFB70(Line(start, *position))) {
            m_flags.Set(1);
        }
    }
    *position = ResolveOverlap(position, Vector3(0.0f, 1.0f, 0.0f), s_sphereRadius);
    return onGround;
}

void UnkObject_8033377C::fn_80333568() {
    m_flags.Reset(0);
}

bool UnkObject_8033377C::fn_80333540() {
    return m_flags.Test(2);
}

bool UnkObject_8033377C::fn_80333518() {
    return m_flags.Test(0);
}

bool UnkObject_8033377C::fn_803334F0() {
    return m_flags.Test(1);
}

namespace Vehicle {

UnkCharaColliMoveRecord_803334A4::UnkCharaColliMoveRecord_803334A4()
    : field_0x0(0), field_0x14(NULL) {}

UnkCharaColliMoveRecord_803334A4::~UnkCharaColliMoveRecord_803334A4() {}

bool UnkCharaColliMoveRecord_803334A4::fn_803333E8() const {
    if (field_0x0 && field_0xC.expired()) {
        return false;
    }
    return !field_0x4.expired();
}

void UnkCharaColliMoveRecord_803334A4::fn_803333A4(const boost::weak_ptr<CharInfo> &info) {
    field_0x4 = info;
    field_0xC.reset();
    field_0x14 = NULL;
    field_0x0 = 0;
}

} // namespace Vehicle

void fn_80333354(Vehicle::UnkCharaColliMoveRecord_803334A4 *record,
                 const boost::weak_ptr<CharInfo> &info,
                 const boost::weak_ptr<CharaColliBase> &colli, RangeBase *range) {
    record->field_0x4 = info;
    record->field_0xC = colli;
    record->field_0x14 = range;
    record->field_0x0 = 1;
}

/* Clears the character and the range and sets the flag, but keeps the collider weak pointer at
 * 0xC. fn_80333098 follows the range whenever the flag is set and the collider is live, so a
 * record cleared here needs a new range (fn_80333354) before that call. */
void fn_80333314(Vehicle::UnkCharaColliMoveRecord_803334A4 *record) {
    record->field_0x4.reset();
    record->field_0x14 = NULL;
    record->field_0x0 = 1;
}

/* Whether two records refer to the same character and, when their flag is set, the same collision
 * object and range (USA (GUPE8P) 0x803331DC; placeholder name). */
extern "C" bool fn_803331DC(const Vehicle::UnkCharaColliMoveRecord_803334A4 *left,
                            const Vehicle::UnkCharaColliMoveRecord_803334A4 *right) {
    if (left->field_0x4.lock() != right->field_0x4.lock()) {
        return false;
    }
    if (left->field_0x0 != right->field_0x0) {
        return false;
    }
    if (left->field_0x0) {
        if (left->field_0xC.lock() != right->field_0xC.lock()) {
            return false;
        }
        if (left->field_0x14 != right->field_0x14) {
            return false;
        }
    }
    return true;
}

bool fn_803331B0(const Vehicle::UnkCharaColliMoveRecord_803334A4 *left,
                 const Vehicle::UnkCharaColliMoveRecord_803334A4 *right) {
    return !fn_803331DC(left, right);
}

void fn_80333098(UnkPose_80094F50 *out, const Vehicle::UnkCharaColliMoveRecord_803334A4 *record) {
    if (record->field_0x0) {
        if (!record->field_0xC.expired()) {
            record->field_0x14->fn_80028CA4();
            out->field_0x0 = record->field_0x14->field_0x4;
            out->field_0xC = record->field_0x14->UnkSlot0();
            out->field_0x18 = record->field_0x14->fn_80028ECC();
        }
    } else if (!record->field_0x4.expired()) {
        boost::shared_ptr<CharInfo> info = record->field_0x4.lock();
        out->field_0x0 = info->m_position;
        out->field_0xC = info->m_rotation;
        out->field_0x18 = info->field_0x30;
    }
}
