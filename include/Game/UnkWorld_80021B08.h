#ifndef GAME_UNKWORLD_80021B08_H
#define GAME_UNKWORLD_80021B08_H

#include "Game/AttackCallback.h"
#include "Game/BitTable.h"
#include "Game/CharaColliBase.h"
#include "Game/CharInfo.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkSphere_80021C04.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct RwV3d;
struct UnkWorldEntry_800C7768;

struct _stMtnPlayWork;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* The collision world: it owns the probes, which are CharaColliBase objects, in one list per group
 * (CharaColliBase::field_0x4) and a table of the groups that collide (placeholder name; see
 * WorldSingleton). Layout from its constructor (USA (GUPE8P) 0x800C8C2C, for the static object of
 * 0x1C bytes that WorldSingleton::Instance returns) and fn_800C76C0.
 * The functions are members, and the weak and shared pointers and the callback that they take are
 * passed by value: the Xbox version hands the world to each of them in ecx, also to those that do
 * not use it, and the number of bytes they take off the stack leaves room for whole copies.
 * The parameters called order are rotation orders (see fn_8001E070); shapeRotation and shapeOrder
 * rotate the shape around its centre, which is relative to the probe's position. */
class UnkWorld_80021B08 {
  public:
    UnkWorld_80021B08();
    ~UnkWorld_80021B08();

    /* Deletes the entries, destroys the group table in place and clears the entry pointer and
     * count (behaviour from its body; name not recovered). The table is not rebuilt, so the world
     * must be set up again (its caller resets the game state) before it is used. */
    void fn_800C8B80();

    /* The functions that create a probe, add it to the world and return it (behaviour inferred).
     * flags goes to the probe's ranges, group selects the probe's list, and the word after it is
     * passed on to both and not understood. owner is the character info that the probe belongs to;
     * fn_800C81F4, fn_800C7F7C, fn_800C7DEC, fn_800C7C34, fn_800C7A84 and fn_800C78D4 also take the
     * position and the rotation from it. */
    /* From the loaded collision data collision: a CharaColliBody for one shape or a
     * CharaColliGeneral for more (the word at 0x14 of the data is not 0). group is a full word:
     * AttackObject's constructor passes a word member unchanged (USA (GUPE8P) 0x801993B0), and this
     * function truncates it to 16 bits itself (0x800C8720). */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    fn_800C86A8(const void *collision, const Vector3 &position, const UnkRotation3 &rotation,
                int order, int group, u16 arg6, boost::weak_ptr<CharInfo> owner);
    /* The same from the owner's position. */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    fn_800C81F4(boost::weak_ptr<CharInfo> owner, const void *collision, int group, u16 arg4);
    /* A CharaColliGeneralBone, whose ranges follow the bones of the motion control motion. group is
     * a full word: BossCharaColli's object passes a word of its record without masking it
     * (0x80179608). The TurnOver gadget passes the file that GadgetModelInfo's fn_801616CC returns
     * and the motion of the same part. The collision data is const: BossCharaColli's object also
     * passes the shape lists of the boss parameter tables (UnkBossParamRecord::field_0x0), which
     * the boss files define as constant data in .rodata. */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    fn_800C7F7C(boost::weak_ptr<CharInfo> owner, const void *collision, _stMtnPlayWork *motion,
                int group, u16 arg5);
    /* A sphere at position. position and center are references (inferred): DevilDoomCtrlUnit_Bit's
     * Appear passes the vector that a function returns by value at USA (GUPE8P) 0x80325CCC to the
     * call at 0x80325CF8 without a copy, and the constructor at 0x8032F704 builds the vector for
     * center inside the call (0x8032F870). Portable C++ can pass such temporaries only by
     * reference. */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    fn_800C7EA8(const Vector3 &position, float radius, int flags, int group, u16 arg4,
                boost::weak_ptr<CharInfo> owner, const Vector3 &center);
    /* A sphere at the owner's position. */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    fn_800C7DEC(boost::weak_ptr<CharInfo> owner, float radius, int flags, int group, u16 arg5,
                const Vector3 &center);
    /* A box at position. FallRoad builds halfExtents, rotation and center as temporaries in the
     * call, and fn_801C8470 passes the result of GetPos() for position, so all four are references
     * (inferred). */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    fn_800C7D04(const Vector3 &position, const Vector3 &halfExtents, const UnkRotation3 &rotation,
                int order, int flags, int group, u16 arg7, boost::weak_ptr<CharInfo> owner,
                const Vector3 &center, const UnkRotation3 &shapeRotation, int shapeOrder);
    /* A box at the owner's position. halfExtents as a reference is inferred: the ElecCoreWall
     * constructor builds a temporary vector for it after the owner argument. */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    fn_800C7C34(boost::weak_ptr<CharInfo> owner, const Vector3 &halfExtents, int flags, int group,
                u16 arg5, const Vector3 &center, const UnkRotation3 &shapeRotation, int shapeOrder);
    /* A cylinder at position. */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    fn_800C7B4C(const Vector3 &position, const UnkRotation3 &rotation, int order, int flags,
                int group, u16 arg6, boost::weak_ptr<CharInfo> owner, const Vector3 &center,
                const UnkRotation3 &shapeRotation, int shapeOrder, float halfLength, float radius);
    /* A cylinder at the owner's position. */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    fn_800C7A84(boost::weak_ptr<CharInfo> owner, float halfLength, float radius, int flags,
                int group, u16 arg6, const Vector3 &center, const UnkRotation3 &shapeRotation,
                int shapeOrder);
    /* A capsule at position. center as a reference is inferred from Parts::Body (USA (GUPE8P)
     * 0x802D6C18), which builds it as a temporary in the call, after the owner. */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    fn_800C799C(const Vector3 &position, const UnkRotation3 &rotation, int order, int flags,
                int group, u16 arg6, boost::weak_ptr<CharInfo> owner, const Vector3 &center,
                const UnkRotation3 &shapeRotation, int shapeOrder, float halfLength, float radius);
    /* A capsule at the owner's position. */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
    fn_800C78D4(boost::weak_ptr<CharInfo> owner, int flags, int group, u16 arg5,
                const Vector3 &center, const UnkRotation3 &shapeRotation, int shapeOrder,
                float halfLength, float radius);
    /* Resets the probe pointer (behaviour inferred; the pointer is passed by address). */
    void fn_800C78B0(boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> *probe);

    /* When count differs from field_0x4, stores it, replaces field_0x8 with a count by count table
     * of clear bits, deletes the entries and creates count new ones (behaviour from its body; the
     * void return is inferred). */
    void fn_800C76C0(u32 count);

    /* Inserts node into hits, which is kept ordered by probe address: before the first result with
     * a higher address, replacing a result for the same probe, or at the end. Results whose probe
     * no longer exists are dropped on the way; a node whose own probe no longer exists is not
     * inserted (behaviour from its body). */
    void fn_800C74F8(SonicteamUSA::System::Collision::CollisionResultList *hits,
                     SonicteamUSA::System::Collision::CollisionResult *node);
    /* Drops the results whose probe no longer exists and the result for probe from hits (behaviour
     * from its body). */
    void fn_800C73F0(SonicteamUSA::System::Collision::CollisionResultList *hits,
                     SonicteamUSA::System::CharaColli::CharaColliBase *probe);
    /* The world's per-frame update, called by CharaColliManageTask::Update (placeholder name;
     * behaviour inferred): tests every pair of active probes whose groups collide, updates both
     * probes' result lists and runs the attack callbacks for new hits. The task does not pass its
     * time step: it keeps no float across the call. */
    void fn_800C6C80();
    /* The point of a hit node: its hit's point, else its range's position, else the zero vector;
     * also the zero vector for a null node (behaviour from its body). */
    Vector3 fn_800C6BF8(const SonicteamUSA::System::Collision::CollisionResult *node);
    /* The normal of a hit node: its hit's normal, else the unit vector along y; the zero vector for
     * a null node (behaviour from its body). */
    Vector3 fn_800C6B84(const SonicteamUSA::System::Collision::CollisionResult *node);
    /* Returns the result in probe's hit list whose target is other, or 0 (behaviour inferred). */
    SonicteamUSA::System::Collision::CollisionResult *
    fn_800C6AA0(SonicteamUSA::System::CharaColli::CharaColliBase *probe,
                SonicteamUSA::System::CharaColli::CharaColliBase *other);
    /* Runs the attack callbacks between the attack objects of probe and target for node, a result
     * in probe's hit list; reverse is target's result for probe, looked up when 0 (behaviour
     * inferred). */
    void fn_800C6664(SonicteamUSA::System::CharaColli::CharaColliBase *probe,
                     SonicteamUSA::System::CharaColli::CharaColliBase *target,
                     SonicteamUSA::System::Collision::CollisionResult *node,
                     SonicteamUSA::System::Collision::CollisionResult *reverse, void *payload);
    /* Runs the attack's callbacks against target, the object that node hit (placeholder name;
     * behaviour inferred). fn_800C40C4 and the queries below call it; payload is forwarded
     * unchanged. */
    void fn_800C6220(boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack,
                     SonicteamUSA::System::CharaColli::CharaColliBase *target,
                     SonicteamUSA::System::Collision::CollisionResult *node, void *payload);

    /* Whether the probe touches the segment (behaviour inferred). It is false when the probe has
     * expired or its locked pointer is null; otherwise it calls the probe's UnkSlot29 and returns
     * whether UnkSlot22 returns nonzero, called with the segment, info and no predicate. The locked
     * pointer is released before those calls. */
    bool fn_800C6174(const Sonicteam::System::Geometry::Line *segment,
                     boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe,
                     UnkProbeHitPart_8001E9E8 *info);
    /* The segment form of fn_800C5478: the same walk and results with the probes' segment test
     * (behaviour from its body; names inferred). */
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_800C5D74(const Sonicteam::System::Geometry::Line *segment, u32 group, bool withHit,
                SonicteamUSA::System::Collision::CollisionResultList *hits,
                UnkProbePredicate predicate, std::intptr_t context,
                boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack);
    /* The segment form of fn_800C5478 that returns a new node for the nearest probe hit, or null
     * (behaviour from its body; names inferred). Each hit shortens the segment to its point; the
     * attack is dispatched against the nearest probe only. */
    SonicteamUSA::System::Collision::CollisionResult *
    fn_800C5938(const Sonicteam::System::Geometry::Line *segment, u32 group, bool withHit,
                UnkProbePredicate predicate, std::intptr_t context,
                boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack);
    /* Whether the probe touches the sphere (behaviour inferred). It is false for an expired probe
     * and for one whose byte at 0x2A is zero; otherwise it calls the probe's UnkSlot29 and returns
     * whether UnkSlot24 returns nonzero, called with the sphere, info and no predicate. */
    bool fn_800C5878(const UnkSphere_80021C04 *sphere,
                     boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe,
                     UnkProbeHitPart_8001E9E8 *info);
    /* Tests the sphere against every probe of the groups that group tests against (the world's
     * table) and returns hits, allocating the list on the first hit when it is null. Expired probes
     * are erased on the way and probes whose field_0x2A is clear are skipped. With withHit set each
     * result carries a hit record, predicate and context are passed on, and the results are kept in
     * order of distance; otherwise they are prepended without a hit. When attack still exists it is
     * dispatched against each probe hit (fn_800C6220). Behaviour from its body; names inferred. */
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_800C5478(const UnkSphere_80021C04 *sphere, u32 group, bool withHit,
                SonicteamUSA::System::Collision::CollisionResultList *hits,
                UnkProbePredicate predicate, std::intptr_t context,
                boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack);
    /* Sweeps the sphere along motion through the probes of the groups in group, skipping the probes
     * that previous already holds, and adds a result for each probe it touches (behaviour
     * inferred). With withHit set, each result also gets hit details and the list keeps them
     * sorted. */
    SonicteamUSA::System::Collision::CollisionResultList *
    fn_800C4DE0(const UnkSphere_80021C04 *sphere, Vector3 *motion, u32 group, bool withHit,
                SonicteamUSA::System::Collision::CollisionResultList *hits,
                UnkProbePredicate predicate, std::intptr_t context,
                boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack,
                SonicteamUSA::System::Collision::CollisionResultList *previous);

    /* Adds probe to the world entry its group selects; behaviour from the bytes, name inferred.
     * Only this file calls it. */
    void fn_800C4B8C(boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe);
    /* Called by CharaColliBaseCharInfo's destructor with the probe being destroyed. From the list
     * of the probe's group it removes the entries that have expired or refer to the probe; then, in
     * each list that is not empty and whose group collides with the probe's, it removes the expired
     * entries and takes such entries out of the hit lists of the remaining probes (behaviour
     * inferred from its body). The pointer is typed as the base class: the body reads only the
     * group through it and compares it with the probes that the entries refer to. */
    void fn_800C46DC(SonicteamUSA::System::CharaColli::CharaColliBase *probe);
    /* Calls UnkSlot26 of every probe, which must all still exist (unchecked); the gadgets call it
     * where they draw their ranges for debugging (name inferred). The E3 2005 prototype (G9SJ8P)
     * has this function at 0x800EA608 and calls it once per frame from its TestNaitoTask. Here
     * nothing calls it, so the linker removes it, but the copies of the list and iterator functions
     * that it uses stay (USA (GUPE8P) 0x800C4650 to 0x800C46DC). */
    void DrawProbes();
    /* The character info that the probe belongs to, or an empty pointer (behaviour inferred). */
    boost::weak_ptr<CharInfo>
    fn_800C4568(boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> target);
    /* Creates the attack object of a probe and returns it (behaviour inferred). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
    fn_800C4374(boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe);
    /* The attack object of a probe that is a CharaColliBaseCharInfo (its member at 0x38), or an
     * empty pointer for any other probe (behaviour inferred). */
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
    fn_800C42D0(boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe);
    /* When attack still exists, sets its field_0x55 to 1 and its field_0x3C to arg2, stores
     * callback as its callback (field_0x1C) and returns true; otherwise returns false (behaviour
     * inferred). */
    bool fn_800C423C(boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack,
                     int arg2, AttackCallback callback);
    /* Calls fn_800C40C4 with a copy of attack and payload for every node of hits (behaviour from
     * its body). */
    void fn_800C4190(boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack,
                     SonicteamUSA::System::Collision::CollisionResultList *hits, void *payload);
    /* Locks the node's target and, when present, passes it with the attack, node and payload to
     * fn_800C6220 for the attack callbacks. The payload reaches the callbacks as
     * AttackCallbackParam::field_0x58 (see there for what the callers pass). */
    void fn_800C40C4(boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack,
                     SonicteamUSA::System::Collision::CollisionResult *node, void *payload);
    /* Whether the target of node still exists and has an attack object with a callback for being
     * hit (behaviour from its body). fn_8005AFE4 and Vehicle::AirSaucer call it before
     * fn_800C40C4. */
    bool fn_800C3ED4(SonicteamUSA::System::Collision::CollisionResult *node);
    /* Whether the bounding spheres of the two probes overlap, with a small tolerance (inferred
     * function, see its definition). */
    bool DoSpheresOverlap(SonicteamUSA::System::CharaColli::CharaColliBase *probe,
                          SonicteamUSA::System::CharaColli::CharaColliBase *other);

    /* 0x00 */ UnkWorldEntry_800C7768 *field_0x0; /* field_0x4 entries (new[]) */
    /* 0x04 */ int field_0x4;                     /* compared signed (USA (GUPE8P) 0x800C4A0C) */
    /* A field_0x4 by field_0x4 table; fn_801DDDD4 fills it from the table in
     * Game/fn_801DDDD4.cpp. */
    /* 0x08 */ SonicteamUSA::System::BitTable field_0x8;
};
CHECK_SIZEOF(UnkWorld_80021B08, 0x1C);

/* Instance() is kept in Game/fn_8001E858.cpp's object (USA (GUPE8P) 0x80021B08), the first file in
 * the link that calls it, with Create() expanded in it because the constructor is out of line. The
 * copies the other callers compile are discarded by the linker. PoleHolder's pooled .bss keeps
 * its 0xC-byte destructor record (0x8057D8A0) and, after the attack list pool's slot,
 * its 0x1C-byte instance slot. Nothing references that copy. */
typedef Sonicteam::System::Singleton<UnkWorld_80021B08,
                                     Sonicteam::System::CreateStatic<UnkWorld_80021B08> >
    WorldSingleton;

extern "C" {
/* True when one of the probe hits in the list is a character info whose virtual function at
 * vtable offset 0x24 reports true (behaviour inferred). */
bool fn_8015D2EC(SonicteamUSA::System::Collision::CollisionResultList *hits);
/* The same walk as fn_8015D2EC with another filter: true when one of the probe hits in the list
 * belongs to a character info that still exists (its weak pointer locks) and whose fn_80078B2C
 * (vtable offset 0x18) reports true; false for a null list or when no hit does (behaviour and the
 * bool result inferred: the callers test the low byte). */
bool fn_8015D3E8(SonicteamUSA::System::Collision::CollisionResultList *hits);
/* Tests the segment from start to end against the world; when it meets something, stores the
 * point in hit (unless hit is null) and returns true (behaviour inferred from its body). */
bool fn_8015D61C(Vector3 *hit, const Vector3 &start, const Vector3 &end);
/* Clips motion, the movement of a point at offset from the centre of a sphere of the given radius,
 * so that the point stops at the sphere's surface (behaviour inferred from its body). When offset
 * already lies within the radius (its squared length at most the squared radius plus 0.001) it
 * zeroes motion, stores the length of offset in distance when distance is not null and returns
 * true. When motion does not point towards the centre it returns false. Otherwise it solves for
 * where the point meets the surface (fn_8003B7AC); when a solution lies in [0, 1] it stores the
 * radius in distance (when not null), scales motion down to it and returns true, else it returns
 * false. */
bool fn_800245C8(const RwV3d *offset, RwV3d *motion, float *distance, float radius);
/* Moves point along motion and stores in result where it meets the segment from the origin to
 * axis, returning whether it does (the RwV3d counterpart of fn_800259C0; behaviour from its body). */
bool fn_80025E2C(const RwV3d *point, const RwV3d *motion, const RwV3d *axis, RwV3d *result);
/* Returns the vector as a Vector3 (behaviour from its body). */
inline Vector3 fn_800169F8(const RwV3d *vector) {
    Vector3 result(vector->x, vector->y, vector->z);
    return result;
}
/* Returns the vector as an RwV3d (behaviour from its body: it copies a zero template and stores
 * the three components). */
RwV3d fn_8001DFE8(const Vector3 &vector);
}

#endif
