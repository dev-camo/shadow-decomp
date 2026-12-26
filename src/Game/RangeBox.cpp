/* SonicteamUSA::System::Range::RangeBox (USA (GUPE8P) 0x80029378 to 0x8002DC88), followed in the
 * link by RangeCapsule's file. Besides the class's own functions it defines UnkBox_8002DBC8's
 * constructor and keeps the out-of-line copies of inline functions that the other range files call
 * too (the hit record's accessors, the world matrix and half-size accessors and the angle helper).
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/RangeBox.h"

#include "Game/CharaColliBase.h"
#include "Game/RangeSphere.h"
#include "Game/ToRwV3d.h"
#include "Game/UnkRangeDesc_80037668.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;

UnkBox_8002DBC8::UnkBox_8002DBC8(const Vector3 &center, const Vector3 &halfSize,
                                 const UnkRotation3 &rotation, RotateOrder order)
    : m_center(ToRwV3d(center)), m_halfSize(ToRwV3d(halfSize)), m_rotation(rotation),
      m_order(order) {}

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

/* The tests of UnkSlot16, by the other range's kind (RangeBase's word at 0x14). */
bool (*s_tests[])(RangeBase *range, RangeBase *other) = {RangeBox::TestSphere, RangeBox::TestBox};

} // namespace

RangeBox::RangeBox(const UnkRangeDesc_80037668 &desc, const Vector3 *position,
                   const UnkRotation3 *rotation, RotateOrder order,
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
            hit = UnkSlot12(UnkSphere_80021C04(&other->field_0x4, radius), otherInfo);
        }
        return hit;
    }
    }
    return false;
}

bool RangeBox::UnkSlot10(const Line *segment, UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + field_0x10;
    if (DistanceSquaredToSegment(&field_0x4, segment, NULL) > reach * reach) {
        return false;
    }
    Line local(m_inverseWorld * segment->start, m_inverseWorld * segment->end);
    bool hit = fn_8002CFAC(&local, info);
    if (hit && info != NULL) {
        info->SetPoint(m_world * info->m_point);
        info->SetNormal(m_world.TransformDirection(info->m_normal));
        info->SetFaceNormal(m_world.TransformDirection(info->GetFaceNormal()));
    }
    return hit;
}

bool RangeBox::UnkSlot11(const Line *segment, UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + field_0x10;
    if (!fn_80028F64(&field_0x4, segment, reach * reach, NULL, NULL)) {
        return false;
    }
    Line local(m_inverseWorld * segment->start, m_inverseWorld * segment->end);
    bool hit = fn_8002CFAC(&local, info);
    if (hit && info != NULL) {
        info->SetPoint(m_world * info->m_point);
        info->SetNormal(m_world.TransformDirection(info->m_normal));
        info->SetFaceNormal(m_world.TransformDirection(info->GetFaceNormal()));
    }
    return hit;
}

bool RangeBox::fn_8002CFAC(const Line *segment, UnkProbeHitPart_8001E9E8 *info) {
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

    Vector3 direction = segment->end - segment->start;
    if (startRegion == 13) {
        /* The segment starts inside the box. */
        if (info != NULL) {
            info->SetPoint(segment->start);
            info->m_distance = 0.0f;
            info->SetSeparation(info->GetDistance());
            info->SetNormal(-direction.Normalized());
            info->m_kind = PROBE_HIT_INSIDE;
        }
        return true;
    }

    Vector3 halfSize = fn_8002988C();
    if ((startRegion == 12 && endRegion == 14) || (startRegion == 14 && endRegion == 12) ||
        (startRegion == 10 && endRegion == 16) || (startRegion == 16 && endRegion == 10) ||
        (startRegion == 4 && endRegion == 22) || (startRegion == 22 && endRegion == 4)) {
        /* The segment crosses the box from one face to the opposite face. */
        if (info != NULL) {
            float t;
#ifndef SHADOW_MATCHING
            /* One of the three branches always sets t, which the compiler cannot see. */
            t = 0.0f;
#endif
            if (startRegion == 12 || startRegion == 14) {
                t = ((startX == 0 ? -halfSize.x : halfSize.x) - segment->start.x) / direction.x;
                if (startRegion == 12) {
                    info->SetNormal(Vector3(-1.0f, 0.0f, 0.0f));
                }
                if (startRegion == 14) {
                    info->SetNormal(Vector3(1.0f, 0.0f, 0.0f));
                }
            } else if (startRegion == 10 || startRegion == 16) {
                t = ((startY == 0 ? -halfSize.y : halfSize.y) - segment->start.y) / direction.y;
                if (startRegion == 10) {
                    info->SetNormal(Vector3(0.0f, -1.0f, 0.0f));
                }
                if (startRegion == 16) {
                    info->SetNormal(Vector3(0.0f, 1.0f, 0.0f));
                }
            } else if (startRegion == 4 || startRegion == 22) {
                t = ((startZ == 0 ? -halfSize.z : halfSize.z) - segment->start.z) / direction.z;
                if (startRegion == 4) {
                    info->SetNormal(Vector3(0.0f, 0.0f, -1.0f));
                }
                if (startRegion == 22) {
                    info->SetNormal(Vector3(0.0f, 0.0f, 1.0f));
                }
            }
            info->SetPoint(segment->start + direction * t);
            info->m_distance = t * direction.Length();
            info->SetSeparation(info->GetDistance());
            info->m_kind = PROBE_HIT_FACE;
        }
        return true;
    }

    /* Otherwise the segment can enter through a face on the start's side: test each such face's
     * plane. These tests store into info without a null test. */
    if (startX == 0 || startX == 2) {
        float t = ((startX == 0 ? -halfSize.x : halfSize.x) - segment->start.x) / direction.x;
        Vector3 hit = segment->start + direction * t;
        if (std::fabs(hit.y) < halfSize.y && std::fabs(hit.z) < halfSize.z) {
            info->SetPoint(hit);
            info->m_distance = t * direction.Length();
            info->SetSeparation(info->GetDistance());
            info->m_kind = PROBE_HIT_FACE;
            if (startX == 0) {
                info->SetNormal(Vector3(-1.0f, 0.0f, 0.0f));
            }
            if (startX == 2) {
                info->SetNormal(Vector3(1.0f, 0.0f, 0.0f));
            }
            return true;
        }
    }
    if (startY == 0 || startY == 2) {
        float t = ((startY == 0 ? -halfSize.y : halfSize.y) - segment->start.y) / direction.y;
        Vector3 hit = segment->start + direction * t;
        if (std::fabs(hit.x) < halfSize.x && std::fabs(hit.z) < halfSize.z) {
            info->SetPoint(hit);
            info->m_distance = t * direction.Length();
            info->SetSeparation(info->GetDistance());
            info->m_kind = PROBE_HIT_FACE;
            if (startY == 0) {
                info->SetNormal(Vector3(0.0f, -1.0f, 0.0f));
            }
            if (startY == 2) {
                info->SetNormal(Vector3(0.0f, 1.0f, 0.0f));
            }
            return true;
        }
    }
    if (startZ == 0 || startZ == 2) {
        float t = ((startZ == 0 ? -halfSize.z : halfSize.z) - segment->start.z) / direction.z;
        Vector3 hit = segment->start + direction * t;
        if (std::fabs(hit.x) < halfSize.x && std::fabs(hit.y) < halfSize.y) {
            info->SetPoint(hit);
            info->m_distance = t * direction.Length();
            info->SetSeparation(info->GetDistance());
            info->m_kind = PROBE_HIT_FACE;
            if (startZ == 0) {
                info->SetNormal(Vector3(0.0f, 0.0f, -1.0f));
            }
            if (startZ == 2) {
                info->SetNormal(Vector3(0.0f, 0.0f, 1.0f));
            }
            return true;
        }
    }
    return false;
}

bool RangeBox::UnkSlot12(const UnkSphere_80021C04 &sphere, UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + (sphere.m_radius + field_0x10);
    if (DistanceSquared(field_0x4, sphere.m_center) > reach * reach) {
        return false;
    }
    Vector3 center = m_inverseWorld * sphere.m_center;
    bool hit = fn_8002A704(&center, info, sphere.m_radius);
    if (hit && info != NULL) {
        info->SetPoint(m_world * info->m_point);
        info->SetNormal(m_world.TransformDirection(info->m_normal));
        info->SetFaceNormal(m_world.TransformDirection(info->GetFaceNormal()));
    }
    return hit;
}

Vector3 RangeBox::fn_8002CD30(const Vector3 *point, const Vector3 *halfSize) {
    float x = std::fabs(point->x) - halfSize->x;
    float y = std::fabs(point->y) - halfSize->y;
    float z = std::fabs(point->z) - halfSize->z;
    if (x < y) {
        if (z < y) {
            return Vector3(0.0f, point->y < 0.0f ? -1.0f : 1.0f, 0.0f);
        }
        return Vector3(0.0f, 0.0f, point->z < 0.0f ? -1.0f : 1.0f);
    }
    if (z < x) {
        return Vector3(point->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f);
    }
    return Vector3(0.0f, 0.0f, point->z < 0.0f ? -1.0f : 1.0f);
}

bool RangeBox::UnkSlot13(const UnkSphere_80021C04 *sphere, Vector3 *motion,
                         UnkProbeHitPart_8001E9E8 *info) {
    float reach = 0.001f + (sphere->m_radius + field_0x10);
    Line path(sphere->m_center, sphere->m_center + *motion);
    if (DistanceSquaredToSegment(&field_0x4, &path, NULL) > reach * reach) {
        return false;
    }
    Vector3 center = m_inverseWorld * sphere->m_center;
    if (fn_8002A704(&center, info, sphere->m_radius)) {
        /* Already touching: no motion. */
        motion->Clear();
        if (info != NULL) {
            info->SetPoint(m_world * info->m_point);
            info->SetNormal(m_world.TransformDirection(info->m_normal));
            info->SetFaceNormal(m_world.TransformDirection(info->GetFaceNormal()));
        }
        return true;
    }

    const Vector3 halfSize = fn_8002988C();
    int x;
    int y;
    int z;
    Vector3 closest(fn_8002B2BC(center.x, halfSize.x + sphere->m_radius, &x),
                    fn_8002B2BC(center.y, halfSize.y + sphere->m_radius, &y),
                    fn_8002B2BC(center.z, halfSize.z + sphere->m_radius, &z));
    if (x == 1 && y == 1 && z == 1) {
        /* The centre is within radius of the faces' planes but off the box: the nearest feature
         * is an edge or a corner. */
        closest =
            Vector3(fn_8002B2BC(center.x, halfSize.x, &x), fn_8002B2BC(center.y, halfSize.y, &y),
                    fn_8002B2BC(center.z, halfSize.z, &z));
        int region = y * 3 + z * 9 + x;
        int featureIndex;
        if (region == 0 || region == 2 || region == 6 || region == 8 || region == 18 ||
            region == 20 || region == 24 || region == 26) {
            featureIndex = (z == 2 ? 4 : 0) + (y == 2 ? 2 : 0) + (x == 2 ? 1 : 0);
            Vector3 point = UnkSlot23(featureIndex);
            if (fn_80034C1C(point, sphere, motion, info, 0.0f)) {
                if (info != NULL) {
                    info->m_kind = PROBE_HIT_CORNER;
                    info->m_index = featureIndex;
                }
                return true;
            }
            return false;
        }
        float length;
        if (z == 1) {
            featureIndex = (y == 2 ? 2 : 0) + (x == 2 ? 1 : 0);
            length = fn_8002988C().z;
        } else if (y == 1) {
            featureIndex = 4 + (z == 2 ? 2 : 0) + (x == 2 ? 1 : 0);
            length = fn_8002988C().y;
        } else {
            featureIndex = 8 + (z == 2 ? 2 : 0) + (y == 2 ? 1 : 0);
            length = fn_8002988C().x;
        }
        Line edge = UnkSlot22(featureIndex);
        if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, length)) {
            if (info != NULL) {
                info->m_kind = PROBE_HIT_EDGE;
                info->m_index = featureIndex;
                info->SetFaceNormal(m_world.TransformDirection(fn_8002CD30(&center, &halfSize)));
            }
            return true;
        }
        return false;
    }

    Vector3 hitPoint;
    bool towardX = false;
    Vector3 localMotion = m_inverseWorld.TransformDirection(*motion);

    /* Moving towards the x face: where the sphere reaches its plane. */
    if (x == 0) {
        towardX = localMotion.x > 0.0f;
    } else if (x == 2) {
        towardX = localMotion.x < 0.0f;
    }
    if (towardX) {
        if (std::fabs(closest.x - center.x) <= std::fabs(localMotion.x)) {
            float t = (closest.x - center.x) / localMotion.x;
            hitPoint = center + localMotion * t;
            hitPoint.x += (x == 0) ? sphere->m_radius : -sphere->m_radius;
            if (std::fabs(hitPoint.y) <= halfSize.y && std::fabs(hitPoint.z) <= halfSize.z) {
                *motion *= t;
                if (info != NULL) {
                    info->SetPoint(m_world * hitPoint);
                    if (x == 0) {
                        info->SetNormal(Vector3(-m_world.values[0][0], -m_world.values[1][0],
                                                -m_world.values[2][0]));
                    } else {
                        info->SetNormal(Vector3(m_world.values[0][0], m_world.values[1][0],
                                                m_world.values[2][0]));
                    }
                    info->m_distance = sphere->m_radius;
                    info->SetSeparation(0.0f);
                    info->m_kind = PROBE_HIT_FACE;
                    info->m_index = (x == 0) ? 0 : 1;
                    info->field_0x34 = 0;
                }
                return true;
            }
            Line edge;
            if (std::fabs(hitPoint.y) <= halfSize.y + sphere->m_radius &&
                std::fabs(hitPoint.z) <= halfSize.z) {
                int index = (hitPoint.y > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.z)) {
                    if (info != NULL) {
                        info->m_kind = PROBE_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            if (std::fabs(hitPoint.y) <= halfSize.y &&
                std::fabs(hitPoint.z) <= halfSize.z + sphere->m_radius) {
                int index = 4 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.y)) {
                    if (info != NULL) {
                        info->m_kind = PROBE_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            float yExcess = std::fabs(hitPoint.y) - halfSize.y;
            float zExcess = std::fabs(hitPoint.z) - halfSize.z;
            if (yExcess * yExcess + zExcess * zExcess <= sphere->m_radius * sphere->m_radius) {
                int corner = (hitPoint.x >= 0.0f ? 4 : 0) + (hitPoint.y >= 0.0f ? 2 : 0) +
                             (hitPoint.z >= 0.0f ? 1 : 0);
                Vector3 point = UnkSlot23(corner);
                if (fn_80034C1C(point, sphere, motion, info, 0.0f)) {
                    if (info != NULL) {
                        info->m_kind = PROBE_HIT_CORNER;
                        info->m_index = corner;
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
        if (std::fabs(closest.y - center.y) <= std::fabs(localMotion.y)) {
            float t = (closest.y - center.y) / localMotion.y;
            hitPoint = center + localMotion * t;
            hitPoint.y += (y == 0) ? sphere->m_radius : -sphere->m_radius;
            if (std::fabs(hitPoint.x) <= halfSize.x && std::fabs(hitPoint.z) <= halfSize.z) {
                *motion *= t;
                if (info != NULL) {
                    info->SetPoint(m_world * hitPoint);
                    if (y == 0) {
                        info->SetNormal(Vector3(-m_world.values[0][1], -m_world.values[1][1],
                                                -m_world.values[2][1]));
                    } else {
                        info->SetNormal(Vector3(m_world.values[0][1], m_world.values[1][1],
                                                m_world.values[2][1]));
                    }
                    info->m_distance = sphere->m_radius;
                    info->SetSeparation(0.0f);
                    info->m_kind = PROBE_HIT_FACE;
                    int face = 3;
                    if (y == 0) {
                        face = 2;
                    }
                    info->m_index = face;
                    info->field_0x34 = 0;
                }
                return true;
            }
            Line edge;
            if (std::fabs(hitPoint.x) <= halfSize.x + sphere->m_radius &&
                std::fabs(hitPoint.z) <= halfSize.z) {
                int index = (hitPoint.y > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.z)) {
                    if (info != NULL) {
                        info->m_kind = PROBE_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            if (std::fabs(hitPoint.x) <= halfSize.x &&
                std::fabs(hitPoint.z) <= halfSize.z + sphere->m_radius) {
                int index = 8 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.y > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.x)) {
                    if (info != NULL) {
                        info->m_kind = PROBE_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            float xExcess = std::fabs(hitPoint.x) - halfSize.x;
            float zExcess = std::fabs(hitPoint.z) - halfSize.z;
            if (xExcess * xExcess + zExcess * zExcess <= sphere->m_radius * sphere->m_radius) {
                int corner = (hitPoint.x >= 0.0f ? 4 : 0) + (hitPoint.y >= 0.0f ? 2 : 0) +
                             (hitPoint.z >= 0.0f ? 1 : 0);
                Vector3 point = UnkSlot23(corner);
                if (fn_80034C1C(point, sphere, motion, info, 0.0f)) {
                    if (info != NULL) {
                        info->m_kind = PROBE_HIT_CORNER;
                        info->m_index = corner;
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
        if (std::fabs(closest.z - center.z) <= std::fabs(localMotion.z)) {
            float t = (closest.z - center.z) / localMotion.z;
            hitPoint = center + localMotion * t;
            hitPoint.z += (z == 0) ? sphere->m_radius : -sphere->m_radius;
            if (std::fabs(hitPoint.x) <= halfSize.x && std::fabs(hitPoint.y) <= halfSize.y) {
                *motion *= t;
                if (info != NULL) {
                    info->SetPoint(m_world * hitPoint);
                    if (z == 0) {
                        info->SetNormal(Vector3(-m_world.values[0][2], -m_world.values[1][2],
                                                -m_world.values[2][2]));
                    } else {
                        info->SetNormal(Vector3(m_world.values[0][2], m_world.values[1][2],
                                                m_world.values[2][2]));
                    }
                    info->m_distance = sphere->m_radius;
                    info->SetSeparation(0.0f);
                    info->m_kind = PROBE_HIT_FACE;
                    int face = 5;
                    if (z == 0) {
                        face = 4;
                    }
                    info->m_index = face;
                    info->field_0x34 = 0;
                }
                return true;
            }
            Line edge;
            if (std::fabs(hitPoint.x) <= halfSize.x + sphere->m_radius &&
                std::fabs(hitPoint.y) <= halfSize.y) {
                int index = 4 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.x > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.y)) {
                    if (info != NULL) {
                        info->m_kind = PROBE_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            if (std::fabs(hitPoint.x) <= halfSize.x &&
                std::fabs(hitPoint.y) <= halfSize.y + sphere->m_radius) {
                int index = 8 + (hitPoint.z > 0.0f ? 2 : 0) + (hitPoint.y > 0.0f ? 1 : 0);
                edge = UnkSlot22(index);
                if (fn_8002DFB4(&edge, sphere, motion, info, 0.0f, halfSize.x)) {
                    if (info != NULL) {
                        info->m_kind = PROBE_HIT_EDGE;
                        info->m_index = index;
                        info->SetFaceNormal(
                            m_world.TransformDirection(fn_8002CD30(&center, &halfSize)));
                    }
                    return true;
                }
                return false;
            }
            float xExcess = std::fabs(hitPoint.x) - halfSize.x;
            float yExcess = std::fabs(hitPoint.y) - halfSize.y;
            if (xExcess * xExcess + yExcess * yExcess <= sphere->m_radius * sphere->m_radius) {
                int corner = (hitPoint.x >= 0.0f ? 4 : 0) + (hitPoint.y >= 0.0f ? 2 : 0) +
                             (hitPoint.z >= 0.0f ? 1 : 0);
                Vector3 point = UnkSlot23(corner);
                if (fn_80034C1C(point, sphere, motion, info, 0.0f)) {
                    if (info != NULL) {
                        info->m_kind = PROBE_HIT_CORNER;
                        info->m_index = corner;
                    }
                    return true;
                }
                return false;
            }
        }
    }
    return false;
}

void RangeBox::UnkSlot18(const Vector3 *position, const UnkRotation3 *rotation, RotateOrder order) {
    m_world = Matrix34::Translation(*position);
    RotateMatrix(&m_world, rotation, order);
    m_world *= Matrix34::Translation(UnkSlot1());
    RotateMatrix(&m_world, UnkSlot2(), GetRotateOrder());
    field_0x4.x = m_world.At(0, 3);
    field_0x4.y = m_world.At(1, 3);
    field_0x4.z = m_world.At(2, 3);
    m_inverseWorld = m_world.Inverse();
}

void RangeBox::UnkSlot19(const Matrix34 *matrix) {
    m_world = *matrix * Matrix34::Translation(UnkSlot1());
    RotateMatrix(&m_world, UnkSlot2(), GetRotateOrder());
    field_0x4.x = m_world.At(0, 3);
    field_0x4.y = m_world.At(1, 3);
    field_0x4.z = m_world.At(2, 3);
    m_inverseWorld = m_world.Inverse();
}

void RangeBox::UnkSlot20() {
    Vector3 halfSize = fn_8002988C();
    field_0x10 =
        std::sqrt(halfSize.x * halfSize.x + halfSize.y * halfSize.y + halfSize.z * halfSize.z);
}

void RangeBox::UnkSlot7(const Vector3 *vector) {
    Vector3 center = UnkSlot1();
    center.x *= vector->x;
    center.y *= vector->y;
    center.z *= vector->z;
    UnkSlot5(&center);
    if (field_0x24.lock()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->GetRotateOrder());
    }
    Vector3 halfSize = fn_8002988C();
    UnkSlot8(halfSize.x * vector->x, halfSize.y * vector->y, halfSize.z * vector->z);
}

void RangeBox::UnkSlot4(float *out0, float *out1, float *out2) {
    Vector3 halfSize = fn_8002988C();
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
    Vector3 halfSize(x, y, z);
    fn_8002B34C(&halfSize);
    UnkSlot20();
}

bool RangeBox::fn_8002A704(const Vector3 *center, UnkProbeHitPart_8001E9E8 *info, float radius) {
    Vector3 halfSize = fn_8002988C();
    int x;
    int y;
    int z;
    Vector3 closest(fn_8002B2BC(center->x, halfSize.x, &x), fn_8002B2BC(center->y, halfSize.y, &y),
                    fn_8002B2BC(center->z, halfSize.z, &z));
    float reach = 0.001f + radius;
    if (DistanceSquared(closest, *center) <= reach * reach) {
        if (info == NULL) {
            return true;
        }
    } else {
        return false;
    }

    int region = y * 3 + z * 9 + x;
    if (region == 13) {
        if (info != NULL) {
            info->SetPoint(*center);
            info->m_distance = 0.0f;
            if (field_0x4 == *center) {
                info->m_kind = PROBE_HIT_COINCIDENT;
                switch (SmallestAxis(halfSize.x, halfSize.y, halfSize.z)) {
                case 0:
                    info->SetNormal(Vector3(1.0f, 0.0f, 0.0f));
                    info->SetSeparation(-halfSize.x - radius);
                    break;
                case 1:
                    info->SetNormal(Vector3(0.0f, 1.0f, 0.0f));
                    info->SetSeparation(-halfSize.y - radius);
                    break;
                case 2:
                    info->SetNormal(Vector3(0.0f, 0.0f, 1.0f));
                    info->SetSeparation(-halfSize.z - radius);
                    break;
                }
            } else {
                info->m_kind = PROBE_HIT_INSIDE;
                float dx = halfSize.x - std::fabs(center->x);
                float dy = halfSize.y - std::fabs(center->y);
                float dz = halfSize.z - std::fabs(center->z);
                switch (SmallestAxis(dx, dy, dz)) {
                case 0:
                    info->SetNormal(Vector3(center->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
                    info->SetSeparation(-dx - radius);
                    break;
                case 1:
                    info->SetNormal(Vector3(0.0f, center->y < 0.0f ? -1.0f : 1.0f, 0.0f));
                    info->SetSeparation(-dy - radius);
                    break;
                case 2:
                    info->SetNormal(Vector3(0.0f, 0.0f, center->z < 0.0f ? -1.0f : 1.0f));
                    info->SetSeparation(-dz - radius);
                    break;
                }
            }
        }
        return true;
    } else if (region == 4 || region == 22) {
        float distance = center->z - (region == 4 ? -halfSize.z : halfSize.z);
        if (std::fabs(distance) < reach) {
            Vector3 offset(0.0f, 0.0f, distance);
            if (info != NULL) {
                info->SetPoint(*center - offset);
                info->m_distance = std::fabs(distance);
                info->SetSeparation(info->GetDistance() - radius);
                info->m_kind = PROBE_HIT_FACE;
                info->SetNormal(Vector3(0.0f, 0.0f, distance < 0.0f ? -1.0f : 1.0f));
            }
            return true;
        }
        return false;
    } else if (region == 10 || region == 16) {
        float distance = center->y - (region == 10 ? -halfSize.y : halfSize.y);
        if (std::fabs(distance) < reach) {
            Vector3 offset(0.0f, distance, 0.0f);
            if (info != NULL) {
                info->SetPoint(*center - offset);
                info->m_distance = std::fabs(distance);
                info->SetSeparation(info->GetDistance() - radius);
                info->m_kind = PROBE_HIT_FACE;
                info->SetNormal(Vector3(0.0f, distance < 0.0f ? -1.0f : 1.0f, 0.0f));
            }
            return true;
        }
        return false;
    } else if (region == 12 || region == 14) {
        float distance = center->x - (region == 12 ? -halfSize.x : halfSize.x);
        if (std::fabs(distance) < reach) {
            Vector3 offset(distance, 0.0f, 0.0f);
            if (info != NULL) {
                info->SetPoint(*center - offset);
                info->m_distance = std::fabs(distance);
                info->SetSeparation(info->GetDistance() - radius);
                info->m_kind = PROBE_HIT_FACE;
                info->SetNormal(Vector3(distance < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
            }
            return true;
        }
        return false;
    } else if (region == 0 || region == 2 || region == 6 || region == 8 || region == 18 ||
               region == 20 || region == 24 || region == 26) {
        Vector3 corner(x == 0 ? -halfSize.x : halfSize.x, y == 0 ? -halfSize.y : halfSize.y,
                       z == 0 ? -halfSize.z : halfSize.z);
        float distanceSq = DistanceSquared(corner, *center);
        /* Matching workaround: the reach is computed and squared again in this branch. The
         * original multiplies it afresh here (fmuls f0,f31,f31) instead of reusing the square
         * from the first test, which a reuse of the outer reach gives. Revisit if a natural form
         * of the first test stops the compiler from sharing the square. */
        float reach = 0.001f + radius;
        if (distanceSq < reach * reach) {
            if (info != NULL) {
                info->SetPoint(corner);
                info->m_distance = std::sqrt(distanceSq);
                info->SetSeparation(info->GetDistance() - radius);
                info->m_kind = PROBE_HIT_CORNER;
                info->SetNormal((*center - corner).Normalized());
                info->SetFaceNormal(fn_8002CD30(center, &halfSize));
            }
            return true;
        }
        return false;
    } else {
        Line edge;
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
        Vector3 nearest;
        float distanceSq = DistanceSquaredToSegment(center, &edge, &nearest);
        /* Matching workaround: the reach is computed and squared again in this branch. The
         * original multiplies it afresh here (fmuls f0,f31,f31) instead of reusing the square
         * from the first test, which a reuse of the outer reach gives. Revisit if a natural form
         * of the first test stops the compiler from sharing the square. */
        float reach = 0.001f + radius;
        if (distanceSq < reach * reach) {
            if (info != NULL) {
                info->SetPoint(nearest);
                info->m_distance = std::sqrt(distanceSq);
                info->SetSeparation(info->GetDistance() - radius);
                info->m_kind = PROBE_HIT_EDGE;
                info->SetNormal((*center - nearest).Normalized());
                float dx = std::fabs(center->x) - halfSize.x;
                float dy = std::fabs(center->y) - halfSize.y;
                float dz = std::fabs(center->z) - halfSize.z;
                if (x == 1) {
                    if (dz < dy) {
                        info->SetFaceNormal(Vector3(0.0f, center->y < 0.0f ? -1.0f : 1.0f, 0.0f));
                    } else {
                        info->SetFaceNormal(Vector3(0.0f, 0.0f, center->z < 0.0f ? -1.0f : 1.0f));
                    }
                } else if (y == 1) {
                    if (dz < dx) {
                        info->SetFaceNormal(Vector3(center->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
                    } else {
                        info->SetFaceNormal(Vector3(0.0f, 0.0f, center->z < 0.0f ? -1.0f : 1.0f));
                    }
                } else if (dy < dx) {
                    info->SetFaceNormal(Vector3(center->x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f));
                } else {
                    info->SetFaceNormal(Vector3(0.0f, center->y < 0.0f ? -1.0f : 1.0f, 0.0f));
                }
            }
            return true;
        }
        return false;
    }
}

bool RangeBox::TestSphere(RangeBase *range, RangeBase *other) {
    RangeBox *box = static_cast<RangeBox *>(range);
    RangeSphere *sphere = static_cast<RangeSphere *>(other);
    if (box->fn_80029118(sphere)) {
        Vector3 center = box->m_inverseWorld * sphere->field_0x4;
        return box->fn_8002A704(&center, NULL, sphere->UnkSlot22());
    }
    return false;
}

const Matrix34 *RangeBox::fn_8002A674() const {
    return &m_world;
}

bool RangeBox::TestBox(RangeBase *range, RangeBase *other) {
    RangeBox *box = static_cast<RangeBox *>(range);
    RangeBox *otherBox = static_cast<RangeBox *>(other);
    if (box->fn_80029118(otherBox)) {
        /* The other box's axes and centre in this box's space, then the separating axis test:
         * this box's three axes, the other box's three axes and the nine cross products of
         * one axis of each. */
        Matrix34 rotation = box->m_inverseWorld * *otherBox->fn_8002A674();
        Vector3 axisX(rotation.values[0][0], rotation.values[1][0], rotation.values[2][0]);
        Vector3 axisY(rotation.values[0][1], rotation.values[1][1], rotation.values[2][1]);
        Vector3 axisZ(rotation.values[0][2], rotation.values[1][2], rotation.values[2][2]);
        Vector3 offset =
            box->m_inverseWorld.TransformDirection(otherBox->field_0x4 - box->field_0x4);
        /* Matching workaround: each half-size vector is copied once more through an explicit
         * temporary. The original reserves 16 more bytes of stack here (frame 0x120 against 0x110)
         * than plain or direct initialisation from fn_8002988C's result gives. Revisit if
         * fn_8002988C turns out to return a reference or a different type. */
        Vector3 a = Vector3(box->fn_8002988C());
        Vector3 b = Vector3(otherBox->fn_8002988C());
        float distance;

        if (std::fabs(offset.x) > 0.001f + (a.x + b.x * std::fabs(axisX.x) +
                                            b.y * std::fabs(axisY.x) + b.z * std::fabs(axisZ.x))) {
            return false;
        }

        if (std::fabs(offset.y) > 0.001f + (a.y + b.x * std::fabs(axisX.y) +
                                            b.y * std::fabs(axisY.y) + b.z * std::fabs(axisZ.y))) {
            return false;
        }

        if (std::fabs(offset.z) > 0.001f + (a.z + b.x * std::fabs(axisX.z) +
                                            b.y * std::fabs(axisY.z) + b.z * std::fabs(axisZ.z))) {
            return false;
        }

        distance = Dot(offset, axisX);
        if (std::fabs(distance) > 0.001f + (b.x + a.x * std::fabs(axisX.x) +
                                            a.y * std::fabs(axisX.y) + a.z * std::fabs(axisX.z))) {
            return false;
        }

        distance = Dot(offset, axisY);
        if (std::fabs(distance) > 0.001f + (b.y + a.x * std::fabs(axisY.x) +
                                            a.y * std::fabs(axisY.y) + a.z * std::fabs(axisY.z))) {
            return false;
        }

        distance = Dot(offset, axisZ);
        if (std::fabs(distance) > 0.001f + (b.z + a.x * std::fabs(axisZ.x) +
                                            a.y * std::fabs(axisZ.y) + a.z * std::fabs(axisZ.z))) {
            return false;
        }

        if (std::fabs(-offset.y * axisX.z + offset.z * axisX.y) >
            0.001f + (a.y * std::fabs(axisX.z) + a.z * std::fabs(axisX.y) +
                      b.y * std::fabs(axisZ.x) + b.z * std::fabs(axisY.x))) {
            return false;
        }

        if (std::fabs(-offset.y * axisY.z + offset.z * axisY.y) >
            0.001f + (a.y * std::fabs(axisY.z) + a.z * std::fabs(axisY.y) +
                      b.z * std::fabs(axisX.x) + b.x * std::fabs(axisZ.x))) {
            return false;
        }

        if (std::fabs(-offset.y * axisZ.z + offset.z * axisZ.y) >
            0.001f + (a.y * std::fabs(axisZ.z) + a.z * std::fabs(axisZ.y) +
                      b.x * std::fabs(axisY.x) + b.y * std::fabs(axisX.x))) {
            return false;
        }

        if (std::fabs(-offset.z * axisX.x + offset.x * axisX.z) >
            0.001f + (a.z * std::fabs(axisX.x) + a.x * std::fabs(axisX.z) +
                      b.y * std::fabs(axisZ.y) + b.z * std::fabs(axisY.y))) {
            return false;
        }

        if (std::fabs(-offset.z * axisY.x + offset.x * axisY.z) >
            0.001f + (a.z * std::fabs(axisY.x) + a.x * std::fabs(axisY.z) +
                      b.z * std::fabs(axisX.y) + b.x * std::fabs(axisZ.y))) {
            return false;
        }

        if (std::fabs(-offset.z * axisZ.x + offset.x * axisZ.z) >
            0.001f + (a.z * std::fabs(axisZ.x) + a.x * std::fabs(axisZ.z) +
                      b.x * std::fabs(axisY.y) + b.y * std::fabs(axisX.y))) {
            return false;
        }

        if (std::fabs(-offset.x * axisX.y + offset.y * axisX.x) >
            0.001f + (a.x * std::fabs(axisX.y) + a.y * std::fabs(axisX.x) +
                      b.y * std::fabs(axisZ.z) + b.z * std::fabs(axisY.z))) {
            return false;
        }

        if (std::fabs(-offset.x * axisY.y + offset.y * axisY.x) >
            0.001f + (a.x * std::fabs(axisY.y) + a.y * std::fabs(axisY.x) +
                      b.z * std::fabs(axisX.z) + b.x * std::fabs(axisZ.z))) {
            return false;
        }

        return !(std::fabs(-offset.x * axisZ.y + offset.y * axisZ.x) >
                 0.001f + (a.x * std::fabs(axisZ.y) + a.y * std::fabs(axisZ.x) +
                           b.x * std::fabs(axisY.z) + b.y * std::fabs(axisX.z)));
    }
    return false;
}

void RangeBox::fn_80029DA8(const Vector3 *point, int *x, int *y, int *z, int *region) {
    const Vector3 &halfSize = fn_8002988C();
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

Line RangeBox::UnkSlot22(int index) {
    Line edge;
    Vector3 center(m_world.values[0][3], m_world.values[1][3], m_world.values[2][3]);
    if (index >= 0 && index <= 3) {
        float x = (index & 1) ? fn_8002988C().x : -fn_8002988C().x;
        center += Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) * x;
        float y = (index & 2) ? fn_8002988C().y : -fn_8002988C().y;
        center += Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) * y;
        edge.start =
            center + Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) *
                         -fn_8002988C().z;
        edge.end =
            center + Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) *
                         fn_8002988C().z;
        return edge;
    }
    if (index >= 4 && index <= 7) {
        float x = ((index - 4) & 1) ? fn_8002988C().x : -fn_8002988C().x;
        center += Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) * x;
        float z = ((index - 4) & 2) ? fn_8002988C().z : -fn_8002988C().z;
        center += Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) * z;
        edge.start =
            center + Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) *
                         -fn_8002988C().y;
        edge.end =
            center + Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) *
                         fn_8002988C().y;
        return edge;
    }
    float y = ((index - 8) & 1) ? fn_8002988C().y : -fn_8002988C().y;
    center += Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) * y;
    float z = ((index - 8) & 2) ? fn_8002988C().z : -fn_8002988C().z;
    center += Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) * z;
    edge.start =
        center + Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) *
                     -fn_8002988C().x;
    edge.end = center + Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) *
                            fn_8002988C().x;
    return edge;
}

Vector3 RangeBox::fn_8002988C() const {
    return fn_800169F8(&m_box.m_halfSize);
}

Vector3 RangeBox::UnkSlot23(int corner) {
    float x = (corner & 1) ? fn_8002988C().x : -fn_8002988C().x;
    Vector3 point = Vector3(m_world.values[0][3], m_world.values[1][3], m_world.values[2][3]) +
                    Vector3(m_world.values[0][0], m_world.values[1][0], m_world.values[2][0]) * x;
    float y = (corner & 2) ? fn_8002988C().y : -fn_8002988C().y;
    point += Vector3(m_world.values[0][1], m_world.values[1][1], m_world.values[2][1]) * y;
    float z = (corner & 4) ? fn_8002988C().z : -fn_8002988C().z;
    point += Vector3(m_world.values[0][2], m_world.values[1][2], m_world.values[2][2]) * z;
    return point;
}

void RangeBox::UnkSlot14() {}

void RangeBox::UnkSlot6(const UnkRotation3 *rotation) {
    m_box.m_rotation = *rotation;
    UnkSlot21();
    if (!field_0x24.expired()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->GetRotateOrder());
    }
}

void RangeBox::UnkSlot5(const Vector3 *center) {
    m_box.m_center = ToRwV3d(*center);
    UnkSlot21();
    if (!field_0x24.expired()) {
        CharaColli::CharaColliBase *owner = field_0x24.lock().get();
        UnkSlot18(owner->GetPosition(), owner->UnkSlot4(), owner->GetRotateOrder());
    }
}

RotateOrder RangeBox::GetRotateOrder() {
    return m_box.m_order;
}

const UnkRotation3 *RangeBox::UnkSlot2() {
    return &m_box.m_rotation;
}

Vector3 RangeBox::UnkSlot1() {
    return fn_800169F8(&m_box.m_center);
}

UnkRotation3 RangeBox::UnkSlot0() {
    if (!field_0x24.expired()) {
        boost::shared_ptr<CharaColli::CharaColliBase> owner(field_0x24);
        owner->UnkSlot29();
        return MatrixToRotation(&m_world, owner->GetRotateOrder());
    }
    return MatrixToRotation(&m_world, m_box.m_order);
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
