/* The ground sweep of the vehicles and the gadgets that fall or are thrown (behaviour inferred; the
 * exported functions are described in Game/fn_801BFC28.h). The original file name is unknown.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first,
 * as in Game/fn_8026EE9C.cpp). */
#include "Game/fn_801BFC28.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_800979E8.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The context that the sweep's tests pass to IsProbeTarget (placeholder name; the original type
 * is not identified): the flag mask that a hit must match and the two collision objects of the
 * vehicle, which the tests skip. Both shared pointers stay null when there is no vehicle. The
 * constructor and the destructor are the implicit ones (USA (GUPE8P) 0x801BFF9C and 0x801BFF40);
 * mask is left uninitialised until the caller stores it. */
struct UnkProbeContext_801BFF9C {
    /* 0x00 */ u32 mask;
    /* 0x04 */ boost::shared_ptr<CharaColliBase> ignored1; /* TVehicleBase::fn_801B6350 */
    /* 0x0C */ boost::shared_ptr<CharaColliBase> ignored2; /* TVehicleBase::fn_801B6380 */
};
CHECK_SIZEOF(UnkProbeContext_801BFF9C, 0x14);

/* How far each hit pushes the sphere out along the hit's vector at 0x20 (name inferred).
 * Matching workaround: the original stores this float in a start-up function (USA (GUPE8P)
 * 0x801C05C0), from the constant 0x3CA3D70B at 0x805F5B40. That constant is one unit in the last
 * place above 0.02f (0x3CA3D70A), as a float product such as 0.1f * 0.2f rounds; this compiler
 * folds such a product, also of const float objects, into initialised .sdata data instead
 * (measured). The original expression and the mechanism are unknown, so the stand-in of
 * UnkStartupFloat_800E2570.h holds the exact value. Revisit when the original initialiser is
 * found. */
static const float s_hitSeparation = UnkStartupFloat_800E2570(0.020000001f).value;

/* The predicate of both tests (name inferred): rejects the vehicle's own two collision objects and
 * accepts any other record whose flags share a bit with the context's mask. The context is always
 * an UnkProbeContext_801BFF9C here. The original loads the mask before the null test and compares
 * the object at 0xC before the one at 0x4. */
static bool IsProbeTarget(const UnkProbeFilterRecord *record) {
    const UnkProbeContext_801BFF9C *context =
        static_cast<const UnkProbeContext_801BFF9C *>(record->context);
    u32 mask = context->mask;

    if (record->target != 0) {
        if (record->target == context->ignored2.get()) {
            return false;
        }
        if (record->target == context->ignored1.get()) {
            return false;
        }
    }
    return (record->flags & mask) != 0;
}

/* Moves a sphere of the given radius from position along movement through the world's collision
 * objects (behaviour inferred). Each pass tests the remaining motion with fn_80021934, which may
 * shorten it, and moves the sphere by what it returns. For every hit of the pass it:
 * - removes from the motion still to do the part that points into the hit's vector at 0x20;
 * - when movement points into that vector, splits movement into its parts along and across the
 *   vector and passes the hit to the vehicle's fn_801B6348. It then zeroes movement when nothing
 *   is left across, adds -along * (1 + 0.5 * cos) when slide is set, where cos is the cosine
 *   between movement and along, or keeps only the part across;
 * - pushes the sphere out by s_hitSeparation along the vector and, for a hit of kind 1
 *   (fn_80099080) whose point lies within the radius and not behind the vector, out of the hit
 *   by the missing depth;
 * - counts one of maxHits and stores the hit object's owner in hitOwner.
 * When more than one hit pushed the sphere out by depth, the average of those pushes is taken
 * back off (the division is by that count, so it is at least 2). Another pass follows while
 * motion is left (squared length above 0.001) and maxHits stays positive. maxHits is tested only
 * there: a pass handles every hit in its list, so the count of hits handled can exceed maxHits.
 * It stores the sphere's final centre in position and returns whether any pass hit something.
 *
 * vehicle and hitOwner may be null; position and movement must be valid. hitOwner is reset at the
 * start of every pass and then takes the owner of each hit in turn, so it ends up with the owner
 * of the last hit of the last pass, and empty when that last pass hit nothing (a pass that follows
 * a pass with hits may find none) or the last hit's object is gone or has no owner. The cast of a
 * live hit object to CharaColliBaseCharInfo is not tested: the owner is read through the result
 * (fn_800586EC), so every collision object that the tests can return must be one. The nodes and
 * hits the vehicle sees belong to the pass's list, which is deleted before this function returns.
 *
 * Not matching: two non-volatile registers are swapped. The original keeps the context pointer in
 * r17 and the hit pointer (probeHit) in r18; this source gives them the other way round, which
 * changes 7 of the function's 358 instruction words in all three regions (instructions that use
 * those two values; every other word and every relocation match). Declaring probeHit, the context pointer
 * or the loops' other locals in other orders or scopes, naming the result of fn_80099080 and
 * writing the kind test as a switch did not swap them.
 *
 * Source shape, from the original's registers: the context pointer is a local (the original keeps
 * it and the predicate's address in registers from before the loop; with the address written in
 * the call it is recomputed in each pass), hits and node are declared before previousHits, the
 * node is assigned in the loop condition (the original keeps it in a register across the loop
 * body), and 0.5f * cosine is its own statement (the original multiplies and adds with two
 * instructions; in one expression this compiler fuses them). */
static bool fn_801BFFD8(Vehicle::TVehicleBase *vehicle, u32 mask, Fn8040Vector3 *position,
                        Fn8040Vector3 *movement, bool slide, boost::weak_ptr<CharInfo> *hitOwner,
                        int maxHits, float radius) {
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    CollisionResultList *hits;
    CollisionResult *node;
    CollisionResultList *previousHits = 0;
    UnkSphere_80021C04 sphere(position, radius);
    Fn8040Vector3 motion(*movement);
    UnkProbeContext_801BFF9C context;

    context.mask = mask;
    if (vehicle != 0) {
        context.ignored1 = vehicle->fn_801B6350();
        context.ignored2 = vehicle->fn_801B6380();
    }

    void *predicateContext = &context;
    bool hit = false;
    bool again;
    do {
        again = false;
        Fn8040Vector3 start(motion);

        /* The previous pass's list is passed on and deleted after the call. */
        hits = fn_80021934(world, &sphere, &motion, 3, 1, previousHits, IsProbeTarget,
                           predicateContext, false);
        if (previousHits != 0) {
            delete previousHits;
            previousHits = 0;
        }
        AddVector(&sphere.m_center, motion);
        if (hitOwner != 0) {
            hitOwner->reset();
        }

        if (hits != 0) {
            hit = true;
            Fn8040Vector3 remaining = start - motion;
            Fn8040Vector3 push(0.0f, 0.0f, 0.0f);
            float pushCount = 0.0f;

            for (UnkProbeIterator_80027374 iterator = hits->fn_8001EE04();
                 (node = iterator.node) != hits->fn_8001EDEC(); fn_80027374(&iterator, 0)) {
                UnkProbeHit_8001E9BC *probeHit = node->hit;
                Fn8040Vector3 normal(*fn_800266D4(probeHit));
                /* Copied but not used afterwards, as in the original (0x801C0190). */
                Fn8040Vector3 hitVector(*fn_8001E9C4(probeHit));

                float remainingAlong = fn_8040CF90(normal, remaining);
                if (remainingAlong <= 0.0f) {
                    SubtractVector(&remaining, fn_80093230(&normal, remainingAlong));
                }

                if (fn_8040CF90(normal, *movement) <= 0.0f) {
                    Fn8040Vector3 along;
                    Fn8040Vector3 across;

                    fn_8040F990(&along, &across, *movement, normal);
                    if (vehicle != 0) {
                        vehicle->fn_801B6348(node);
                    }
                    if (fn_8040CF90(across, *movement) <= 0.0f) {
                        fn_8040CE60(movement);
                    } else if (slide) {
                        float cosine = fn_8040CF90(fn_8040CEE8(*movement), fn_8040CEE8(along));
                        float halfCosine = 0.5f * cosine;
                        Fn8040Vector3 bounce = fn_80016284(along) * (1.0f + halfCosine);

                        AddVector(movement, bounce);
                    } else {
                        *movement = across;
                    }
                }

                AddVector(&sphere.m_center, normal * s_hitSeparation);
                if (fn_80099080(probeHit) == 1) {
                    Fn8040Vector3 offset = sphere.m_center - *fn_8001E9BC(probeHit);
                    float offsetAlong = fn_8040CF90(offset, normal);

                    if (offsetAlong >= 0.0f &&
                        fn_8040CF2C(offset) < sphere.m_radius * sphere.m_radius) {
                        Fn8040Vector3 depth = normal * (sphere.m_radius - offsetAlong);

                        AddVector(&sphere.m_center, depth);
                        AddVector(&push, depth);
                        pushCount += 1.0f;
                    }
                }

                maxHits--;
                boost::shared_ptr<CharaColliBase> colli = fn_800587A0(&node->target).lock();
                boost::weak_ptr<CharInfo> owner;
                if (colli) {
                    /* The cast is not tested (see the function comment). */
                    boost::shared_ptr<CharaColliBaseCharInfo> info =
                        boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(colli);

                    owner = fn_800586EC(info.get());
                }
                if (hitOwner != 0) {
                    *hitOwner = owner;
                }
            }

            if (pushCount > 1.0f) {
                Fn8040Vector3 excess = push * (1.0f / pushCount);

                SubtractVector(&sphere.m_center, excess);
            }
            if (fn_8040CF2C(remaining) > 0.001f) {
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
    *position = sphere.m_center;
    return hit;
}

/* Tests the segment with fn_80021FE4 and returns the float at 0x18 of the first hit (fn_80097D0C),
 * or -1.0f when there is no hit or that float is not positive (behaviour inferred). Only for a
 * positive value does it store the hit's vectors at 0xC and 0x20 in hitPoint and hitNormal, each
 * when not null. vehicle may be null. The list's first node comes from fn_8002735C, which returns
 * null when bit 0x2 of the list's flags is set; the original reads the node's hit without a test.
 * hit is declared before hits: declared at its first assignment, it takes the register of hits
 * and hits the other one. */
static float fn_801BFDD0(Vehicle::TVehicleBase *vehicle, Fn8040Vector3 *hitPoint,
                         Fn8040Vector3 *hitNormal, const UnkSegment_80020A20 *segment, u32 mask,
                         int arg5) {
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    UnkProbeContext_801BFF9C context;

    context.mask = mask;
    if (vehicle != 0) {
        context.ignored1 = vehicle->fn_801B6350();
        context.ignored2 = vehicle->fn_801B6380();
    }

    UnkProbeHit_8001E9BC *hit;
    CollisionResultList *hits = fn_80021FE4(world, segment, 3, arg5, IsProbeTarget, &context);
    if (hits != 0) {
        hit = hits->fn_8002735C()->hit;
        float distance = fn_80097D0C(hit);

        if (distance <= 0.0f) {
            distance = -1.0f;
        } else {
            if (hitPoint != 0) {
                *hitPoint = *fn_8001E9BC(hit);
            }
            if (hitNormal != 0) {
                *hitNormal = *fn_800266D4(hit);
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
bool fn_801BFC68(Fn8040Vector3 *hitPoint, Fn8040Vector3 *hitNormal, Vehicle::TVehicleBase *vehicle,
                 Fn8040Vector3 *position, Fn8040Vector3 *movement, UnkBitFlags_80014E04 *flags,
                 int mask, float radius) {
    u32 probeMask = mask | 0x1A93;
    boost::weak_ptr<CharInfo> hitOwner;

    flags->Reset(0);
    bool hit =
        fn_801BFFD8(vehicle, probeMask, position, movement, flags->Test(1), &hitOwner, 8, radius);

    Fn8040Vector3 up(0.0f, 1.0f, 0.0f);
    Fn8040Vector3 down = up * -(1.5f * radius);
    UnkSegment_80020A20 segment(*position, *position + down);

    if (fn_801BFDD0(vehicle, hitPoint, hitNormal, &segment, probeMask, 1) >= 0.0f &&
        fn_8040CF90(*movement, Fn8040Vector3(0.0f, 1.0f, 0.0f)) <= 0.1f) {
        flags->Set(0);
    }
    return hit;
}

bool fn_801BFC28(Vehicle::TVehicleBase *vehicle, Fn8040Vector3 *position, Fn8040Vector3 *movement,
                 UnkBitFlags_80014E04 *flags, int mask, float radius) {
    return fn_801BFC68(0, 0, vehicle, position, movement, flags, mask, radius);
}

/* point, normal and kind receive outputs that are not used. */
bool fn_801BFB70(const UnkSegment_80020A20 *segment) {
    if (fn_8040CF2C(segment->start - segment->end) < 0.0001f) {
        return false;
    }

    u32 attribute = 0;
    u32 kind = 0;
    Fn8040Vector3 point;
    Fn8040Vector3 normal;

    fn_800979E8(boost::shared_ptr<Player::PlayerBase>(), &point, &normal, 0, &attribute, &kind,
                segment, 0, 0x20, 0x40000, 2);
    return (attribute >> 5) & 1;
}
