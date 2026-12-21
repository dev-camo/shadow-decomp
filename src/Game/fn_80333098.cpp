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
        static_cast<const UnkProbeFilterParam_80333AE4 *>(record->context);
    if (record->target != NULL) {
        if (!param->rider.expired()) {
            CharaColliBaseCharInfo *colliInfo =
                dynamic_cast<CharaColliBaseCharInfo *>(record->target);
            if (colliInfo != NULL && fn_800586EC(colliInfo).lock() == param->rider.lock()) {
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
static bool SweepSphere(Fn8040Vector3 *outNormal, Vehicle::TVehicleBase *vehicle,
                        Fn8040Vector3 *position, Fn8040Vector3 *motion, CollisionEffect *effect,
                        Vehicle::UnkCharaColliMoveRecord_803334A4 *outMoveRecord,
                        const UnkContainer_80097D98 *ignored, int maxSteps) {
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    CollisionResultList *hits;
    CollisionResultList *prevHits = NULL;
    UnkSphere_80021C04 sphere(position, s_sphereRadius);
    Fn8040Vector3 curMotion(*motion);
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
    Fn8040Vector3 groundPoint;
    bool onGround = false;
    bool keepGoing;
    do {
        keepGoing = false;
        Fn8040Vector3 stepMotion(curMotion);
        hits = fn_80021934(world, &sphere, &curMotion, 3, probeMode, prevHits, FilterCallback,
                           &filter, 0);
        if (prevHits != NULL) {
            delete prevHits;
            prevHits = NULL;
        }
        fn_8040CFF8(&sphere.m_center, &curMotion);
        if (hits != NULL) {
            if (outMoveRecord != NULL) {
                fn_80333314(outMoveRecord);
            }
            fn_8040CE60(outNormal);
            normalCount = 0.0f;
            Fn8040Vector3 slideMotion(stepMotion - curMotion);
            Fn8040Vector3 pushSum;
            pushSum.x = 0.0f;
            pushSum.y = 0.0f;
            pushSum.z = 0.0f;
            float pushCount = 0.0f;
            for (UnkProbeIterator_80027374 it(hits->fn_8001EE04()); it != hits->fn_8001EDEC();
                 fn_80027374(&it, 0)) {
                CollisionResult *node = it.node;
                UnkProbeHit_8001E9BC *hit = node->GetHit();
                Fn8040Vector3 hitNormal(*fn_800266D4(hit));
                float dot = fn_8040CF90(hitNormal, slideMotion);
                if (dot <= 0.0f) {
                    SubtractVector(&slideMotion, fn_80093230(&hitNormal, dot));
                }
                if (fn_8040CF90(hitNormal, *motion) <= 0.0f) {
                    Fn8040Vector3 along;
                    Fn8040Vector3 perpendicular;
                    fn_8040F990(&along, &perpendicular, *motion, hitNormal);
                    if (vehicle != NULL) {
                        vehicle->fn_801B6348(node);
                    }
                    if (!IsNearZero(perpendicular) && fn_8040CF90(perpendicular, *motion) <= 0.0f) {
                        fn_8040CE60(motion);
                    } else {
                        float upDot = fn_8040CF90(hitNormal, Fn8040Vector3(0.0f, 1.0f, 0.0f));
                        if (fn_8000A980(upDot) < 0.087155744f) {
                            /* A wall: push back along it, harder the more the motion ran into
                             * it. */
                            float alignment = fn_8040CF90(fn_8040CEE8(*motion), fn_8040CEE8(along));
                            float halfAlignment = 0.5f * alignment;
                            Fn8040Vector3 pushBack(fn_80016284(along) * (1.0f + halfAlignment));
                            fn_8040CFF8(motion, &pushBack);
                        } else {
                            *motion = perpendicular;
                            if (upDot > 0.57357645f) {
                                fn_8040CFF8(outNormal, &hitNormal);
                                normalCount += 1.0f;
                                groundPoint = *fn_8001E9BC(hit);
                                groundAttr = fn_80026588(node) & 0x0FFFFFFF;
                                groundKind = fn_80026588(node) >> 28;
                                onGround = true;
                                boost::shared_ptr<CharaColliBase> colliBase =
                                    fn_800587A0(&node->target).lock();
                                boost::weak_ptr<CharInfo> hitCharInfo;
                                if (colliBase) {
                                    boost::shared_ptr<CharaColliBaseCharInfo> colliCharInfo =
                                        boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(
                                            colliBase);
                                    /* The original assumes that a live ground collider is a
                                     * CharaColliBaseCharInfo: fn_800586EC reads the owner
                                     * through the cast's result without a null check. */
                                    hitCharInfo = fn_800586EC(colliCharInfo.get());
                                    if (outMoveRecord != NULL && !hitCharInfo.expired()) {
                                        fn_80333354(outMoveRecord, hitCharInfo,
                                                    fn_800587A0(&node->target), node->field_0xC);
                                    }
                                }
                            }
                        }
                    }
                }
                AddVector(&sphere.m_center, hitNormal * s_depeneMargin);
                if (fn_80099080(hit) == 1) {
                    Fn8040Vector3 diff(sphere.m_center - *fn_8001E9BC(hit));
                    float proj = fn_8040CF90(diff, hitNormal);
                    if (proj >= 0.0f && fn_8040CF2C(diff) < sphere.m_radius * sphere.m_radius) {
                        Fn8040Vector3 push(hitNormal * (sphere.m_radius - proj));
                        fn_8040CFF8(&sphere.m_center, &push);
                        fn_8040CFF8(&pushSum, &push);
                        pushCount += 1.0f;
                    }
                }
                maxSteps--;
            }
            if (pushCount > 1.0f) {
                Fn8040Vector3 avgPush(pushSum * (1.0f / pushCount));
                fn_8040CE04(&sphere.m_center, &avgPush);
            }
            if (fn_8040CF2C(slideMotion) > 0.001f) {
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
        fn_8040CE74(outNormal);
        if (effect != NULL) {
            effect->fn_803444E0(&groundPoint, outNormal, groundAttr, groundKind);
        }
    } else {
        *outNormal = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    }
    *position = sphere.m_center;
    return onGround;
}

/* Returns position moved out of the surfaces that a sphere of the given radius overlaps, in up to
 * three passes, as the player's version does. up is not read. */
static Fn8040Vector3 ResolveOverlap(const Fn8040Vector3 *position, const Fn8040Vector3 &up,
                                    float radius) {
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    UnkProbeFilterParam_80333AE4 filter;
    filter.mask = 0x3A93;

    Fn8040Vector3 pos(*position);
    float probeRadius = radius + 1.0f;
    float pushRadius = radius + s_depeneMargin;
    int i = 3;
    do {
        CollisionResultList extraHits;
        UnkSphere_80021C04 sphere(&pos, probeRadius);
        CollisionResultList *hits =
            fn_80021CA4(world, &sphere, 1, 2, FilterCallback, &filter, &extraHits);
        if (hits != NULL) {
            UnkProbeHit_8001E9BC *hit = hits->fn_8002735C()->GetHit();
            if (fn_80097D0C(hit) < radius) {
                pos = *fn_8001E9BC(hit) + *fn_800266D4(hit) * pushRadius;
                delete hits;
                fn_80026A40(&extraHits);
                continue;
            }
            delete hits;
        }
        bool done = true;
        for (UnkProbeIterator_80027374 it(extraHits.fn_8001EE04()); it != extraHits.fn_8001EDEC();
             fn_80027374(&it, 0)) {
            UnkProbeHit_8001E9BC *hit = it.node->GetHit();
            UnkSegment_80020A20 seg;
            seg.start = pos;
            seg.end = *fn_8001E9BC(hit);
            CollisionResult *ray = fn_80021E24(world, &seg, 1, 2, FilterCallback, &filter);
            if (ray != NULL) {
                delete ray;
            } else {
                pos = *fn_8001E9BC(hit) + *fn_800266D4(hit) * pushRadius;
                done = false;
                break;
            }
        }
        fn_80026A40(&extraHits);
        if (done) {
            break;
        }
    } while (--i > 0);
    return pos;
}

} // namespace

UnkObject_8033377C::UnkObject_8033377C(Vehicle::TVehicleBase *vehicle) : m_vehicle(vehicle) {
    fn_8040CE60(&field_0x0);
    field_0xC = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    m_effectEnabled = false;
}

UnkObject_8033377C::~UnkObject_8033377C() {}

void UnkObject_8033377C::fn_80333708(float dt) {
    m_effect.fn_80344528(dt);
}

void UnkObject_8033377C::fn_80333700(bool value) {
    m_effectEnabled = value;
}

bool UnkObject_8033377C::fn_80333590(Fn8040Vector3 *position, Fn8040Vector3 *movement,
                                     bool checkLanding, const UnkContainer_80097D98 *ignored) {
    Vehicle::UnkCharaColliMoveRecord_803334A4 record;
    Fn8040Vector3 start(*position);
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
        if (fn_801BFB70(UnkSegment_80020A20(start, *position))) {
            m_flags.Set(1);
        }
    }
    *position = ResolveOverlap(position, Fn8040Vector3(0.0f, 1.0f, 0.0f), s_sphereRadius);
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
