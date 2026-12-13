/* SonicteamUSA::System::Range::RangeBox (USA (GUPE8P) 0x80029378 to 0x8002DC88), followed in the
 * link by RangeCapsule's file. Besides the class's own functions it defines UnkBox_8002DBC8's
 * constructor and keeps the out-of-line copies of inline functions that the other range files call
 * too (the hit record's accessors, the world matrix and half-size accessors and the angle helper).
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first.
 *
 * NonMatching (all three regions): every function matches except register differences in two.
 * - UnkSlot13 (USA 0x8002B830), 11 of 1328 words: in the x expansion of fn_8002B2BC inside the
 *   "near an edge or a corner" block, the original loads the coordinate before the limit and keeps
 *   the result in f3, where this build loads the limit first and uses f0 (7 words); and the corner
 *   index is in r27 in the original, r28 here (4 words).
 * - TestBox (USA 0x80029ED0), 4 words: the first extent is in f31 in the original, f30 here
 *   (2 words), and this build copies the first fn_8040CF90 result through f0 before moving it to
 *   f30, where the original moves it directly (1 changed and 1 extra word, so the function is 4
 *   bytes longer and everything after it in the unit shifts). */

#include "Game/RangeBox.h"

#include "Game/CharaColliBase.h"
#include "Game/RangeSphere.h"
#include "Game/ToRwV3d.h"
#include "Game/UnkRangeDesc_80037668.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

UnkBox_8002DBC8::UnkBox_8002DBC8(const Fn8040Vector3 *center, const Fn8040Vector3 *halfSize,
                                 const UnkRotation3 *rotation, int arg3)
    : m_center(ToRwV3d(*center)), m_halfSize(ToRwV3d(*halfSize)), m_rotation(*rotation),
      field_0x24(arg3) {}

namespace SonicteamUSA {
namespace System {
namespace Range {

namespace {

/* The axis (0 x, 1 y, 2 z) of the smallest of three values (name inferred). Matching workaround:
 * fn_8002A704 chooses an axis twice (USA (GUPE8P) 0x8002A88C and 0x8002A9B8) by setting a register
 * to 2, 0 or 1 and then switching on it; only this inline helper gives that code, while the same
 * choice written into a local variable in place schedules the comparisons differently. The pattern
 * appears nowhere else in the range code, so the helper stays in this file. */
inline int SmallestAxis(float x, float y, float z) {
    if (x < y) {
        return (z < x) ? 2 : 0;
    }
    return (z < y) ? 2 : 1;
}

bool TestSphere(RangeBase *range, RangeBase *other);
bool TestBox(RangeBase *range, RangeBase *other);

/* The tests of UnkSlot16, by the other range's kind (RangeBase's word at 0x14). TestSphere and
 * TestBox are placeholder names, inferred from the kinds they test against. */
bool (*s_tests[])(RangeBase *range, RangeBase *other) = {TestSphere, TestBox};

} // namespace

RangeBox::RangeBox(const UnkRangeDesc_80037668 &desc, const Fn8040Vector3 *position,
                   const UnkRotation3 *rotation, int order,
                   boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : RangeBase(1, *position, desc.field_0x8, desc.field_0xC, owner),
      m_box(*static_cast<const UnkBox_8002DBC8 *>(desc.shape.data)) {
    UnkSlot21();
    UnkSlot18(position, rotation, order);
    UnkSlot20();
}

RangeBox::~RangeBox() {}

bool RangeBox::UnkSlot16(RangeBase *other) {
    return s_tests[other->field_0x14](this, other);
}

bool RangeBox::UnkSlot17(RangeBase *other, UnkProbeHitPart_8001E9E8 *info,
                         UnkProbeHitPart_8001E9E8 *otherInfo) {
    switch (other->field_0x14) {
    case 0: {
        bool hit = false;
        if (otherInfo != NULL) {
            float radius;
            other->UnkSlot4(&radius, NULL, NULL);
            /* Matching workaround: the sphere is a temporary whose address is passed directly
             * (MWCC extension), as in the original, which calls the out-of-line constructor
             * (call at USA (GUPE8P) 0x8002D9DC) and passes the pointer it returns. A named sphere has the
             * constructor expanded, and binding the temporary to a const reference moves it on
             * the stack. Revisit if UnkSlot12 is found to take a reference. */
            hit = UnkSlot12(&UnkSphere_80021C04(&other->field_0x4, radius), otherInfo);
        }
        return hit;
    }
    }
    return false;
}

bool RangeBox::UnkSlot10(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + field_0x10;
    if (fn_8003C660(&field_0x4, segment, NULL) > reach * reach) {
        return false;
    }
    UnkSegment_80020A20 local(m_inverseWorld * segment->start, m_inverseWorld * segment->end);
    bool hit = fn_8002CFAC(&local, info);
    if (hit && info != NULL) {
        info->fn_8002B29C(m_world * info->field_0x0);
        info->fn_8002B278(fn_8040B618(m_world, info->field_0x14));
        const Fn8040Vector3 *direction;
        if (info->field_0x2C == 1 || info->field_0x2C == 2) {
            direction = &info->field_0x20;
        } else {
            direction = &info->field_0x14;
        }
        info->fn_8002B24C(fn_8040B618(m_world, *direction));
    }
    return hit;
}

bool RangeBox::UnkSlot11(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + field_0x10;
    if (!fn_80028F64(&field_0x4, segment, reach * reach, NULL, NULL)) {
        return false;
    }
    UnkSegment_80020A20 local(m_inverseWorld * segment->start, m_inverseWorld * segment->end);
    bool hit = fn_8002CFAC(&local, info);
    if (hit && info != NULL) {
        info->fn_8002B29C(m_world * info->field_0x0);
        info->fn_8002B278(fn_8040B618(m_world, info->field_0x14));
        const Fn8040Vector3 *direction;
        if (info->field_0x2C == 1 || info->field_0x2C == 2) {
            direction = &info->field_0x20;
        } else {
            direction = &info->field_0x14;
        }
        info->fn_8002B24C(fn_8040B618(m_world, *direction));
    }
    return hit;
}

bool RangeBox::fn_8002CFAC(const UnkSegment_80020A20 *segment, UnkProbeHitPart_8001E9E8 *info) {
    int startRegion;
    int endRegion;
    int startX;
    int endX;
    int startY;
    int endY;
    int startZ;
    int endZ;
    fn_80029DA8(&segment->start, &startX, &startY, &startZ, &startRegion);
    fn_80029DA8(&segment->end, &endX, &endY, &endZ, &endRegion);

    /* Both ends beyond the same face: no hit. */
    if ((startX != 1 && startX == endX) || (startY != 1 && startY == endY) ||
        (startZ != 1 && startZ == endZ)) {
        return false;
    }
    if (endRegion == 13 && info == NULL) {
        return true;
    }

    Fn8040Vector3 direction = segment->end - segment->start;
    if (startRegion == 13) {
        /* The segment starts inside the box. */
        if (info != NULL) {
            info->fn_8002B29C(segment->start);
            info->field_0xC = 0.0f;
            info->field_0x10 = info->fn_8002B270();
            info->fn_8002B278(fn_80016284(fn_8040CEE8(direction)));
            info->field_0x2C = 3;
        }
        return true;
    }

    Fn8040Vector3 halfSize = fn_8002988C();
    if ((startRegion == 12 && endRegion == 14) || (startRegion == 14 && endRegion == 12) ||
        (startRegion == 10 && endRegion == 16) || (startRegion == 16 && endRegion == 10) ||
        (startRegion == 4 && endRegion == 22) || (startRegion == 22 && endRegion == 4)) {
        /* The segment crosses the box from one face to the opposite face. */
        if (info != NULL) {
            float t;
            if (startRegion == 12 || startRegion == 14) {
                t = ((startX == 0 ? -halfSize.x : halfSize.x) - segment->start.x) / direction.x;
                if (startRegion == 12) {
                    info->fn_8002B278(Fn8040Vector3(-1.0f, 0.0f, 0.0f));
                }
                if (startRegion == 14) {
                    info->fn_8002B278(Fn8040Vector3(1.0f, 0.0f, 0.0f));
                }
            } else if (startRegion == 10 || startRegion == 16) {
                t = ((startY == 0 ? -halfSize.y : halfSize.y) - segment->start.y) / direction.y;
                if (startRegion == 10) {
                    info->fn_8002B278(Fn8040Vector3(0.0f, -1.0f, 0.0f));
                }
                if (startRegion == 16) {
                    info->fn_8002B278(Fn8040Vector3(0.0f, 1.0f, 0.0f));
                }
            } else if (startRegion == 4 || startRegion == 22) {
                t = ((startZ == 0 ? -halfSize.z : halfSize.z) - segment->start.z) / direction.z;
                if (startRegion == 4) {
                    info->fn_8002B278(Fn8040Vector3(0.0f, 0.0f, -1.0f));
                }
                if (startRegion == 22) {
                    info->fn_8002B278(Fn8040Vector3(0.0f, 0.0f, 1.0f));
                }
            }
            info->fn_8002B29C(segment->start + direction * t);
            info->field_0xC = t * fn_8040CF50(direction);
            info->field_0x10 = info->fn_8002B270();
            info->field_0x2C = 0;
        }
        return true;
    }

    /* Otherwise the segment can enter through a face on the start's side: test each such face's
     * plane. These tests store into info without a null test. */
    if (startX == 0 || startX == 2) {
        float t = ((startX == 0 ? -halfSize.x : halfSize.x) - segment->start.x) / direction.x;
        Fn8040Vector3 hit = segment->start + direction * t;
        if (fn_8000A980(hit.y) < halfSize.y && fn_8000A980(hit.z) < halfSize.z) {
            info->fn_8002B29C(hit);
            info->field_0xC = t * fn_8040CF50(direction);
            info->field_0x10 = info->fn_8002B270();
            info->field_0x2C = 0;
            if (startX == 0) {
                info->fn_8002B278(Fn8040Vector3(-1.0f, 0.0f, 0.0f));
            }
            if (startX == 2) {
                info->fn_8002B278(Fn8040Vector3(1.0f, 0.0f, 0.0f));
            }
            return true;
        }
    }
    if (startY == 0 || startY == 2) {
        float t = ((startY == 0 ? -halfSize.y : halfSize.y) - segment->start.y) / direction.y;
        Fn8040Vector3 hit = segment->start + direction * t;
        if (fn_8000A980(hit.x) < halfSize.x && fn_8000A980(hit.z) < halfSize.z) {
            info->fn_8002B29C(hit);
            info->field_0xC = t * fn_8040CF50(direction);
            info->field_0x10 = info->fn_8002B270();
            info->field_0x2C = 0;
            if (startY == 0) {
                info->fn_8002B278(Fn8040Vector3(0.0f, -1.0f, 0.0f));
            }
            if (startY == 2) {
                info->fn_8002B278(Fn8040Vector3(0.0f, 1.0f, 0.0f));
            }
            return true;
        }
    }
    if (startZ == 0 || startZ == 2) {
        float t = ((startZ == 0 ? -halfSize.z : halfSize.z) - segment->start.z) / direction.z;
        Fn8040Vector3 hit = segment->start + direction * t;
        if (fn_8000A980(hit.x) < halfSize.x && fn_8000A980(hit.y) < halfSize.y) {
            info->fn_8002B29C(hit);
            info->field_0xC = t * fn_8040CF50(direction);
            info->field_0x10 = info->fn_8002B270();
            info->field_0x2C = 0;
            if (startZ == 0) {
                info->fn_8002B278(Fn8040Vector3(0.0f, 0.0f, -1.0f));
            }
            if (startZ == 2) {
                info->fn_8002B278(Fn8040Vector3(0.0f, 0.0f, 1.0f));
            }
            return true;
        }
    }
    return false;
}

bool RangeBox::UnkSlot12(const UnkSphere_80021C04 *sphere, UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + (sphere->m_radius + field_0x10);
    if (fn_8040D180(field_0x4, sphere->m_center) > reach * reach) {
        return false;
    }
    Fn8040Vector3 center = m_inverseWorld * sphere->m_center;
    bool hit = fn_8002A704(&center, info, sphere->m_radius);
    if (hit && info != NULL) {
        info->fn_8002B29C(m_world * info->field_0x0);
        info->fn_8002B278(fn_8040B618(m_world, info->field_0x14));
        const Fn8040Vector3 *direction;
        if (info->field_0x2C == 1 || info->field_0x2C == 2) {
            direction = &info->field_0x20;
        } else {
            direction = &info->field_0x14;
        }
        info->fn_8002B24C(fn_8040B618(m_world, *direction));
    }
    return hit;
}

Fn8040Vector3 RangeBox::fn_8002CD30(const Fn8040Vector3 *point, const Fn8040Vector3 *halfSize) {
    float x = fn_8000A980(point->x) - halfSize->x;
    float y = fn_8000A980(point->y) - halfSize->y;
    float z = fn_8000A980(point->z) - halfSize->z;
    if (x < y) {
        if (z < y) {
            return Fn8040Vector3(0.0f, point->y < 0.0f ? -1.0f : 1.0f, 0.0f);
        }
        return Fn8040Vector3(0.0f, 0.0f, point->z < 0.0f ? -1.0f : 1.0f);
    }
    if (z < x) {
        return Fn8040Vector3(point->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f);
    }
    return Fn8040Vector3(0.0f, 0.0f, point->z < 0.0f ? -1.0f : 1.0f);
}

bool RangeBox::UnkSlot13(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                         UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + (sphere->m_radius + field_0x10);
    UnkSegment_80020A20 path(sphere->m_center, sphere->m_center + *motion);
    if (fn_8003C660(&field_0x4, &path, NULL) > reach * reach) {
        return false;
    }
    Fn8040Vector3 center = m_inverseWorld * sphere->m_center;
    if (fn_8002A704(&center, info, sphere->m_radius)) {
        /* Already touching: no motion. */
        fn_8040CE60(motion);
        if (info != NULL) {
            info->fn_8002B29C(m_world * info->field_0x0);
            info->fn_8002B278(fn_8040B618(m_world, info->field_0x14));
            const Fn8040Vector3 *direction;
            if (info->field_0x2C == 1 || info->field_0x2C == 2) {
                direction = &info->field_0x20;
            } else {
                direction = &info->field_0x14;
            }
            info->fn_8002B24C(fn_8040B618(m_world, *direction));
        }
        return true;
    }

    Fn8040Vector3 halfSize = fn_8002988C();
    int x;
    int y;
    int z;
    Fn8040Vector3 closest(fn_8002B2BC(center.x, halfSize.x + sphere->m_radius, &x),
                          fn_8002B2BC(center.y, halfSize.y + sphere->m_radius, &y),
                          fn_8002B2BC(center.z, halfSize.z + sphere->m_radius, &z));
    if (x == 1 && y == 1 && z == 1) {
        /* The centre is within radius of the faces' planes but off the box: the nearest feature
         * is an edge or a corner. */
        closest = Fn8040Vector3(fn_8002B2BC(center.x, halfSize.x, &x),
                                fn_8002B2BC(center.y, halfSize.y, &y),
                                fn_8002B2BC(center.z, halfSize.z, &z));
        int region = y * 3 + z * 9 + x;
        if (region == 0 || region == 2 || region == 6 || region == 8 || region == 18 ||
            region == 20 || region == 24 || region == 26) {
            int corner = (z == 2 ? 4 : 0) + (y == 2 ? 2 : 0) + (x == 2 ? 1 : 0);
            Fn8040Vector3 point = UnkSlot23(corner);
            if (fn_80034C1C(&point, sphere, motion, info, 0.0f)) {
                if (info != NULL) {
                    info->field_0x2C = 2;
                    info->field_0x30 = corner;
                }
                return true;
            }
            return false;
        }
        int index;
        float length;
        if (z == 1) {
            index = (y == 2 ? 2 : 0) + (x == 2 ? 1 : 0);
            length = fn_8002988C().z;
        } else if (y == 1) {
            index = 4 + (z == 2 ? 2 : 0) + (x == 2 ? 1 : 0);
            length = fn_8002988C().y;
        } else {
            index = 8 + (z == 2 ? 2 : 0) + (y == 2 ? 1 : 0);
            length = fn_8002988C().x;
        }
        UnkSegment_80020A20 edge = UnkSlot22(index);
        if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, length)) {
            if (info != NULL) {
                info->field_0x2C = 1;
                info->field_0x30 = index;
                info->fn_8002B24C(fn_8040B618(m_world, fn_8002CD30(&center, &halfSize)));
            }
            return true;
        }
        return false;
    }

    Fn8040Vector3 hitPoint;
    bool towardX = false;
    Fn8040Vector3 localMotion = fn_8040B618(m_inverseWorld, *motion);

    /* Moving towards the x face: where the sphere reaches its plane. */
    if (x == 0) {
        towardX = localMotion.x > 0.0f;
    } else if (x == 2) {
        towardX = localMotion.x < 0.0f;
    }
    if (towardX) {
        if (fn_8000A980(closest.x - center.x) <= fn_8000A980(localMotion.x)) {
            float t = (closest.x - center.x) / localMotion.x;
            hitPoint = center + localMotion * t;
            hitPoint.x += (x == 0) ? sphere->m_radius : -sphere->m_radius;
            if (fn_8000A980(hitPoint.y) <= halfSize.y && fn_8000A980(hitPoint.z) <= halfSize.z) {
                fn_8040CE38(motion, t);
                if (info != NULL) {
                    info->fn_8002B29C(m_world * hitPoint);
                    if (x == 0) {
                        info->fn_8002B278(Fn8040Vector3(
                            -m_world.values[0][0], -m_world.values[1][0], -m_world.values[2][0]));
                    } else {
                        info->fn_8002B278(Fn8040Vector3(m_world.values[0][0], m_world.values[1][0],
                                                        m_world.values[2][0]));
                    }
                    info->field_0xC = sphere->m_radius;
                    info->field_0x10 = 0.0f;
                    info->field_0x2C = 0;
                    info->field_0x30 = (x == 0) ? 0 : 1;
                    info->field_0x34 = 0;
                }
                return true;
            }
            UnkSegment_80020A20 edge;
            if (fn_8000A980(hitPoint.y) <= halfSize.y + sphere->m_radius &&
                fn_8000A980(hitPoint.z) <= halfSize.z) {
                int index = (hitPoint.y > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.z)) {
                    if (info != NULL) {
                        info->field_0x2C = 1;
                        info->field_0x30 = index;
                        info->fn_8002B24C(fn_8040B618(m_world, fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            if (fn_8000A980(hitPoint.y) <= halfSize.y &&
                fn_8000A980(hitPoint.z) <= halfSize.z + sphere->m_radius) {
                int index = 4 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.y)) {
                    if (info != NULL) {
                        info->field_0x2C = 1;
                        info->field_0x30 = index;
                        info->fn_8002B24C(fn_8040B618(m_world, fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            float yExcess = fn_8000A980(hitPoint.y) - halfSize.y;
            float zExcess = fn_8000A980(hitPoint.z) - halfSize.z;
            if (yExcess * yExcess + zExcess * zExcess <= sphere->m_radius * sphere->m_radius) {
                int corner = (hitPoint.x >= 0.0f ? 4 : 0) + (hitPoint.y >= 0.0f ? 2 : 0) +
                             (hitPoint.z >= 0.0f ? 1 : 0);
                Fn8040Vector3 point = UnkSlot23(corner);
                if (fn_80034C1C(&point, sphere, motion, info, 0.0f)) {
                    if (info != NULL) {
                        info->field_0x2C = 2;
                        info->field_0x30 = corner;
                    }
                    return true;
                }
                return false;
            }
        }
    }

    /* Moving towards the y face: where the sphere reaches its plane. */
    bool towardY = false;
    if (y == 0) {
        towardY = localMotion.y > 0.0f;
    } else if (y == 2) {
        towardY = localMotion.y < 0.0f;
    }
    if (towardY) {
        if (fn_8000A980(closest.y - center.y) <= fn_8000A980(localMotion.y)) {
            float t = (closest.y - center.y) / localMotion.y;
            hitPoint = center + localMotion * t;
            hitPoint.y += (y == 0) ? sphere->m_radius : -sphere->m_radius;
            if (fn_8000A980(hitPoint.x) <= halfSize.x && fn_8000A980(hitPoint.z) <= halfSize.z) {
                fn_8040CE38(motion, t);
                if (info != NULL) {
                    info->fn_8002B29C(m_world * hitPoint);
                    if (y == 0) {
                        info->fn_8002B278(Fn8040Vector3(
                            -m_world.values[0][1], -m_world.values[1][1], -m_world.values[2][1]));
                    } else {
                        info->fn_8002B278(Fn8040Vector3(m_world.values[0][1], m_world.values[1][1],
                                                        m_world.values[2][1]));
                    }
                    info->field_0xC = sphere->m_radius;
                    info->field_0x10 = 0.0f;
                    info->field_0x2C = 0;
                    int face = 3;
                    if (y == 0) {
                        face = 2;
                    }
                    info->field_0x30 = face;
                    info->field_0x34 = 0;
                }
                return true;
            }
            UnkSegment_80020A20 edge;
            if (fn_8000A980(hitPoint.x) <= halfSize.x + sphere->m_radius &&
                fn_8000A980(hitPoint.z) <= halfSize.z) {
                int index = (hitPoint.y > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.z)) {
                    if (info != NULL) {
                        info->field_0x2C = 1;
                        info->field_0x30 = index;
                        info->fn_8002B24C(fn_8040B618(m_world, fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            if (fn_8000A980(hitPoint.x) <= halfSize.x &&
                fn_8000A980(hitPoint.z) <= halfSize.z + sphere->m_radius) {
                int index = 8 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.y > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.x)) {
                    if (info != NULL) {
                        info->field_0x2C = 1;
                        info->field_0x30 = index;
                        info->fn_8002B24C(fn_8040B618(m_world, fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            float xExcess = fn_8000A980(hitPoint.x) - halfSize.x;
            float zExcess = fn_8000A980(hitPoint.z) - halfSize.z;
            if (xExcess * xExcess + zExcess * zExcess <= sphere->m_radius * sphere->m_radius) {
                int corner = (hitPoint.x >= 0.0f ? 4 : 0) + (hitPoint.y >= 0.0f ? 2 : 0) +
                             (hitPoint.z >= 0.0f ? 1 : 0);
                Fn8040Vector3 point = UnkSlot23(corner);
                if (fn_80034C1C(&point, sphere, motion, info, 0.0f)) {
                    if (info != NULL) {
                        info->field_0x2C = 2;
                        info->field_0x30 = corner;
                    }
                    return true;
                }
                return false;
            }
        }
    }

    /* Moving towards the z face: where the sphere reaches its plane. */
    bool towardZ = false;
    if (z == 0) {
        towardZ = localMotion.z > 0.0f;
    } else if (z == 2) {
        towardZ = localMotion.z < 0.0f;
    }
    if (towardZ) {
        if (fn_8000A980(closest.z - center.z) <= fn_8000A980(localMotion.z)) {
            float t = (closest.z - center.z) / localMotion.z;
            hitPoint = center + localMotion * t;
            hitPoint.z += (z == 0) ? sphere->m_radius : -sphere->m_radius;
            if (fn_8000A980(hitPoint.x) <= halfSize.x && fn_8000A980(hitPoint.y) <= halfSize.y) {
                fn_8040CE38(motion, t);
                if (info != NULL) {
                    info->fn_8002B29C(m_world * hitPoint);
                    if (z == 0) {
                        info->fn_8002B278(Fn8040Vector3(
                            -m_world.values[0][2], -m_world.values[1][2], -m_world.values[2][2]));
                    } else {
                        info->fn_8002B278(Fn8040Vector3(m_world.values[0][2], m_world.values[1][2],
                                                        m_world.values[2][2]));
                    }
                    info->field_0xC = sphere->m_radius;
                    info->field_0x10 = 0.0f;
                    info->field_0x2C = 0;
                    int face = 5;
                    if (z == 0) {
                        face = 4;
                    }
                    info->field_0x30 = face;
                    info->field_0x34 = 0;
                }
                return true;
            }
            UnkSegment_80020A20 edge;
            if (fn_8000A980(hitPoint.x) <= halfSize.x + sphere->m_radius &&
                fn_8000A980(hitPoint.y) <= halfSize.y) {
                int index = 4 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.y)) {
                    if (info != NULL) {
                        info->field_0x2C = 1;
                        info->field_0x30 = index;
                        info->fn_8002B24C(fn_8040B618(m_world, fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            if (fn_8000A980(hitPoint.x) <= halfSize.x &&
                fn_8000A980(hitPoint.y) <= halfSize.y + sphere->m_radius) {
                int index = 8 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.y > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.x)) {
                    if (info != NULL) {
                        info->field_0x2C = 1;
                        info->field_0x30 = index;
                        info->fn_8002B24C(fn_8040B618(m_world, fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            float xExcess = fn_8000A980(hitPoint.x) - halfSize.x;
            float yExcess = fn_8000A980(hitPoint.y) - halfSize.y;
            if (xExcess * xExcess + yExcess * yExcess <= sphere->m_radius * sphere->m_radius) {
                int corner = (hitPoint.x >= 0.0f ? 4 : 0) + (hitPoint.y >= 0.0f ? 2 : 0) +
                             (hitPoint.z >= 0.0f ? 1 : 0);
                Fn8040Vector3 point = UnkSlot23(corner);
                if (fn_80034C1C(&point, sphere, motion, info, 0.0f)) {
                    if (info != NULL) {
                        info->field_0x2C = 2;
                        info->field_0x30 = corner;
                    }
                    return true;
                }
                return false;
            }
        }
    }
    return false;
}

void RangeBox::UnkSlot18(const Fn8040Vector3 *position, const UnkRotation3 *rotation, int arg2) {
    m_world = fn_8040B034(*position);
    fn_8001E070(&m_world, rotation, arg2);
    m_world *= fn_8040B034(UnkSlot1());
    fn_8001E070(&m_world, UnkSlot2(), UnkSlot3());
    field_0x4.x = *fn_8040C17C(&m_world, 0, 3);
    field_0x4.y = *fn_8040C17C(&m_world, 1, 3);
    field_0x4.z = *fn_8040C17C(&m_world, 2, 3);
    m_inverseWorld = fn_8040BEF8(&m_world);
}

void RangeBox::UnkSlot19(const Fn8040Matrix34 *matrix) {
    m_world = fn_8001E044(*matrix, fn_8040B034(UnkSlot1()));
    fn_8001E070(&m_world, UnkSlot2(), UnkSlot3());
    field_0x4.x = *fn_8040C17C(&m_world, 0, 3);
    field_0x4.y = *fn_8040C17C(&m_world, 1, 3);
    field_0x4.z = *fn_8040C17C(&m_world, 2, 3);
    m_inverseWorld = fn_8040BEF8(&m_world);
}

void RangeBox::UnkSlot20() {
    Fn8040Vector3 halfSize = fn_8002988C();
    field_0x10 =
        std::sqrt(halfSize.x * halfSize.x + halfSize.y * halfSize.y + halfSize.z * halfSize.z);
}

void RangeBox::UnkSlot7(const Fn8040Vector3 *vector) {
    Fn8040Vector3 center = UnkSlot1();
    center.x *= vector->x;
    center.y *= vector->y;
    center.z *= vector->z;
    UnkSlot5(&center);
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->UnkSlot7());
    }
    Fn8040Vector3 halfSize = fn_8002988C();
    UnkSlot8(halfSize.x * vector->x, halfSize.y * vector->y, halfSize.z * vector->z);
}

void RangeBox::UnkSlot4(float *out0, float *out1, float *out2) {
    Fn8040Vector3 halfSize = fn_8002988C();
    if (out0 != NULL) {
        *out0 = halfSize.x;
    }
    if (out1 != NULL) {
        *out1 = halfSize.y;
    }
    if (out2 != NULL) {
        *out2 = halfSize.z;
    }
}

void RangeBox::UnkSlot8(float x, float y, float z) {
    Fn8040Vector3 halfSize(x, y, z);
    fn_8002B34C(&halfSize);
    UnkSlot20();
}

bool RangeBox::fn_8002A704(const Fn8040Vector3 *center, UnkProbeHitPart_8001E9E8 *info,
                           float radius) {
    Fn8040Vector3 halfSize = fn_8002988C();
    int x;
    int y;
    int z;
    Fn8040Vector3 closest(fn_8002B2BC(center->x, halfSize.x, &x),
                          fn_8002B2BC(center->y, halfSize.y, &y),
                          fn_8002B2BC(center->z, halfSize.z, &z));
    float reach = 0.001f + radius;
    if (fn_8040D180(closest, *center) <= reach * reach) {
        if (info == NULL) {
            return true;
        }
    } else {
        return false;
    }

    int region = y * 3 + z * 9 + x;
    if (region == 13) {
        if (info != NULL) {
            info->fn_8002B29C(*center);
            info->field_0xC = 0.0f;
            if (field_0x4 == *center) {
                info->field_0x2C = 4;
                switch (SmallestAxis(halfSize.x, halfSize.y, halfSize.z)) {
                case 0:
                    info->fn_8002B278(Fn8040Vector3(1.0f, 0.0f, 0.0f));
                    info->field_0x10 = -halfSize.x - radius;
                    break;
                case 1:
                    info->fn_8002B278(Fn8040Vector3(0.0f, 1.0f, 0.0f));
                    info->field_0x10 = -halfSize.y - radius;
                    break;
                case 2:
                    info->fn_8002B278(Fn8040Vector3(0.0f, 0.0f, 1.0f));
                    info->field_0x10 = -halfSize.z - radius;
                    break;
                }
            } else {
                info->field_0x2C = 3;
                float dx = halfSize.x - fn_8000A980(center->x);
                float dy = halfSize.y - fn_8000A980(center->y);
                float dz = halfSize.z - fn_8000A980(center->z);
                switch (SmallestAxis(dx, dy, dz)) {
                case 0:
                    info->fn_8002B278(Fn8040Vector3(center->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
                    info->field_0x10 = -dx - radius;
                    break;
                case 1:
                    info->fn_8002B278(Fn8040Vector3(0.0f, center->y < 0.0f ? -1.0f : 1.0f, 0.0f));
                    info->field_0x10 = -dy - radius;
                    break;
                case 2:
                    info->fn_8002B278(Fn8040Vector3(0.0f, 0.0f, center->z < 0.0f ? -1.0f : 1.0f));
                    info->field_0x10 = -dz - radius;
                    break;
                }
            }
        }
        return true;
    } else if (region == 4 || region == 22) {
        float distance = center->z - (region == 4 ? -halfSize.z : halfSize.z);
        if (fn_8000A980(distance) < reach) {
            Fn8040Vector3 offset(0.0f, 0.0f, distance);
            if (info != NULL) {
                info->fn_8002B29C(*center - offset);
                info->field_0xC = fn_8000A980(distance);
                info->field_0x10 = info->fn_8002B270() - radius;
                info->field_0x2C = 0;
                info->fn_8002B278(Fn8040Vector3(0.0f, 0.0f, distance < 0.0f ? -1.0f : 1.0f));
            }
            return true;
        }
        return false;
    } else if (region == 10 || region == 16) {
        float distance = center->y - (region == 10 ? -halfSize.y : halfSize.y);
        if (fn_8000A980(distance) < reach) {
            Fn8040Vector3 offset(0.0f, distance, 0.0f);
            if (info != NULL) {
                info->fn_8002B29C(*center - offset);
                info->field_0xC = fn_8000A980(distance);
                info->field_0x10 = info->fn_8002B270() - radius;
                info->field_0x2C = 0;
                info->fn_8002B278(Fn8040Vector3(0.0f, distance < 0.0f ? -1.0f : 1.0f, 0.0f));
            }
            return true;
        }
        return false;
    } else if (region == 12 || region == 14) {
        float distance = center->x - (region == 12 ? -halfSize.x : halfSize.x);
        if (fn_8000A980(distance) < reach) {
            Fn8040Vector3 offset(distance, 0.0f, 0.0f);
            if (info != NULL) {
                info->fn_8002B29C(*center - offset);
                info->field_0xC = fn_8000A980(distance);
                info->field_0x10 = info->fn_8002B270() - radius;
                info->field_0x2C = 0;
                info->fn_8002B278(Fn8040Vector3(distance < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
            }
            return true;
        }
        return false;
    } else if (region == 0 || region == 2 || region == 6 || region == 8 || region == 18 ||
               region == 20 || region == 24 || region == 26) {
        Fn8040Vector3 corner(x == 0 ? -halfSize.x : halfSize.x, y == 0 ? -halfSize.y : halfSize.y,
                             z == 0 ? -halfSize.z : halfSize.z);
        float distanceSq = fn_8040D180(corner, *center);
        /* Matching workaround: the reach is computed and squared again in this branch. The
         * original multiplies it afresh here (fmuls f0,f31,f31) instead of reusing the square
         * from the first test, which a reuse of the outer reach gives. Revisit if a natural form
         * of the first test stops the compiler from sharing the square. */
        float reach = 0.001f + radius;
        if (distanceSq < reach * reach) {
            if (info != NULL) {
                info->fn_8002B29C(corner);
                info->field_0xC = std::sqrt(distanceSq);
                info->field_0x10 = info->fn_8002B270() - radius;
                info->field_0x2C = 2;
                info->fn_8002B278(fn_8040CEE8(*center - corner));
                info->fn_8002B24C(fn_8002CD30(center, &halfSize));
            }
            return true;
        }
        return false;
    } else {
        UnkSegment_80020A20 edge;
        switch (x) {
        case 0:
            edge.start.x = -halfSize.x;
            edge.end.x = -halfSize.x;
            break;
        case 1:
            edge.end.x = halfSize.x;
            edge.start.x = -halfSize.x;
            break;
        case 2:
            edge.start.x = halfSize.x;
            edge.end.x = halfSize.x;
            break;
        }
        switch (y) {
        case 0:
            edge.start.y = -halfSize.y;
            edge.end.y = -halfSize.y;
            break;
        case 1:
            edge.end.y = halfSize.y;
            edge.start.y = -halfSize.y;
            break;
        case 2:
            edge.start.y = halfSize.y;
            edge.end.y = halfSize.y;
            break;
        }
        switch (z) {
        case 0:
            edge.start.z = -halfSize.z;
            edge.end.z = -halfSize.z;
            break;
        case 1:
            edge.end.z = halfSize.z;
            edge.start.z = -halfSize.z;
            break;
        case 2:
            edge.start.z = halfSize.z;
            edge.end.z = halfSize.z;
            break;
        }
        Fn8040Vector3 nearest;
        float distanceSq = fn_8003C660(center, &edge, &nearest);
        /* Matching workaround: the reach is computed and squared again in this branch. The
         * original multiplies it afresh here (fmuls f0,f31,f31) instead of reusing the square
         * from the first test, which a reuse of the outer reach gives. Revisit if a natural form
         * of the first test stops the compiler from sharing the square. */
        float reach = 0.001f + radius;
        if (distanceSq < reach * reach) {
            if (info != NULL) {
                info->fn_8002B29C(nearest);
                info->field_0xC = std::sqrt(distanceSq);
                info->field_0x10 = info->fn_8002B270() - radius;
                info->field_0x2C = 1;
                info->fn_8002B278(fn_8040CEE8(*center - nearest));
                float dx = fn_8000A980(center->x) - halfSize.x;
                float dy = fn_8000A980(center->y) - halfSize.y;
                float dz = fn_8000A980(center->z) - halfSize.z;
                if (x == 1) {
                    if (dz < dy) {
                        info->fn_8002B24C(
                            Fn8040Vector3(0.0f, center->y < 0.0f ? -1.0f : 1.0f, 0.0f));
                    } else {
                        info->fn_8002B24C(
                            Fn8040Vector3(0.0f, 0.0f, center->z < 0.0f ? -1.0f : 1.0f));
                    }
                } else if (y == 1) {
                    if (dz < dx) {
                        info->fn_8002B24C(
                            Fn8040Vector3(center->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
                    } else {
                        info->fn_8002B24C(
                            Fn8040Vector3(0.0f, 0.0f, center->z < 0.0f ? -1.0f : 1.0f));
                    }
                } else if (dy < dx) {
                    info->fn_8002B24C(Fn8040Vector3(center->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
                } else {
                    info->fn_8002B24C(Fn8040Vector3(0.0f, center->y < 0.0f ? -1.0f : 1.0f, 0.0f));
                }
            }
            return true;
        }
        return false;
    }
}

namespace {

bool TestSphere(RangeBase *range, RangeBase *other) {
    RangeBox *box = static_cast<RangeBox *>(range);
    RangeSphere *sphere = static_cast<RangeSphere *>(other);
    if (box->fn_80029118(sphere)) {
        Fn8040Vector3 center = box->m_inverseWorld * sphere->field_0x4;
        return box->fn_8002A704(&center, NULL, sphere->UnkSlot22());
    }
    return false;
}

} // namespace

const Fn8040Matrix34 *RangeBox::fn_8002A674() {
    return &m_world;
}

namespace {

bool TestBox(RangeBase *range, RangeBase *other) {
    RangeBox *box = static_cast<RangeBox *>(range);
    RangeBox *otherBox = static_cast<RangeBox *>(other);
    if (box->fn_80029118(otherBox)) {
        /* The other box's axes and centre in this box's space, then the separating axis test:
         * this box's three axes, the other box's three axes and the nine cross products of
         * one axis of each. */
        Fn8040Matrix34 rotation = fn_8001E044(box->m_inverseWorld, *otherBox->fn_8002A674());
        Fn8040Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Fn8040Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Fn8040Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        Fn8040Vector3 offset =
            fn_8040B618(box->m_inverseWorld, otherBox->field_0x4 - box->field_0x4);
        /* Matching workaround: each half-size vector is copied once more through an explicit
         * temporary. The original reserves 16 more bytes of stack here (frame 0x120 against 0x110)
         * than plain or direct initialisation from fn_8002988C's result gives. Revisit if
         * fn_8002988C turns out to return a reference or a different type. */
        Fn8040Vector3 a = Fn8040Vector3(box->fn_8002988C());
        Fn8040Vector3 b = Fn8040Vector3(otherBox->fn_8002988C());
        float extent;
        float distance;

        extent = 0.001f + (a.x + b.x * fn_8000A980(axisX.x) + b.y * fn_8000A980(axisY.x) +
                           b.z * fn_8000A980(axisZ.x));
        if (fn_8000A980(offset.x) > extent) {
            return false;
        }

        extent = 0.001f + (a.y + b.x * fn_8000A980(axisX.y) + b.y * fn_8000A980(axisY.y) +
                           b.z * fn_8000A980(axisZ.y));
        if (fn_8000A980(offset.y) > extent) {
            return false;
        }

        extent = 0.001f + (a.z + b.x * fn_8000A980(axisX.z) + b.y * fn_8000A980(axisY.z) +
                           b.z * fn_8000A980(axisZ.z));
        if (fn_8000A980(offset.z) > extent) {
            return false;
        }

        distance = fn_8040CF90(offset, axisX);
        extent = 0.001f + (b.x + a.x * fn_8000A980(axisX.x) + a.y * fn_8000A980(axisX.y) +
                           a.z * fn_8000A980(axisX.z));
        if (fn_8000A980(distance) > extent) {
            return false;
        }

        distance = fn_8040CF90(offset, axisY);
        extent = 0.001f + (b.y + a.x * fn_8000A980(axisY.x) + a.y * fn_8000A980(axisY.y) +
                           a.z * fn_8000A980(axisY.z));
        if (fn_8000A980(distance) > extent) {
            return false;
        }

        distance = fn_8040CF90(offset, axisZ);
        extent = 0.001f + (b.z + a.x * fn_8000A980(axisZ.x) + a.y * fn_8000A980(axisZ.y) +
                           a.z * fn_8000A980(axisZ.z));
        if (fn_8000A980(distance) > extent) {
            return false;
        }

        extent = 0.001f + (a.y * fn_8000A980(axisX.z) + a.z * fn_8000A980(axisX.y) +
                           b.y * fn_8000A980(axisZ.x) + b.z * fn_8000A980(axisY.x));
        if (fn_8000A980(-offset.y * axisX.z + offset.z * axisX.y) > extent) {
            return false;
        }

        extent = 0.001f + (a.y * fn_8000A980(axisY.z) + a.z * fn_8000A980(axisY.y) +
                           b.z * fn_8000A980(axisX.x) + b.x * fn_8000A980(axisZ.x));
        if (fn_8000A980(-offset.y * axisY.z + offset.z * axisY.y) > extent) {
            return false;
        }

        extent = 0.001f + (a.y * fn_8000A980(axisZ.z) + a.z * fn_8000A980(axisZ.y) +
                           b.x * fn_8000A980(axisY.x) + b.y * fn_8000A980(axisX.x));
        if (fn_8000A980(-offset.y * axisZ.z + offset.z * axisZ.y) > extent) {
            return false;
        }

        extent = 0.001f + (a.z * fn_8000A980(axisX.x) + a.x * fn_8000A980(axisX.z) +
                           b.y * fn_8000A980(axisZ.y) + b.z * fn_8000A980(axisY.y));
        if (fn_8000A980(-offset.z * axisX.x + offset.x * axisX.z) > extent) {
            return false;
        }

        extent = 0.001f + (a.z * fn_8000A980(axisY.x) + a.x * fn_8000A980(axisY.z) +
                           b.z * fn_8000A980(axisX.y) + b.x * fn_8000A980(axisZ.y));
        if (fn_8000A980(-offset.z * axisY.x + offset.x * axisY.z) > extent) {
            return false;
        }

        extent = 0.001f + (a.z * fn_8000A980(axisZ.x) + a.x * fn_8000A980(axisZ.z) +
                           b.x * fn_8000A980(axisY.y) + b.y * fn_8000A980(axisX.y));
        if (fn_8000A980(-offset.z * axisZ.x + offset.x * axisZ.z) > extent) {
            return false;
        }

        extent = 0.001f + (a.x * fn_8000A980(axisX.y) + a.y * fn_8000A980(axisX.x) +
                           b.y * fn_8000A980(axisZ.z) + b.z * fn_8000A980(axisY.z));
        if (fn_8000A980(-offset.x * axisX.y + offset.y * axisX.x) > extent) {
            return false;
        }

        extent = 0.001f + (a.x * fn_8000A980(axisY.y) + a.y * fn_8000A980(axisY.x) +
                           b.z * fn_8000A980(axisX.z) + b.x * fn_8000A980(axisZ.z));
        if (fn_8000A980(-offset.x * axisY.y + offset.y * axisY.x) > extent) {
            return false;
        }

        extent = 0.001f + (a.x * fn_8000A980(axisZ.y) + a.y * fn_8000A980(axisZ.x) +
                           b.x * fn_8000A980(axisY.z) + b.y * fn_8000A980(axisX.z));
        return !(fn_8000A980(-offset.x * axisZ.y + offset.y * axisZ.x) > extent);
    }
    return false;
}

} // namespace

void RangeBox::fn_80029DA8(const Fn8040Vector3 *point, int *x, int *y, int *z, int *region) {
    const Fn8040Vector3 &halfSize = fn_8002988C();
    if (point->x < -halfSize.x) {
        *x = 0;
    } else if (halfSize.x < point->x) {
        *x = 2;
    } else {
        *x = 1;
    }
    *region = *x;
    if (point->y < -halfSize.y) {
        *y = 0;
    } else if (halfSize.y < point->y) {
        *y = 2;
    } else {
        *y = 1;
    }
    *region += *y * 3;
    if (point->z < -halfSize.z) {
        *z = 0;
    } else if (halfSize.z < point->z) {
        *z = 2;
    } else {
        *z = 1;
    }
    *region += *z * 9;
}

UnkSegment_80020A20 RangeBox::UnkSlot22(int index) {
    UnkSegment_80020A20 edge;
    Fn8040Vector3 center(m_world.values[0][3], m_world.values[1][3], m_world.values[2][3]);
    if (index >= 0 && index <= 3) {
        float x = (index & 1) ? fn_8002988C().x : -fn_8002988C().x;
        AddVector(&center,
                  Fn8040Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) *
                      x);
        float y = (index & 2) ? fn_8002988C().y : -fn_8002988C().y;
        AddVector(&center,
                  Fn8040Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) *
                      y);
        edge.start = center + Fn8040Vector3(m_world.values[0][2], m_world.values[1][2],
                                            m_world.values[2][2]) *
                                  -fn_8002988C().z;
        edge.end = center +
                   Fn8040Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) *
                       fn_8002988C().z;
        return edge;
    }
    if (index >= 4 && index <= 7) {
        float x = ((index - 4) & 1) ? fn_8002988C().x : -fn_8002988C().x;
        AddVector(&center,
                  Fn8040Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) *
                      x);
        float z = ((index - 4) & 2) ? fn_8002988C().z : -fn_8002988C().z;
        AddVector(&center,
                  Fn8040Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) *
                      z);
        edge.start = center + Fn8040Vector3(m_world.values[0][1], m_world.values[1][1],
                                            m_world.values[2][1]) *
                                  -fn_8002988C().y;
        edge.end = center +
                   Fn8040Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) *
                       fn_8002988C().y;
        return edge;
    }
    float y = ((index - 8) & 1) ? fn_8002988C().y : -fn_8002988C().y;
    AddVector(&center,
              Fn8040Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) * y);
    float z = ((index - 8) & 2) ? fn_8002988C().z : -fn_8002988C().z;
    AddVector(&center,
              Fn8040Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) * z);
    edge.start =
        center + Fn8040Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) *
                     -fn_8002988C().x;
    edge.end =
        center + Fn8040Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) *
                     fn_8002988C().x;
    return edge;
}

Fn8040Vector3 RangeBox::fn_8002988C() {
    return fn_800169F8(&m_box.m_halfSize);
}

Fn8040Vector3 RangeBox::UnkSlot23(int corner) {
    float x = (corner & 1) ? fn_8002988C().x : -fn_8002988C().x;
    Fn8040Vector3 point =
        Fn8040Vector3(m_world.values[0][3], m_world.values[1][3], m_world.values[2][3]) +
        Fn8040Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) * x;
    float y = (corner & 2) ? fn_8002988C().y : -fn_8002988C().y;
    AddVector(&point,
              Fn8040Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) * y);
    float z = (corner & 4) ? fn_8002988C().z : -fn_8002988C().z;
    AddVector(&point,
              Fn8040Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) * z);
    return point;
}

void RangeBox::UnkSlot14() {}

void RangeBox::UnkSlot6(const UnkRotation3 *rotation) {
    m_box.m_rotation = *rotation;
    UnkSlot21();
    if (!field_0x24.expired()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->UnkSlot7());
    }
}

void RangeBox::UnkSlot5(const Fn8040Vector3 *center) {
    m_box.m_center = fn_8001DFE8(center);
    UnkSlot21();
    if (!field_0x24.expired()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->UnkSlot7());
    }
}

int RangeBox::UnkSlot3() {
    return m_box.field_0x24;
}

const UnkRotation3 *RangeBox::UnkSlot2() {
    return &m_box.m_rotation;
}

Fn8040Vector3 RangeBox::UnkSlot1() {
    return fn_800169F8(&m_box.m_center);
}

UnkRotation3 RangeBox::UnkSlot0() {
    if (!field_0x24.expired()) {
        boost::shared_ptr<CharaColli::CharaColliBase> owner(field_0x24);
        owner->UnkSlot29();
        return fn_80029418(&m_world, owner->UnkSlot7());
    }
    return fn_80029418(&m_world, m_box.field_0x24);
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
