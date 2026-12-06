/* Camera collision helpers (USA (GUPE8P) 0x801C72B8-0x801C7D3C; original file name unknown).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/fn_801C7A20.h"
#include "Game/CameraModeUser.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"

using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Collision::CollisionResultList;

/* Returns true when any component differs (inline helper; behaviour from the repeated comparison
 * pattern in fn_801C72B8, fn_801C7920 and fn_801C7C70). */
static inline bool VectorNotEqual(const Fn8040Vector3 &a, const Fn8040Vector3 &b) {
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

/* Matching workaround: 2-arg 0-call inline helpers keep
 * boost::shared_ptr<CollisionResultList>::operator-> (USA 0x800CFDE4) out of line at level-1
 * inlining when list->fn_8001EE04()/fn_8001EDEC() is passed as their second argument, while
 * expanding the helper in place. Direct list->fn_8001EE04()->hit and it.node != list->fn_8001EDEC()
 * expand operator-> in place (shrinking fn_801C72B8 from 0x478 to 0x46C). Revisit when the original
 * UnkProbeIterator_80027374 inline operators are recovered. */
static inline void LoadFirstHit(UnkProbeHit_8001E9BC *&out, UnkProbeNode_80021FE4 *node) {
    out = node->hit;
}

static inline bool NodesNotEqual(UnkProbeNode_80021FE4 *a, UnkProbeNode_80021FE4 *b) {
    return a != b;
}

extern "C" {

bool fn_801C7D20(const UnkProbeFilterRecord *record) {
    return (record->flags & 0x00100108) == 0;
}

bool fn_801C7D04(const UnkProbeFilterRecord *record) {
    return (record->flags & 0x00050008) == 0;
}

UnkProbeNode_80021FE4 *fn_801C7C70(const Fn8040Vector3 *from, const Fn8040Vector3 *to) {
    if (VectorNotEqual(*from, *to)) {
        UnkSegment_80020A20 segment(*from, *to);
        return fn_80021E24(fn_80020D40(), &segment, 1, 13, fn_801C7D20, 0);
    }
    return 0;
}

bool fn_801C7A20(CameraMode *mode, const Fn8040Vector3 *first, const Fn8040Vector3 *second,
                 float margin) {
    Fn8040Vector3 offset = mode->m_points.m_start - *first;
    Fn8040Vector3 dir = fn_8040CEE8(offset);
    Fn8040Vector3 probeEnd = mode->m_points.m_start + dir * margin;
    boost::shared_ptr<UnkProbeNode_80021FE4> hit(fn_801C7C70(first, &probeEnd));
    if (hit.get() == 0) {
        return false;
    }

    Fn8040Vector3 *hitPos = fn_8001E9BC(hit.get()->hit);
    float totalDist = fn_8040CF50(offset);
    Fn8040Vector3 nearPos = fn_80016284(dir) * margin + *hitPos;
    float nearDist = fn_8040CF50(nearPos - *first);
    Fn8040Vector3 delta = *first - *second;
    fn_8040CE38(&delta, nearDist / totalDist);
    Fn8040Vector3 center = *second + delta;
    Fn8040Vector3 outDir = center - mode->m_points.m_end;
    fn_8040CE74(&outDir);
    fn_8040CE38(&outDir, nearDist);
    Fn8040Vector3 newStart = center + outDir;

    {
        boost::shared_ptr<UnkProbeNode_80021FE4> secondHit(fn_801C7C70(&nearPos, &newStart));
        if (secondHit.get() != 0) {
            newStart = *fn_8001E9BC(secondHit.get()->hit);
        }
    }
    fn_8000A5D4(mode, &newStart, &mode->m_points.m_end);
    return true;
}

bool fn_801C7920(const Fn8040Vector3 *from, const Fn8040Vector3 *to, float radius) {
    if (VectorNotEqual(*from, *to)) {
        UnkSphere_80021C04 sphere(from, radius);
        Fn8040Vector3 motion = *to - *from;
        boost::shared_ptr<CollisionResultList> list(
            fn_80021934(fn_80020D40(), &sphere, &motion, 3, 13, 0, fn_801C7D20, 0, 0));
        if (list.get() != 0) {
            return true;
        }
    }
    return false;
}

/* Original preconditions: from, to and outPos must be non-null; when fn_80021934 returns a
 * non-null CollisionResultList, assumes its first node and every iterated node have non-null hit
 * pointers. */
bool fn_801C72B8(const Fn8040Vector3 *from, const Fn8040Vector3 *to, Fn8040Vector3 *outPos,
                 float radius) {
    if (VectorNotEqual(*from, *to)) {
        UnkSphere_80021C04 sphere(from, radius);
        Fn8040Vector3 motion = *to - *from;
        boost::shared_ptr<CollisionResultList> list(
            fn_80021934(fn_80020D40(), &sphere, &motion, 3, 13, 0, fn_801C7D20, 0, 0));
        if (list) {
            UnkProbeHit_8001E9BC *firstHit;
            LoadFirstHit(firstHit, list->fn_8001EE04());
            Fn8040Vector3 firstPos = *fn_8001E9BC(firstHit);
            Fn8040Vector3 *firstNormal = fn_800266D4(firstHit);
            Fn8040Vector3 backDir = *from - *to;
            float moveLen = fn_8040CF50(backDir);
            fn_8040CE74(&backDir);
            Fn8040Vector3 side = fn_8040CFB8(*firstNormal, backDir);
            fn_8040CE74(&side);
            Fn8040Vector3 slideDir = fn_8040CFB8(*firstNormal, side);
            fn_8040CE74(&slideDir);
            Fn8040Vector3 pos = *from + motion;
            Fn8040Vector3 pushSum(0.0f, 0.0f, 0.0f);
            float pushCount = 0.0f;
            for (UnkProbeIterator_80027374 it(list->fn_8001EE04());
                 NodesNotEqual(it.node, list->fn_8001EDEC()); fn_80027374(&it, 0)) {
                UnkProbeHit_8001E9BC *hit = it.node->hit;
                Fn8040Vector3 normal = *fn_800266D4(hit);
                AddVector(&pos, normal * 0.0002f);
                if (fn_80099080(hit) == 1) {
                    Fn8040Vector3 rel = pos - *fn_8001E9BC(hit);
                    float dist = fn_8040CF90(rel, normal);
                    if (dist >= 0.0f && fn_8040CF2C(rel) < radius * radius) {
                        Fn8040Vector3 push = normal * (radius - dist);
                        fn_8040CFF8(&pos, &push);
                        fn_8040CFF8(&pushSum, &push);
                        pushCount += 1.0f;
                    }
                }
            }
            if (pushCount > 1.0f) {
                Fn8040Vector3 avgPush = pushSum * (1.0f / pushCount);
                fn_8040CE04(&pos, &avgPush);
            }
            Fn8040Vector3 dest = pos + slideDir * (moveLen - fn_8040CF50(motion));
            UnkSegment_80020A20 seg(pos, dest + slideDir * sphere.m_radius);
            boost::shared_ptr<UnkProbeNode_80021FE4> slideHit(
                fn_80021E24(fn_80020D40(), &seg, 3, 13, fn_801C7D20, 0));
            if (slideHit.get() != 0) {
                UnkProbeHit_8001E9BC *hit = slideHit.get()->hit;
                *outPos = *fn_8001E9BC(hit) - slideDir * sphere.m_radius;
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
