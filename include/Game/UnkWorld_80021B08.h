#ifndef GAME_UNKWORLD_80021B08_H
#define GAME_UNKWORLD_80021B08_H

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

/* The world object that owns the probes (placeholder name; see WorldSingleton). The functions below
 * create and query its probes, which are CharaColliBase objects. Layout from its constructor (USA
 * 0x800C8C2C, for the static object of 0x1C bytes that WorldSingleton::Instance returns) and
 * fn_800C76C0. */
class UnkWorld_80021B08 {
  public:
    UnkWorld_80021B08();
    ~UnkWorld_80021B08();

    /* 0x00 */ UnkWorldEntry_800C7768 *field_0x0; /* field_0x4 entries (new[]) */
    /* 0x04 */ int field_0x4;                     /* compared signed (USA (GUPE8P) 0x800C4A0C) */
    /* A field_0x4 by field_0x4 table; fn_801DDDD4 fills it from the table in
     * Game/fn_801DDDD4.cpp. */
    /* 0x08 */ SonicteamUSA::System::BitTable field_0x8;
};
CHECK_SIZEOF(UnkWorld_80021B08, 0x1C);

struct _stMtnPlayWork;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* Instance() is kept in Game/fn_8001E858.cpp's object (USA (GUPE8P) 0x80021B08), the first file in
 * the link that calls it, with Create() expanded in it because the constructor is out of line. The
 * copies the other callers compile are discarded by the linker. PoleHolder's pooled .bss keeps
 * its 0xC-byte destructor record (0x8057D8A0) and, after the attack list pool's slot,
 * its 0x1C-byte instance slot. Nothing references that copy. */
typedef Sonicteam::System::Singleton<UnkWorld_80021B08,
                                     Sonicteam::System::CreateStatic<UnkWorld_80021B08> >
    WorldSingleton;

extern "C" {
/* Runs the attack callbacks between the attack objects of probe and target for node, a result in
 * probe's hit list; reverse is target's result for probe, looked up when 0 (behaviour inferred). */
void fn_800C6664(UnkWorld_80021B08 *world, SonicteamUSA::System::CharaColli::CharaColliBase *probe,
                 SonicteamUSA::System::CharaColli::CharaColliBase *target,
                 SonicteamUSA::System::Collision::CollisionResult *node,
                 SonicteamUSA::System::Collision::CollisionResult *reverse, void *payload);
/* Returns the result in probe's hit list whose target is other, or 0 (behaviour inferred). */
SonicteamUSA::System::Collision::CollisionResult *
fn_800C6AA0(UnkWorld_80021B08 *world, SonicteamUSA::System::CharaColli::CharaColliBase *probe,
            SonicteamUSA::System::CharaColli::CharaColliBase *other);
/* Drops the results whose probe no longer exists and the result for probe from hits (behaviour
 * from its body; the world argument is unused). */
void fn_800C73F0(UnkWorld_80021B08 *world,
                 SonicteamUSA::System::Collision::CollisionResultList *hits,
                 SonicteamUSA::System::CharaColli::CharaColliBase *probe);
/* Inserts node into hits, which is kept ordered by probe address: before the first result with a
 * higher address, replacing a result for the same probe, or at the end. Results whose probe no
 * longer exists are dropped on the way; a node whose own probe no longer exists is not inserted
 * (behaviour from its body; the world argument is unused). */
void fn_800C74F8(UnkWorld_80021B08 *world,
                 SonicteamUSA::System::Collision::CollisionResultList *hits,
                 SonicteamUSA::System::Collision::CollisionResult *node);
/* Sweeps the sphere along motion through the probes of the groups in group, skipping the probes
 * that previous already holds, and adds a result for each probe it touches (behaviour inferred).
 * With withHit set, each result also gets hit details and the list keeps them sorted. */
SonicteamUSA::System::Collision::CollisionResultList *
fn_800C4DE0(UnkWorld_80021B08 *world, const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
            u32 group, bool withHit, SonicteamUSA::System::Collision::CollisionResultList *hits,
            UnkProbePredicate predicate, void *context,
            boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack,
            SonicteamUSA::System::Collision::CollisionResultList *previous);
/* Tests the sphere against every probe of the groups that group tests against (the world's
 * table) and returns hits, allocating the list on the first hit when it is null. Expired probes
 * are erased on the way and probes whose field_0x2A is clear are skipped. With withHit set each
 * result carries a hit record, predicate and context are passed on, and the results are kept in
 * order of distance; otherwise they are prepended without a hit. When attack still exists it is
 * dispatched against each probe hit (fn_800C6220). Behaviour from its body; names inferred. */
SonicteamUSA::System::Collision::CollisionResultList *
fn_800C5478(UnkWorld_80021B08 *world, const UnkSphere_80021C04 *sphere, u32 group, bool withHit,
            SonicteamUSA::System::Collision::CollisionResultList *hits, UnkProbePredicate predicate,
            void *context,
            boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack);
/* The segment form of fn_800C5478 that returns a new node for the nearest probe hit, or null
 * (behaviour from its body; names inferred). Each hit shortens the segment to its point; the
 * attack is dispatched against the nearest probe only. */
SonicteamUSA::System::Collision::CollisionResult *
fn_800C5938(UnkWorld_80021B08 *world, const Sonicteam::System::Geometry::Line *segment, u32 group,
            bool withHit, UnkProbePredicate predicate, void *context,
            boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack);
/* The point of a hit node: its hit's point, else its range's position, else the zero vector; also
 * the zero vector for a null node (behaviour from its body; the world argument is unused). */
Fn8040Vector3 fn_800C6BF8(UnkWorld_80021B08 *world,
                          const SonicteamUSA::System::Collision::CollisionResult *node);
/* The normal of a hit node: its hit's normal, else the unit vector along y; the zero vector for
 * a null node (behaviour from its body; the world argument is unused). */
Fn8040Vector3 fn_800C6B84(UnkWorld_80021B08 *world,
                          const SonicteamUSA::System::Collision::CollisionResult *node);
/* Deletes the entries, destroys the group table in place and clears the entry pointer and count
 * (behaviour from its body; name not recovered). The table is not rebuilt, so the world must be
 * set up again (fn_800C8B80's caller resets the game state) before it is used. */
void fn_800C8B80(UnkWorld_80021B08 *world);
/* The world's per-frame update, called by CharaColliManageTask::Update (placeholder name;
 * behaviour inferred): tests every pair of active probes whose groups collide, updates both
 * probes' result lists and runs the attack callbacks for new hits. The task does not pass its time
 * step: it keeps no float across the call. */
void fn_800C6C80(UnkWorld_80021B08 *world);
/* Runs the attack's callbacks against target, the object that node hit (placeholder name;
 * behaviour inferred). fn_800C40C4 and the queries fn_800C4DE0, fn_800C5478, fn_800C5938 and
 * fn_800C5D74 call it; payload is forwarded unchanged. */
void fn_800C6220(UnkWorld_80021B08 *world,
                 boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack,
                 SonicteamUSA::System::CharaColli::CharaColliBase *target,
                 SonicteamUSA::System::Collision::CollisionResult *node, void *payload);
/* Adds probe to the world entry its group selects (CharaColliBase::field_0x4); behaviour from the
 * bytes, name and parameter form inferred. Only this file calls it. */
void fn_800C4B8C(UnkWorld_80021B08 *world,
                 boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe);
/* Locks the node's target and, when present, passes it with the attack, node and payload
 * to fn_800C6220 for the attack callbacks. The world and payload are forwarded unchanged;
 * the payload reaches the callbacks as AttackCallbackParam::field_0x58 (see there for what
 * the callers pass). The void result and by-value weak-pointer spelling are inferred from the
 * callers and their copy/destruction of the argument. */
void fn_800C40C4(UnkWorld_80021B08 *world,
                 boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack,
                 SonicteamUSA::System::Collision::CollisionResult *node, void *payload);
/* Whether the target of node still exists and the world has an attack object for it (behaviour
 * inferred from the start of its body, which locks the target and passes it to fn_800C42D0;
 * USA (GUPE8P) 0x800C3ED4). fn_8005AFE4 and Vehicle::AirSaucer call it before fn_800C40C4. */
bool fn_800C3ED4(UnkWorld_80021B08 *world, SonicteamUSA::System::Collision::CollisionResult *node);
/* Calls fn_800C40C4 with a copy of attack and payload for every node of hits, from the node that
 * fn_8001EE04 returns up to the one that fn_8001EDEC returns (behaviour from its body). The
 * by-value spelling of attack is inferred: the body copies it for each call, which fits a
 * by-value or a const-reference parameter. */
void fn_800C4190(UnkWorld_80021B08 *world,
                 boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack,
                 SonicteamUSA::System::Collision::CollisionResultList *hits, void *payload);
/* Creates a probe sphere at position and returns it (behaviour inferred; flags, arg3 and arg4 are
 * not understood). owner is passed by value (inferred from the callers: every call in
 * USA (GUPE8P) passes the address of a temporary, and the two that pass a weak pointer they hold,
 * 0x80054A54 and 0x801DD788, copy it first). The position of radius right after position is
 * inferred from caller argument evaluation order (CannonBomb::SetupCollision at USA (GUPE8P)
 * 0x80054A54).
 * center goes unchanged to the UnkSphere_80035CEC constructor as the sphere's centre (the callee
 * forwards r10 to it at 0x800C7ED8; name inferred). The reference is inferred. Of the 34 calls in
 * each region, 33 pass the shared vector lbl_805E07A0, and the constructor at 0x8032F704 builds
 * its vector inside the call (0x8032F870), right after the owner temporary. Portable C++ can pass
 * that temporary only by reference: a pointer would need a named vector, constructed before the
 * owner temporary (this compiler also accepts the address of a temporary). position is a reference
 * for the same reason: DevilDoomCtrlUnit_Bit::Appear passes the vector that fn_8040FB08 returns by
 * value at USA (GUPE8P) 0x80325CCC to the call at 0x80325CF8 without a copy. */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800C7EA8(UnkWorld_80021B08 *world, const Fn8040Vector3 &position, float radius, int flags,
            int arg3, u16 arg4, boost::weak_ptr<CharInfo> owner, const Fn8040Vector3 &center);
/* Creates a probe in the world that WorldSingleton::Instance returns (placeholder name; the
 * arguments are not understood). */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800C7A84(UnkWorld_80021B08 *world, const boost::weak_ptr<CharInfo> &owner, float arg2,
            float arg3, int arg4, int arg5, u16 arg6, const Fn8040Vector3 *arg7,
            const UnkRotation3 *arg8, int arg9);
/* Creates a box probe for the character info that owner refers to, with the given half extents
 * (behaviour inferred from the bytes: it stores the three vectors arg6, halfExtents and arg7 at
 * 0x0, 0xC and 0x18 of a shape and wraps it like the other probes; arg4, arg5, arg6, arg7 and arg9
 * are not understood, and the world argument is unused). halfExtents as a const reference is
 * inferred: the ElecCoreWall constructor builds a temporary vector for it after the owner argument
 * and passes its address, which a pointer to a local would also produce. */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800C7C34(UnkWorld_80021B08 *world, const boost::weak_ptr<CharInfo> &owner,
            const Fn8040Vector3 &halfExtents, int flags, int arg4, u16 arg5,
            const Fn8040Vector3 *arg6, const UnkRotation3 *arg7, int arg9);
/* Creates a probe for the character info that owner refers to from a capsule (UnkCapsule_80030A5C)
 * built from position, rotation, arg7 and the two floats as its half length and radius (behaviour
 * inferred; the ELEC_BAR gadget passes half its bar length and 2 as the floats, the zero vector
 * lbl_805E07A0 as position and a quarter turn about y as rotation). Its constructor (0x80030A5C)
 * reads f1 and f2 only, and fn_800C78D4 passes the float registers on unchanged. The world argument
 * is unused; flags, arg4, arg5 and arg7 are passed on and not understood. */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800C78D4(UnkWorld_80021B08 *world, const boost::weak_ptr<CharInfo> &owner, int flags, int arg4,
            u16 arg5, const Fn8040Vector3 *position, const UnkRotation3 &rotation, int arg7,
            float halfLength, float radius);
/* Creates a probe sphere of the given radius around the character info that owner refers to, and
 * returns it (behaviour inferred; arg3, arg4, arg5 and arg6 are passed on and not understood).
 * radius sits after owner (as in fn_800C7C34 and fn_800C7EA8): in BirdBase::fn_801B62C4 (USA
 * (GUPE8P) 0x802CB8DC), the argument setup loads m_params->field_0x04 from r5 before forming
 * &owner in r5. */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800C7DEC(UnkWorld_80021B08 *world, const boost::weak_ptr<CharInfo> &owner, float radius,
            int arg3, int arg4, u16 arg5, const Fn8040Vector3 *arg6);
/* Creates an oriented box probe at position with the given half extents and rotation, and returns
 * it (behaviour inferred from the arguments only: RainEffect passes its position, half extents
 * and rotation; arg4 to arg6 and the five trailing arguments are not understood). The half
 * extents, the rotation and arg9 are passed by address; FallRoad builds all three as temporaries
 * in the call, after the weak pointer argument. The reference spelling is inferred: the bytes do
 * not distinguish pointers from references, and the reference form reproduces the constructor
 * (named-local pointer forms differ by 36 words). The position reference is also inferred.
 * fn_801C8470 passes the result of GetPos() directly in cases 1 and 4. */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800C7D04(UnkWorld_80021B08 *world, const Fn8040Vector3 &position,
            const Fn8040Vector3 &halfExtents, const UnkRotation3 &rotation, int arg4, int arg5,
            int arg6, u16 arg7, const boost::weak_ptr<CharInfo> &owner, const Fn8040Vector3 &arg9,
            const UnkRotation3 *arg10, int arg11);
/* Creates a probe at position and rotation with two float dimensions (placeholder names; arg3 to
 * arg6 and arg8 to arg10 are not understood; signature inferred from SetCameraDataManager's probe
 * builder at 0x801C8470). arg8 as a const reference is inferred from Parts::Body (USA (GUPE8P)
 * 0x802D6C18), which builds it as a temporary in the call, after the owner temporary. */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800C799C(UnkWorld_80021B08 *world, const Fn8040Vector3 &position, const UnkRotation3 &rotation,
            int arg3, int arg4, int arg5, u16 arg6, const boost::weak_ptr<CharInfo> &owner,
            const Fn8040Vector3 &arg8, const UnkRotation3 *arg9, int arg10, float arg11,
            float arg12);
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800C7B4C(UnkWorld_80021B08 *world, const Fn8040Vector3 &position, const UnkRotation3 &rotation,
            int arg3, int arg4, int arg5, u16 arg6, const boost::weak_ptr<CharInfo> &owner,
            const Fn8040Vector3 *arg8, const UnkRotation3 *arg9, int arg10, float arg11,
            float arg12);
/* Whether the probe touches the sphere (behaviour inferred). It is false for an expired probe and
 * for one whose byte at 0x2A is zero; otherwise it calls the probe's virtual function at vtable
 * offset 0x7C without arguments and returns whether the one at offset 0x68 returns nonzero, called
 * with the sphere, info and two zero arguments (no predicate or context). The world argument is
 * unused. */
bool fn_800C5878(UnkWorld_80021B08 *world, const UnkSphere_80021C04 *sphere,
                 const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> &probe,
                 UnkProbeHitPart_8001E9E8 *info);
/* Whether the probe touches the segment (behaviour inferred). It is false when the probe has
 * expired or its locked pointer is null; otherwise it calls the probe's virtual function at vtable
 * offset 0x7C without arguments and returns whether the one at offset 0x60 returns nonzero, called
 * with the segment, info and two zero arguments (no predicate or context). The locked pointer is
 * released before those calls. The world argument is unused. */
bool fn_800C6174(UnkWorld_80021B08 *world, const Sonicteam::System::Geometry::Line *segment,
                 const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> &probe,
                 UnkProbeHitPart_8001E9E8 *info);
/* Creates the attack object of a probe and returns it (behaviour inferred). */
boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
fn_800C4374(UnkWorld_80021B08 *world,
            boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe);
/* The attack object of a probe that is a CharaColliBaseCharInfo (its member at 0x38), or an empty
 * pointer for any other probe (behaviour inferred; the world argument is unused). */
boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
fn_800C42D0(UnkWorld_80021B08 *world,
            boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe);
/* True when one of the probe hits in the list is a character info whose virtual function at
 * vtable offset 0x24 reports true (behaviour inferred). */
bool fn_8015D2EC(SonicteamUSA::System::Collision::CollisionResultList *hits);
/* The same walk as fn_8015D2EC with another filter: true when one of the probe hits in the list
 * belongs to a character info that still exists (its weak pointer locks) and whose fn_80078B2C
 * (vtable offset 0x18) reports true; false for a null list or when no hit does (behaviour and the
 * bool result inferred: the callers test the low byte). */
bool fn_8015D3E8(SonicteamUSA::System::Collision::CollisionResultList *hits);
/* Resets the probe pointer (behaviour inferred; the world argument is unused and the pointer is
 * passed by address). */
void fn_800C78B0(UnkWorld_80021B08 *world,
                 boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> *probe);
/* The character info that the probe belongs to, or an empty pointer (behaviour inferred). */
boost::weak_ptr<CharInfo>
fn_800C4568(UnkWorld_80021B08 *world,
            boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> target);
/* The segment form of fn_800C5478: the same walk and results with the probes' segment test
 * (behaviour from its body; names inferred). */
SonicteamUSA::System::Collision::CollisionResultList *
fn_800C5D74(UnkWorld_80021B08 *world, const Sonicteam::System::Geometry::Line *segment, u32 group,
            bool withHit, SonicteamUSA::System::Collision::CollisionResultList *hits,
            UnkProbePredicate predicate, void *context,
            boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack);
/* Creates a probe for the character info that owner refers to from the loaded collision data
 * collision and returns it (behaviour inferred; arg3 and arg4 are passed on and not understood). */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800C81F4(UnkWorld_80021B08 *world, const boost::weak_ptr<CharInfo> &owner, const void *collision,
            int arg3, u16 arg4);
/* Builds one of two probe objects (100 or 108 bytes, chosen by the word at 0x14 of the loaded
 * collision data collision) at position and rotation for the character info that owner refers
 * to, registers it with the world and returns it (behaviour inferred; arg4, arg5 and arg6 are
 * passed on and not understood). arg5 is a full word: AttackObject's constructor passes a word
 * member unchanged (USA (GUPE8P) 0x801993B0), and this function truncates it to 16 bits itself
 * (0x800C8720). */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800C86A8(UnkWorld_80021B08 *world, const void *collision, const Fn8040Vector3 *position,
            const UnkRotation3 *rotation, int arg4, int arg5, u16 arg6,
            const boost::weak_ptr<CharInfo> &owner);
/* Tests the segment from start to end against the world; when it meets something, stores the
 * point in hit (unless hit is null) and returns true (behaviour inferred from its body). */
bool fn_8015D61C(Fn8040Vector3 *hit, const Fn8040Vector3 &start, const Fn8040Vector3 &end);
/* Called by CharaColliBaseCharInfo's destructor with the probe being destroyed. From the world's
 * list for the probe's halfword at 0x4 it removes the entries that have expired or refer to the
 * probe; then, in each list whose word at 0x4 is nonzero and for which fn_80039CA0 is true with
 * that halfword, it removes the expired entries and takes such entries out of the hit lists of
 * the remaining probes (behaviour inferred from its body). The pointer is typed as the base
 * class: the body reads only that halfword through it and compares it with the probes that the
 * entries refer to. */
void fn_800C46DC(UnkWorld_80021B08 *world, SonicteamUSA::System::CharaColli::CharaColliBase *probe);
/* Builds a 0x70-byte probe (constructor at 0x800C3B4C) for the character info that owner refers
 * to from the collision data collision and the motion control motion, registers it with the world
 * and returns it (behaviour inferred from its body; arg4, which it converts to the 16-bit value
 * the constructor receives (0x800C7FDC), and arg5 are passed on and not understood). arg4 is a
 * word: BossCharaColli's object passes a word of its record without masking it (0x80179608). The
 * TurnOver gadget passes the file that GadgetModelInfo's fn_801616CC returns, the motion of the
 * same part, 3 and 0. Passing owner by const reference is inferred, as for fn_800C86A8. The
 * collision data is const: BossCharaColli's object also passes the shape lists of the boss
 * parameter tables (UnkBossParamRecord::field_0x0), which the boss files define as constant data
 * in .rodata. */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800C7F7C(UnkWorld_80021B08 *world, const boost::weak_ptr<CharInfo> &owner, const void *collision,
            _stMtnPlayWork *motion, int arg4, u16 arg5);
/* When count differs from field_0x4, stores it, replaces field_0x8 with a count by count table of
 * clear bits, deletes the entries and creates count new ones (behaviour from its body; the void
 * return is inferred). */
void fn_800C76C0(UnkWorld_80021B08 *world, u32 count);
/* Clips motion, the movement of a point at offset from the centre of a sphere of the given radius,
 * so that the point stops at the sphere's surface (behaviour inferred from its body). When offset
 * already lies within the radius (its squared length at most the squared radius plus 0.001) it
 * zeroes motion, stores the length of offset in distance when distance is not null and returns true. When motion does not point towards the
 * centre it returns false. Otherwise it solves for where the point meets the surface
 * (fn_8003B7AC); when a solution lies in [0, 1] it stores the radius in distance (when not null),
 * scales motion down to it and returns true, else it returns false. */
bool fn_800245C8(const RwV3d *offset, RwV3d *motion, float *distance, float radius);
/* Moves point along motion and stores in result where it meets the segment from the origin to
 * axis, returning whether it does (the RwV3d counterpart of fn_800259C0; behaviour from its body). */
bool fn_80025E2C(const RwV3d *point, const RwV3d *motion, const RwV3d *axis, RwV3d *result);
/* Returns the vector as an Fn8040Vector3 (behaviour from its body). */
inline Fn8040Vector3 fn_800169F8(const RwV3d *vector) {
    Fn8040Vector3 result(vector->x, vector->y, vector->z);
    return result;
}
/* Returns the vector as an RwV3d (behaviour from its body: it copies a zero template and stores
 * the three components). */
RwV3d fn_8001DFE8(const Fn8040Vector3 &vector);
}

#endif
