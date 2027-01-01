#ifndef GAME_COLLISION_COLLISIONDETAIL_H
#define GAME_COLLISION_COLLISIONDETAIL_H

#include "Game/Collision/RangeBase.h"
#include "Game/Math/Geometry.h"
#include "Game/System/Singleton.h"
#include "Game/System/ObjectPool.h"
#include "layout_check.h"

/* Include CollisionDetailPool.h to allocate a CollisionDetail. */

/* What part of a shape was hit (names inferred from what the tests store). An enumeration: the PS2
 * release (SLUS-21261) keeps it in one byte, the size of a small enumeration there (stored at
 * 0x29DEA0 by RangeCylinder::TestLineSide and at 0x2BF1F4 by TestSphereTriangle, for example). */
enum CollisionHitKind {
    COLLISION_HIT_FACE = 0,
    COLLISION_HIT_EDGE = 1,
    COLLISION_HIT_CORNER = 2,
    /* The start of the segment or the centre of the sphere lies inside the shape. */
    COLLISION_HIT_INSIDE = 3,
    /* The centre of the sphere lies on the shape's own centre or axis, or on the triangle itself,
     * so no direction leads from one to the other. */
    COLLISION_HIT_COINCIDENT = 4
};

/* How a moving sphere meets a shape (names inferred). An enumeration like the kind: the PS2 release
 * keeps it in one byte, too (stored at 0x2B89A8 by CollisionManager::SweepSphereInWorld, read at
 * 0x36EB34). */
enum CollisionContact {
    /* The sphere's surface has just reached the shape. */
    COLLISION_CONTACT_TOUCHING = 0,
    /* The sphere already reaches into the shape. The hits of segments and of spheres at rest have
     * this value, too. */
    COLLISION_CONTACT_OVERLAPPING = 1
};

namespace SonicteamUSA {
namespace System {
namespace Collision {

/* What a collision test finds out about a hit (name inferred; the members' names follow what the
 * tests store). The callers of the collision objects' tests construct it (0x8001FF00) and pass its
 * address; a CollisionDetail keeps a copy. */
class CollisionHitInfo {
  public:
    CollisionHitInfo();
    /* 0x8001FF1C. The PS2 release expands the constructor and evaluates its arguments from the last
     * to the first. There the two distances come after the normal and before the point
     * (0x2BADA0-0x2BADBC), which gives their place among the parameters. */
    CollisionHitInfo(const Vector3 &point, float distance, float separation, const Vector3 &normal,
                     CollisionHitKind kind, int index, CollisionContact contact,
                     const Vector3 &faceNormal);

    /* The original keeps out-of-line copies of the three vector setters, of GetDistance (USA
     * (GUPE8P) 0x8002B24C-0x8002B2BC, in RangeBox's object) and of GetSeparation (0x8001E9E8). The
     * remaining getters are those that CollisionDetail's accessors forward to; the PS2 release has
     * copies of GetNormal, GetKind, GetIndex and GetContact (0x295E70, 0x2B7930, 0x2B7E40 and
     * 0x36EB30). The members without a setter are stored directly.
     * Matching workaround: SetSeparation and SetDistance are inferred inline members (names
     * inferred), of which no copy is known. The original calls GetDistance only in the statements
     * that set the separation; this compiler does so for a getter in the argument of an inline
     * call, not for one in a plain assignment. The PS2 release calls std::sqrt where the distance
     * is stored (0x297960) and expands it elsewhere. Revisit when a release with a copy turns
     * up. */
    const Vector3 &GetPoint() const {
        return m_point;
    }
    void SetPoint(const Vector3 &point) {
        m_point = point;
    }
    float GetDistance() const {
        return m_distance;
    }
    void SetDistance(float distance) {
        m_distance = distance;
    }
    float GetSeparation() const {
        return m_separation;
    }
    void SetSeparation(float separation) {
        m_separation = separation;
    }
    const Vector3 &GetNormal() const {
        return m_normal;
    }
    void SetNormal(const Vector3 &normal) {
        m_normal = normal;
    }
    /* The normal of the face that was hit, or of one that meets at the edge or corner. */
    const Vector3 &GetFaceNormal() const {
        if (m_kind == COLLISION_HIT_EDGE || m_kind == COLLISION_HIT_CORNER) {
            return m_faceNormal;
        }
        return m_normal;
    }
    void SetFaceNormal(const Vector3 &normal) {
        m_faceNormal = normal;
    }
    CollisionHitKind GetKind() const {
        return m_kind;
    }
    int GetIndex() const {
        return m_index;
    }
    CollisionContact GetContact() const {
        return m_contact;
    }

    /* 0x00 */ Vector3 m_point;
    /* From the start of the segment, or from the centre of the sphere, to the point. */
    /* 0x0C */ float m_distance;
    /* The distance between the surfaces: m_distance less the sphere's radius, so it is negative
     * when they overlap. For a segment it equals m_distance. */
    /* 0x10 */ float m_separation;
    /* From the point towards the start of the segment or the centre of the sphere. */
    /* 0x14 */ Vector3 m_normal;
    /* Set for edges and corners only; see GetFaceNormal. */
    /* 0x20 */ Vector3 m_faceNormal;
    /* 0x2C */ CollisionHitKind m_kind;
    /* The number of the edge or corner (for some faces, of the face), or -1. */
    /* 0x30 */ int m_index;
    /* 0x34 */ CollisionContact m_contact;
};
CHECK_OFFSETOF_GC(CollisionHitInfo, m_separation, 0x10);
CHECK_OFFSETOF_GC(CollisionHitInfo, m_kind, 0x2C);
CHECK_SIZEOF_GC(CollisionHitInfo, 0x38);

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

/* The unit vector along y (USA (GUPE8P) 0x80570C00), defined in CollisionManager.cpp. The
 * range tests store it as the hit's normal when the two centres coincide. */
extern const Vector3 g_defaultHitNormal;

namespace SonicteamUSA {
namespace System {
namespace Collision {

/* The details of one hit, which a CollisionResult owns. The name is in a text of the Xbox releases:
 * where SweepSphere in PlayerCharaColli.cpp reads this object of a result, they call a check
 * with "Not Found : CollisionDetail" and whether the pointer is set (North American release
 * 0x8376B-0x8377A). */
class CollisionDetail {
  public:
    /* Takes a block from the pool of CollisionDetailPoolSingleton, or, when Take() returns 0, from
     * AllocateMemory (an unchecked null from it is then written through); sets m_poolHeap to
     * whether the block came from the heap, clears the links and returns it (0x8001FC88). */
    static inline void *operator new(size_t size);
    /* Marks a block that came from the heap (name inferred). The PS2 release keeps a copy
     * (0x2B8FA0). */
    void SetPoolHeap() {
        m_poolHeap = true;
    }
    /* Whether the block came from the heap (name inferred). The PS2 release (SLUS-21261) keeps a
     * copy (0x3C7400). */
    bool IsPoolHeap() const {
        return m_poolHeap;
    }
    /* The pool's blocks (0x8001FEB8). */
    CollisionDetail() : m_poolPrev(0), m_poolNext(0), m_sortKey(0.0f) {}
    /* The sort key is info's distance (0x8002686C). range is not used (its type comes from
     * CharaColliBody's calls). */
    CollisionDetail(Range::RangeBase *range, const CollisionHitInfo &info);
    /* The tests of a moving sphere pass the squared length of its motion up to the hit as sortKey
     * (0x800267B0). range is not used. The order of the parameters is from the North American Xbox
     * release (0x35E00). */
    CollisionDetail(Range::RangeBase *range, float sortKey, const CollisionHitInfo &info);
    /* A result's destructor destroys its detail with this destructor's deleting form (0x800266DC,
     * which does nothing else). */
    ~CollisionDetail();
    /* Unlinks the block and gives it back to the pool, or to FreeMemory when it came from the heap
     * (0x80026718). */
    static void operator delete(void *block);

    /* Accessors of the info (names inferred). The original calls all of them out of line, also
     * where a plain getter would be expanded; the reason is that each calls one of the info's
     * getters. Their copies follow the first function in link order that uses them (USA (GUPE8P)
     * 0x8001E9BC, 0x8001E9C4, 0x8001E9F0 and 0x8001EDF4 in CollisionManager.cpp; 0x80097D0C
     * and 0x80099080 in PlayerCharaColli.cpp). GetNormal is defined in
     * CollisionDetail.cpp (0x800266D4). */
    const Vector3 &GetPoint() const {
        return m_info.GetPoint();
    }
    const Vector3 &GetNormal() const;
    const Vector3 &GetFaceNormal() const {
        return m_info.GetFaceNormal();
    }
    float GetDistance() const {
        return m_info.GetDistance();
    }
    CollisionHitKind GetKind() const {
        return m_info.GetKind();
    }
    int GetIndex() const {
        return m_info.GetIndex();
    }
    CollisionContact GetContact() const {
        return m_info.GetContact();
    }

    /* The pool's free-list links and whether the block came from the heap (names inferred from
     * ObjectPool and the operators). Only the default constructor clears the links; the other two
     * constructors leave all three to operator new. */
    /* 0x00 */ CollisionDetail *m_poolPrev;
    /* 0x04 */ CollisionDetail *m_poolNext;
    /* 0x08 */ bool m_poolHeap;
    /* 0x0C */ CollisionHitInfo m_info;
    /* What CollisionResultList::InsertBySortKey and InsertNearest order the results by (name
     * inferred). */
    /* 0x44 */ float m_sortKey;

  private:
    /* Reconstruction safeguard: a memberwise copy would duplicate the allocator's links at 0x0
     * and 0x4 and its byte at 0x8; the native copy and assignment are not recovered. */
    CollisionDetail(const CollisionDetail &);
    CollisionDetail &operator=(const CollisionDetail &);
};
CHECK_OFFSETOF_GC(CollisionDetail, m_info, 0xC);
CHECK_OFFSETOF_GC(CollisionDetail, m_sortKey, 0x44);
CHECK_SIZEOF_GC(CollisionDetail, 0x48);
CHECK_SIZEOF_PS2(CollisionDetail, 0x70);

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

/* Instance() and Create() are kept in CollisionManager.cpp's object (USA (GUPE8P) 0x8001FD38
 * and 0x8001FD6C, the pool at 0x80570CBC). */
typedef Sonicteam::System::Singleton<
    ObjectPool<SonicteamUSA::System::Collision::CollisionDetail>,
    Sonicteam::System::CreateStatic<ObjectPool<SonicteamUSA::System::Collision::CollisionDetail> > >
    CollisionDetailPoolSingleton;

namespace SonicteamUSA {
namespace System {
namespace Collision {

inline CollisionHitInfo::CollisionHitInfo(const Vector3 &point, float distance, float separation,
                                          const Vector3 &normal, CollisionHitKind kind, int index,
                                          CollisionContact contact, const Vector3 &faceNormal)
    : m_point(point), m_distance(distance), m_separation(separation), m_normal(normal),
      m_faceNormal(faceNormal), m_kind(kind), m_index(index), m_contact(contact) {}

inline CollisionHitInfo::CollisionHitInfo()
    : m_kind(COLLISION_HIT_FACE), m_index(-1), m_contact(COLLISION_CONTACT_OVERLAPPING) {}

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

#endif
