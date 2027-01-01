/* Moves a sphere along the land and the collision objects (behaviour inferred; the functions are
 * described in ElecUtility.h). The file name is inferred from the contents and the link order: the
 * North American Xbox release links most files of this folder in alphabetical order, and this one
 * (0x2065D0) stands between ElecSmallPillar.cpp and ElecWakka.cpp there. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Cyber/ElecUtility.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Math/NearZero.h"

using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilter;
using SonicteamUSA::System::Collision::CollisionHitInfo;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

bool SlideSphereThroughCollision(Vector3 *velocity, float radius, Vector3 *position,
                                 Vector3 *motion, CollisionFilter filter, std::intptr_t context) {
    bool blocked = false;
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    CollisionResultList *hits = 0;
    CollisionResultList *previousHits;
    Sphere sphere(position, radius);
    Vector3 start(*position);
    Vector3 current(*position);
    Vector3 previous(current);
    Vector3 remaining(*motion);
    Vector3 lastRemaining(remaining);

    for (int i = 0; i < 5; i++) {
        lastRemaining = remaining;

        Vector3 step(remaining);

        previous = current;
        sphere.center = current;

        previousHits = hits;
        hits = collisionManager->FindHitsAlongMotion(&sphere, &step, COLLISION_QUERY_ALL,
                                                     CULLING_GROUP_ENEMY, previousHits, filter,
                                                     context, true);
        if (previousHits) {
            delete previousHits;
        }

        current += step;
        if (hits) {
            Vector3 push = ComputeSphereCollisionPush(hits);

            current += push;
        }
        if (!hits) {
            break;
        }

        Vector3 left = remaining - (current - previous);

        remaining = ClipSphereSlideMotion(velocity, &left, hits, &blocked);
        if (IsNearZero(remaining)) {
            /* The original stores this, although nothing reads remaining afterwards. */
            remaining = lastRemaining;
            break;
        }
    }

    *motion = current - start;
    *position = current;
    if (hits) {
        delete hits;
    }
    return blocked;
}

Vector3 ClipSphereSlideMotion(Vector3 *velocity, const Vector3 *motion, CollisionResultList *hits,
                              bool *blocked) {
    Vector3 result(*motion);
    CollisionResultIterator iterator;

    for (iterator = hits->Begin(); iterator != hits->End(); iterator++) {
        Vector3 normal((*iterator)->GetDetail()->GetNormal());
        float motionAlong = Dot(result, normal);
        float velocityAlong = Dot(*velocity, normal);

        if (motionAlong > 0.0f) {
            continue;
        }
        *blocked = true;
        result -= normal * motionAlong;
        *velocity -= normal * velocityAlong;
    }
    return result;
}

Vector3 ComputeSphereCollisionPush(CollisionResultList *hits) {
    if (!hits || hits->Size() == 0) {
        return g_zeroVector;
    }

    CollisionResultIterator iterator;
    Vector3 offset(g_zeroVector);
    Vector3 push(g_zeroVector);

    for (iterator = hits->Begin(); iterator != hits->End(); iterator++) {
        CollisionDetail *detail = (*iterator)->GetDetail();
        const CollisionHitInfo *info = &detail->m_info;
        Vector3 normal(detail->GetNormal());

        if (detail->GetContact() == COLLISION_CONTACT_OVERLAPPING && info->GetSeparation() < 0.0f) {
            push += normal * -info->GetSeparation();
        }
        offset += normal * 0.02f;
    }

    offset /= hits->Size();
    return push + offset;
}

bool MoveSphereThroughCollision(Vector3 *position, const Vector3 *start, float radius,
                                Vector3 *velocity, CollisionFilter filter, std::intptr_t context) {
    Vector3 current(*start);
    Vector3 motion = *position - *start;
    bool result = SlideSphereThroughCollision(velocity, radius, &current, &motion, filter, context);

    *position = current;
    return result;
}
