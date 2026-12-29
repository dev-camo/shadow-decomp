#ifndef GAME_COLLISIONMANAGER_H
#define GAME_COLLISIONMANAGER_H

#include "Game/CollisionFilter.h"
#include "Game/CollisionResultList.h"
#include "Game/CullingGroup.h"
#include "Game/Geometry.h"
#include "Game/Singleton.h"
#include "rw/rwcore.h"
#include <cstdint>
#include <list>

struct UnkSphere_80021C04;
struct RpCollisionTriangle;
struct RpIntersection;
struct RpWorld;
struct RpWorldSector;

/* A plane that the two triangle tests check a triangle against (placeholder names; layout from
 * fn_80024AC8, which reads the point at 0x8 and the normal at 0x14 of each list node, after the
 * node's two links). */
struct UnkProbePlane_80023AF0 {
    /* 0x0 */ Vector3 point;
    /* 0xC */ Vector3 normal;
};

/* The list that the two triangle tests walk. The out-of-line copies of its end, begin and
 * postfix increment follow fn_800221A8, which first uses them (USA (GUPE8P) 0x80023AA0-0x80023B24:
 * end calls the sentinel accessor at 0x80023AD4, which returns the list's address plus 4). It is
 * not a CollisionResultList, whose nodes link at 0x1C. */
typedef std::list<UnkProbePlane_80023AF0> UnkProbeList_80023AF0;

/* The stage's collision world (placeholder name): it searches the stage's blocks and the probes of
 * CharaColliManager. It has no members that the code reads: its creating function (USA (GUPE8P)
 * 0x80020D74) constructs nothing and registers the destructor (0x80022150), which is defined out of
 * line in Game/fn_8001E858.cpp. The empty inline constructor is inferred: without a constructor the
 * compiler expands the creating function into the accessor, while the original keeps it as a
 * function of its own. The functions are members: the Xbox version takes the world in ecx for each
 * of them, and they remove only their other arguments from the stack. */
class UnkWorld_80020D40 {
  public:
    UnkWorld_80020D40() {}
    ~UnkWorld_80020D40();

    /* The three queries below return a new list that the caller deletes, or 0 when they hit
     * nothing. Bit 0 of flags selects the blocks and bit 1 the probes of the groups that meet group
     * (CullingGroup). predicate, unless it is 0, is asked before each test, with context in its
     * record. */
    /* Collects the hits along segment, ordered by their distance. */
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_80021FE4(const Sonicteam::System::Geometry::Line *segment, int flags, int group,
                UnkProbePredicate predicate, std::intptr_t context);
    /* Collects the hits of sphere; negativeHits, unless it is 0, receives those with a negative
     * distance (inferred). */
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_80021CA4(const UnkSphere_80021C04 *sphere, int flags, int group, UnkProbePredicate predicate,
                std::intptr_t context,
                SonicteamUSA::System::Collision::CollisionResultList *negativeHits);
    /* Collects the hits of sphere moved along motion. previous is the list that the previous call
     * of a loop returned, or 0; the caller deletes it (SlideSphereThroughCollision). The meaning
     * of arg8 is unknown: the blocks' test receives its negation, and the probes' test receives
     * previous only when it is set. */
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_80021934(const UnkSphere_80021C04 *sphere, Vector3 *motion, int flags, int group,
                SonicteamUSA::System::Collision::CollisionResultList *previous,
                UnkProbePredicate predicate, std::intptr_t context, bool arg8);
    /* The hit along segment that is nearest to its start, as a new result that the caller deletes,
     * or 0. */
    SonicteamUSA::System::Collision::CollisionResult *
    fn_80021E24(const Sonicteam::System::Geometry::Line *segment, int flags, int group,
                UnkProbePredicate predicate, std::intptr_t context);
    /* The movement along the hit's face normal that takes a sphere of the given radius at center
     * out of the surface it touches (behaviour inferred from its body). */
    Vector3 fn_8001E858(UnkProbeHit_8001E9BC *hit, const Vector3 *center, float radius);

    /* The tests of one block's world, which the queries above call for each block (see their
     * definitions). */
    SonicteamUSA::System::Collision::CollisionResult *
    fn_80021678(RpWorld *rpWorld, const Sonicteam::System::Geometry::Line *segment,
                UnkProbePredicate predicate, std::intptr_t context, float *distance, float length);
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_800215C0(RpWorld *rpWorld, const UnkSphere_80021C04 *sphere, UnkProbePredicate predicate,
                std::intptr_t context, SonicteamUSA::System::Collision::CollisionResultList *hits,
                SonicteamUSA::System::Collision::CollisionResultList *negativeHits);
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_80021480(RpWorld *rpWorld, const UnkSphere_80021C04 *sphere, Vector3 *motion,
                SonicteamUSA::System::Collision::CollisionResultList *previous,
                UnkProbePredicate predicate, std::intptr_t context,
                SonicteamUSA::System::Collision::CollisionResultList *hits, bool arg8);
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_8001EE0C(RpWorld *rpWorld, RwSphere *sphere, RwV3d *motion, UnkProbeList_80023AF0 *arg4,
                SonicteamUSA::System::Collision::CollisionResultList *previous,
                UnkProbePredicate predicate, std::intptr_t context,
                SonicteamUSA::System::Collision::CollisionResultList *hits, bool arg9,
                float radius);
    /* Called by the triangle callback of fn_800215C0. */
    void fn_800201D4(RpIntersection *intersection, RpWorldSector *sector,
                     RpCollisionTriangle *triangle, float distance);
};

/* Instance() and Create() are kept in Game/fn_8001E858.cpp's object (USA (GUPE8P) 0x80020D40 and
 * 0x80020D74), the first file in the link that calls them; the copies the other callers compile are
 * discarded by the linker. */
typedef Sonicteam::System::Singleton<UnkWorld_80020D40,
                                     Sonicteam::System::CreateStatic<UnkWorld_80020D40> >
    ProbeWorldSingleton;

extern "C" {
void fn_8001E9F8(SonicteamUSA::System::Collision::CollisionResultList *hits);
/* Solves inPlane = e1 * t1 + e2 * t2 for a point in the plane with normal n (defined in
 * fn_8001E858.cpp; behaviour from its body). */
extern "C" void fn_80020F48(const Vector3 *e1, const Vector3 *e2, const Vector3 *inPlane,
                            const Vector3 *normal, float *t1, float *t2);

/* The two triangle tests of fn_8001EE0C (signatures inferred from its calls and from how the
 * callees read their arguments; the meanings of list and of the trailing arguments, which come
 * from fn_8001EE0C's caller, are unknown). list may be null: fn_800221A8 tests it before walking
 * it (fn_80023AF0, USA (GUPE8P) 0x800224F8), and fn_80024AC8 walks it the same way (0x80024BE8).
 * fn_8001EE0C calls fn_800221A8 while the sphere moves and fn_80024AC8, with the motion it
 * started with, once it rests. Both return whether the sphere meets the triangle with corners
 * corners[0..2] and fill contact, distance, kind (an edge or a corner for the cases that
 * fn_8001EE0C builds a direction for) and index (which fn_8001EE0C sets to -1 first). sphere points
 * to const: both read the centre ahead of stores to their local vectors (0x80024B34-0x80024B48
 * before 0x80024B54), which the compiler does only for a parameter that points to const. */
bool fn_800221A8(const RwSphere *sphere, RwV3d *motion, RwV3d **corners, RwV3d *contact,
                 float *distance, UnkProbeHitKind_8001E9E8 *kind, int *index,
                 UnkProbeList_80023AF0 *list, float radius,
                 SonicteamUSA::System::Collision::CollisionResultList *arg9, bool arg10);
bool fn_80024AC8(const RwSphere *sphere, RwV3d **corners, RwV3d *contact, float *distance,
                 UnkProbeHitKind_8001E9E8 *kind, int *index, UnkProbeList_80023AF0 *list,
                 SonicteamUSA::System::Collision::CollisionResultList *arg7, float radius,
                 RwV3d *motion, bool arg9, bool arg10);
}

#endif
