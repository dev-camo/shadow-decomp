/* Camera collision helpers (USA (GUPE8P) 0x801C72B8-0x801C7D3C). File name inferred: the North
 * American Xbox release links the files of a folder in alphabetical order, and this one (0x159250)
 * stands behind PJSCameraCollision.cpp there. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/PJSCameraObstacle.h"
#include "Game/CameraMode.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/CharaColliManager.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

/* Returns true when any component differs (inline helper; behaviour from the repeated comparison
 * pattern in fn_801C72B8, fn_801C7920 and fn_801C7C70). */
static inline bool VectorNotEqual(const Vector3 &a, const Vector3 &b) {
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

extern "C" {

bool fn_801C7D20(const UnkProbeFilterRecord *record) {
    return (record->flags & 0x00100108) == 0;
}

bool fn_801C7D04(const UnkProbeFilterRecord *record) {
    return (record->flags & 0x00050008) == 0;
}

CollisionResult *fn_801C7C70(const Vector3 *from, const Vector3 *to) {
    if (VectorNotEqual(*from, *to)) {
        Line segment(*from, *to);
        return ProbeWorldSingleton::Instance()->fn_80021E24(&segment, 1, CULLING_GROUP_CAMERA,
                                                            fn_801C7D20, 0);
    }
    return 0;
}

/* Original preconditions: mode, first and second must be non-null; on the hit path, *first must
 * differ from mode->m_points.m_eye (the function divides by the distance between them at USA
 * 0x801C7B74), and any non-null node returned by fn_801C7C70 must carry a non-null hit pointer. */
bool fn_801C7A20(CameraMode *mode, const Vector3 *first, const Vector3 *second, float margin) {
    Vector3 offset = mode->m_view.m_eye - *first;
    Vector3 dir = offset.Normalized();
    Vector3 probeEnd = mode->m_view.m_eye + dir * margin;
    boost::shared_ptr<CollisionResult> hit(fn_801C7C70(first, &probeEnd));
    if (hit.get() == 0) {
        return false;
    }

    const Vector3 *hitPos = &hit.get()->GetHit()->GetPoint();
    float totalDist = offset.Length();
    Vector3 nearPos = -dir * margin + *hitPos;
    float nearDist = (nearPos - *first).Length();
    Vector3 delta = *first - *second;
    delta *= nearDist / totalDist;
    Vector3 center = *second + delta;
    Vector3 outDir = center - mode->m_view.m_look;
    outDir.Normalize();
    outDir *= nearDist;
    Vector3 newEye = center + outDir;

    {
        boost::shared_ptr<CollisionResult> secondHit(fn_801C7C70(&nearPos, &newEye));
        if (secondHit.get() != 0) {
            newEye = secondHit.get()->GetHit()->GetPoint();
        }
    }
    mode->m_view.SetEye(newEye);
    return true;
}

bool fn_801C7920(const Vector3 *from, const Vector3 *to, float radius) {
    if (VectorNotEqual(*from, *to)) {
        UnkSphere_80021C04 sphere(from, radius);
        Vector3 motion = *to - *from;
        boost::shared_ptr<CollisionResultList> list(ProbeWorldSingleton::Instance()->fn_80021934(
            &sphere, &motion, 3, CULLING_GROUP_CAMERA, 0, fn_801C7D20, 0, 0));
        if (list.get() != 0) {
            return true;
        }
    }
    return false;
}

/* Original preconditions: from, to and outPos must be non-null; when fn_80021934 returns a
 * non-null CollisionResultList, assumes its first node and every iterated node have non-null hit
 * pointers. */
bool fn_801C72B8(const Vector3 *from, const Vector3 *to, Vector3 *outPos, float radius) {
    if (VectorNotEqual(*from, *to)) {
        UnkSphere_80021C04 sphere(from, radius);
        Vector3 motion = *to - *from;
        boost::shared_ptr<CollisionResultList> list(ProbeWorldSingleton::Instance()->fn_80021934(
            &sphere, &motion, 3, CULLING_GROUP_CAMERA, 0, fn_801C7D20, 0, 0));
        if (list) {
            UnkProbeIterator_80027374 firstIt(list->Begin());
            UnkProbeHit_8001E9BC *firstHit = firstIt.node->GetHit();
            Vector3 firstPos = firstHit->GetPoint();
            const Vector3 *firstNormal = &firstHit->GetNormal();
            Vector3 backDir = *from - *to;
            float moveLen = backDir.Length();
            backDir.Normalize();
            Vector3 side = Cross(*firstNormal, backDir);
            side.Normalize();
            Vector3 slideDir = Cross(*firstNormal, side);
            slideDir.Normalize();
            Vector3 pos = *from + motion;
            Vector3 pushSum(0.0f, 0.0f, 0.0f);
            float pushCount = 0.0f;
            for (UnkProbeIterator_80027374 it(list->Begin()); it != list->End(); it++) {
                UnkProbeHit_8001E9BC *hit = it.node->GetHit();
                Vector3 normal = hit->GetNormal();
                pos += normal * 0.0002f;
                if (hit->fn_80099080() == 1) {
                    Vector3 rel = pos - hit->GetPoint();
                    float dist = Dot(rel, normal);
                    if (dist >= 0.0f && rel.LengthSquared() < radius * radius) {
                        Vector3 push = normal * (radius - dist);
                        pos += push;
                        pushSum += push;
                        pushCount += 1.0f;
                    }
                }
            }
            if (pushCount > 1.0f) {
                Vector3 avgPush = pushSum * (1.0f / pushCount);
                pos -= avgPush;
            }
            Vector3 dest = pos + slideDir * (moveLen - motion.Length());
            Line seg(pos, dest + slideDir * sphere.m_radius);
            boost::shared_ptr<CollisionResult> slideHit(
                ProbeWorldSingleton::Instance()->fn_80021E24(&seg, 3, CULLING_GROUP_CAMERA,
                                                             fn_801C7D20, 0));
            if (slideHit.get() != 0) {
                UnkProbeHit_8001E9BC *hit = slideHit.get()->GetHit();
                *outPos = hit->GetPoint() - slideDir * sphere.m_radius;
            } else {
                *outPos = dest;
            }
            return true;
        }
    }
    *outPos = *to;
    return false;
}

} // extern "C"
