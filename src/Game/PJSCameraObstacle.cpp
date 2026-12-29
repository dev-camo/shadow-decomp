/* The obstacles of the cameras (Game/PJSCameraObstacle.h), USA (GUPE8P) 0x801C72B8-0x801C7D3C. File
 * name inferred: the North American Xbox release links the files of a folder in alphabetical order,
 * and this one (0x159250) stands behind PJSCameraCollision.cpp there. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/PJSCameraObstacle.h"
#include "Game/CameraMode.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionManager.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace PJSCamera {
namespace Collision {

bool IsObstacle(const CollisionFilterRecord *record) {
    return (record->flags & 0x00100108) == 0;
}

bool IsOccluder(const CollisionFilterRecord *record) {
    return (record->flags & 0x00050008) == 0;
}

CollisionResult *FindObstacle(const Vector3 &from, const Vector3 &to) {
    /* The original makes one value of the comparisons before it tests it, here and in the two
     * functions below that move a sphere. */
    bool pointsDiffer = from.x != to.x || from.y != to.y || from.z != to.z;

    if (pointsDiffer) {
        Line segment(from, to);
        return CollisionManagerSingleton::Instance()->FindNearestHit(
            &segment, COLLISION_QUERY_LAND, CULLING_GROUP_CAMERA, IsObstacle, 0);
    }
    return 0;
}

bool PullEyeBeforeObstacle(CameraMode *mode, const Vector3 &headPoint,
                           const Vector3 &targetPosition, float margin) {
    Vector3 offset = mode->m_view.m_eye - headPoint;
    Vector3 dir = offset.Normalized();
    Vector3 end = mode->m_view.m_eye + dir * margin;
    boost::shared_ptr<CollisionResult> hit(FindObstacle(headPoint, end));
    if (hit.get() == 0) {
        return false;
    }

    const Vector3 *hitPos = &hit.get()->GetDetail()->GetPoint();
    float distance = offset.Length();
    Vector3 freePoint = -dir * margin + *hitPos;
    float freeDistance = (freePoint - headPoint).Length();

    /* The new eye stands behind center, seen from the look point. */
    Vector3 difference = headPoint - targetPosition;
    difference *= freeDistance / distance;
    Vector3 center = targetPosition + difference;
    Vector3 behind = center - mode->m_view.m_look;
    behind.Normalize();
    behind *= freeDistance;
    Vector3 newEye = center + behind;

    {
        boost::shared_ptr<CollisionResult> secondHit(FindObstacle(freePoint, newEye));
        if (secondHit.get() != 0) {
            newEye = secondHit.get()->GetDetail()->GetPoint();
        }
    }
    mode->m_view.SetEye(newEye);
    return true;
}

bool IsPathBlocked(const Vector3 &from, const Vector3 &to, float radius) {
    bool pointsDiffer = from.x != to.x || from.y != to.y || from.z != to.z;

    if (pointsDiffer) {
        Sphere sphere(&from, radius);
        Vector3 motion = to - from;
        boost::shared_ptr<CollisionResultList> list(
            CollisionManagerSingleton::Instance()->FindHitsAlongMotion(
                &sphere, &motion, COLLISION_QUERY_ALL, CULLING_GROUP_CAMERA, 0, IsObstacle, 0,
                false));
        if (list.get() != 0) {
            return true;
        }
    }
    return false;
}

bool SlideAlongObstacles(const Vector3 &from, const Vector3 &to, float radius, Vector3 *result) {
    bool pointsDiffer = from.x != to.x || from.y != to.y || from.z != to.z;

    if (pointsDiffer) {
        Sphere sphere(&from, radius);
        Vector3 motion = to - from;
        /* The query shortens motion to the part of the way that is free. */
        boost::shared_ptr<CollisionResultList> list(
            CollisionManagerSingleton::Instance()->FindHitsAlongMotion(
                &sphere, &motion, COLLISION_QUERY_ALL, CULLING_GROUP_CAMERA, 0, IsObstacle, 0,
                false));
        if (list) {
            CollisionResultIterator firstIt(list->Begin());
            CollisionDetail *firstDetail = (*firstIt)->GetDetail();
            Vector3 firstPos = firstDetail->GetPoint();
            const Vector3 *firstNormal = &firstDetail->GetNormal();
            Vector3 backDir = from - to;
            float wayLength = backDir.Length();
            backDir.Normalize();
            Vector3 side = Cross(*firstNormal, backDir);
            side.Normalize();
            /* The direction of the way along the surface. */
            Vector3 slideDir = Cross(*firstNormal, side);
            slideDir.Normalize();

            /* Lift the sphere off everything it met. */
            Vector3 pos = from + motion;
            Vector3 pushSum(0.0f, 0.0f, 0.0f);
            float pushCount = 0.0f;
            for (CollisionResultIterator it(list->Begin()); it != list->End(); it++) {
                CollisionDetail *detail = (*it)->GetDetail();
                Vector3 normal = detail->GetNormal();
                pos += normal * 0.0002f;
                if (detail->GetContact() == COLLISION_CONTACT_OVERLAPPING) {
                    Vector3 rel = pos - detail->GetPoint();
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

            /* Slide the rest of the way, up to the next obstacle. */
            Vector3 dest = pos + slideDir * (wayLength - motion.Length());
            Line seg(pos, dest + slideDir * sphere.radius);
            boost::shared_ptr<CollisionResult> slideHit(
                CollisionManagerSingleton::Instance()->FindNearestHit(
                    &seg, COLLISION_QUERY_ALL, CULLING_GROUP_CAMERA, IsObstacle, 0));
            if (slideHit.get() != 0) {
                CollisionDetail *detail = slideHit.get()->GetDetail();
                *result = detail->GetPoint() - slideDir * sphere.radius;
            } else {
                *result = dest;
            }
            return true;
        }
    }
    *result = to;
    return false;
}

} // namespace Collision
} // namespace PJSCamera
