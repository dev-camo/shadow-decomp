#ifndef GAME_CHARACOLLIMANAGER_H
#define GAME_CHARACOLLIMANAGER_H

#include "Game/AttackCallback.h"
#include "Game/AttackLevel.h"
#include "Game/BitTable.h"
#include "Game/CharaColliBase.h"
#include "Game/CharInfo.h"
#include "Game/CollisionFilter.h"
#include "Game/CollisionResultList.h"
#include "Game/CullingGroup.h"
#include "Game/RotateOrder.h"
#include "Game/UnkSphere_80021C04.h"
#include "Game/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct RwV3d;
struct _stMtnPlayWork;
class CharaColliWeakList;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

class CharaColliAttack;

/* The manager of the collision objects (CharaColliBase) of the characters, the gadgets and the
 * vehicles. It has one list per culling group (CullingGroup) and a table of the groups that meet.
 * The lists hold weak pointers: an object belongs to whoever created it. The name and the namespace
 * are inferred from CharaColliManageTask (RTTI), the task that calls Update each frame; the names
 * of the functions and the members are inferred from their code and callers. Layout from its
 * constructor (USA (GUPE8P) 0x800C8C2C, for the static object of 0x1C bytes that
 * CharaColliManagerSingleton::Instance returns) and SetGroupCount.
 *
 * The functions are members, and the weak and shared pointers and the callback that they take are
 * passed by value: the Xbox version hands the object to each of them in ecx, also to those that do
 * not use it, and the number of bytes they take off the stack leaves room for whole copies. */
class CharaColliManager {
  public:
    CharaColliManager();
    ~CharaColliManager();

    /* Deletes the lists and clears their pointer and the count, so SetGroupCount must run again
     * before the manager is used (StageManager::stageFinalize calls this when a stage ends).
     * Matching builds destroy the group table in place, as the original does. The others free its
     * bits and keep the table. */
    void Finalize();

    /* Each of the next functions creates a collision object, adds it to the list of its group and
     * returns it.
     *
     * The forms with a position place the object there. owner is the character info that it belongs
     * to and can be empty. The forms that begin with the owner take the position and the rotation
     * from it, and the object follows it; the owner must be alive (unchecked).
     *
     * The object keeps id, but nothing reads it there. The functions for a single shape, which have
     * flags, pass id on to their range, where a selector finds it (RangeBase::field_0x20). In the
     * lists that the others take, each range has flags and an id of its own, and callers outside
     * this class pass 0 for id. center, shapeRotation and shapeOrder place the shape relative to
     * the object. */

    /* With the ranges that descs describes (UnkRangeDesc_80037668), a list that ends with an entry
     * without shape data: a CharaColliBody for one range or a CharaColliGeneral for more. Each
     * range has the flags and the id of its entry. group is a full word: AttackObject's constructor
     * passes a word member unchanged (USA (GUPE8P) 0x801993B0), and this function truncates it to
     * 16 bits itself (0x800C8720). */
    boost::shared_ptr<CharaColliBase> Create(const void *descs, const Vector3 &position,
                                             const Angle3 &rotation, RotateOrder order, int group,
                                             u16 id, boost::weak_ptr<CharInfo> owner);
    /* The same at the owner's position: a CharaColliBodyCharInfo or a CharaColliGeneralCharInfo. */
    boost::shared_ptr<CharaColliBase> Create(boost::weak_ptr<CharInfo> owner, const void *descs,
                                             int group, u16 id);
    /* A CharaColliGeneralBone: each range of descs follows the node of motion whose number is its
     * id. TurnOver passes the collision data and the motion of one model part. group is a full
     * word: BossCharaColli's object passes a word of its record without masking it (0x80179608).
     * descs is const: the same object passes the shape lists of the boss parameter tables
     * (BossCollisionDesc::ranges), which the boss files define as constant data in .rodata. */
    boost::shared_ptr<CharaColliBase> CreateGeneralBone(boost::weak_ptr<CharInfo> owner,
                                                        const void *descs, _stMtnPlayWork *motion,
                                                        int group, u16 id);
    /* A sphere. position and center are references (inferred): DevilDoomCtrlUnit_Bit's Appear
     * passes the vector that a function returns by value at USA (GUPE8P) 0x80325CCC to the call at
     * 0x80325CF8 without a copy, and the constructor at 0x8032F704 builds the vector for center
     * inside the call (0x8032F870). Portable C++ can pass such temporaries only by reference. */
    boost::shared_ptr<CharaColliBase> CreateSphere(const Vector3 &position, float radius, int flags,
                                                   int group, u16 id,
                                                   boost::weak_ptr<CharInfo> owner,
                                                   const Vector3 &center);
    /* The same at the owner's position. */
    boost::shared_ptr<CharaColliBase> CreateSphere(boost::weak_ptr<CharInfo> owner, float radius,
                                                   int flags, int group, u16 id,
                                                   const Vector3 &center);
    /* A box. FallRoad builds halfExtents, rotation and center as temporaries in the call, and
     * PJSCamera::CreateSetCameraColli passes the result of GetPos() for position, so all four are
     * references (inferred). */
    boost::shared_ptr<CharaColliBase>
    CreateBox(const Vector3 &position, const Vector3 &halfExtents, const Angle3 &rotation,
              RotateOrder order, int flags, int group, u16 id, boost::weak_ptr<CharInfo> owner,
              const Vector3 &center, const Angle3 &shapeRotation, RotateOrder shapeOrder);
    /* The same at the owner's position. halfExtents as a reference is inferred: the ElecCoreWall
     * constructor builds a temporary vector for it after the owner argument. */
    boost::shared_ptr<CharaColliBase>
    CreateBox(boost::weak_ptr<CharInfo> owner, const Vector3 &halfExtents, int flags, int group,
              u16 id, const Vector3 &center, const Angle3 &shapeRotation, RotateOrder shapeOrder);
    /* A cylinder along the z axis. */
    boost::shared_ptr<CharaColliBase>
    CreateCylinder(const Vector3 &position, const Angle3 &rotation, RotateOrder order, int flags,
                   int group, u16 id, boost::weak_ptr<CharInfo> owner, const Vector3 &center,
                   const Angle3 &shapeRotation, RotateOrder shapeOrder, float halfLength,
                   float radius);
    /* The same at the owner's position. */
    boost::shared_ptr<CharaColliBase> CreateCylinder(boost::weak_ptr<CharInfo> owner,
                                                     float halfLength, float radius, int flags,
                                                     int group, u16 id, const Vector3 &center,
                                                     const Angle3 &shapeRotation,
                                                     RotateOrder shapeOrder);
    /* A capsule along the z axis. center as a reference is inferred from Parts::Body (USA (GUPE8P)
     * 0x802D6C18), which builds it as a temporary in the call, after the owner. */
    boost::shared_ptr<CharaColliBase>
    CreateCapsule(const Vector3 &position, const Angle3 &rotation, RotateOrder order, int flags,
                  int group, u16 id, boost::weak_ptr<CharInfo> owner, const Vector3 &center,
                  const Angle3 &shapeRotation, RotateOrder shapeOrder, float halfLength,
                  float radius);
    /* The same at the owner's position. */
    boost::shared_ptr<CharaColliBase> CreateCapsule(boost::weak_ptr<CharInfo> owner, int flags,
                                                    int group, u16 id, const Vector3 &center,
                                                    const Angle3 &shapeRotation,
                                                    RotateOrder shapeOrder, float halfLength,
                                                    float radius);
    /* Gives a collision object up: resets the pointer. */
    void Release(boost::shared_ptr<CharaColliBase> *collision);

    /* When count differs from m_groupCount, stores it, replaces the table with one of count by
     * count clear bits, deletes the lists and creates count new ones (the void return is
     * inferred). */
    void SetGroupCount(u32 count);

    /* Inserts result into hits, which is kept ordered by the address of the object: before the
     * first result with a higher address, in place of a result for the same object, or at the end.
     * Results whose object no longer exists are dropped on the way. A result whose own object no
     * longer exists is not inserted. */
    void InsertResult(Collision::CollisionResultList *hits, Collision::CollisionResult *result);
    /* Drops the result for collision from hits and, on the way to it, the results whose object no
     * longer exists. */
    void RemoveResult(Collision::CollisionResultList *hits, CharaColliBase *collision);
    /* The update of each frame, called by CharaColliManageTask::Update: tests every pair of active
     * objects whose groups collide, updates the results of both and runs the attack callbacks of
     * those that touch. The task does not pass its time step: it keeps no float across the call. */
    void Update();
    /* The point of result: that of its detail, else the position of its range, else the zero
     * vector; also the zero vector when result is null. */
    Vector3 GetHitPoint(const Collision::CollisionResult *result);
    /* The normal of result: that of its detail, else the unit vector along y; the zero vector when
     * result is null. */
    Vector3 GetHitNormal(const Collision::CollisionResult *result);
    /* Returns collision's result for other, or null. */
    Collision::CollisionResult *FindResult(CharaColliBase *collision, CharaColliBase *other);
    /* Runs the attack callbacks of two objects that touch: those of first's attack on second and
     * those of second's attack on first. firstResult is first's result for second, secondResult is
     * second's result for first, looked up when null. payload is what the callbacks get as
     * AttackCallbackParam::m_payload. */
    void RunAttackCallbacks(CharaColliBase *first, CharaColliBase *second,
                            Collision::CollisionResult *firstResult,
                            Collision::CollisionResult *secondResult, void *payload);
    /* The same for attack and an object that a query found: result is the query's result for
     * target. */
    void RunAttackCallbacks(boost::weak_ptr<CharaColliAttack> attack, CharaColliBase *target,
                            Collision::CollisionResult *result, void *payload);

    /* Whether segment hits the object, which can have expired. info, when not null, receives the
     * hit. The object is updated first (UnkSlot29); whether it is active is not tested. */
    bool IsHit(const Sonicteam::System::Geometry::Line *segment,
               boost::weak_ptr<CharaColliBase> collision, Collision::CollisionHitInfo *info);
    /* Tests segment against every active object of the groups that collide with group and adds a
     * result to hits for each object that it hits. Returns hits, which is created at the first hit
     * when it is null. Expired objects are erased from the lists on the way.
     *
     * With withDetail set, each result has a CollisionDetail, the results are ordered by distance,
     * and filter, when not null, can reject ranges; it gets context in its record. Otherwise the
     * results have no detail, each one is put at the front, and filter is not used.
     *
     * When attack still exists, RunAttackCallbacks is called with it for each object that is hit,
     * without a payload. */
    Collision::CollisionResultList *
    FindHits(const Sonicteam::System::Geometry::Line *segment, u32 group, bool withDetail,
             Collision::CollisionResultList *hits, Collision::CollisionFilter filter,
             std::intptr_t context, boost::weak_ptr<CharaColliAttack> attack);
    /* The same for the nearest object alone: returns a new result for it, or null when segment hits
     * nothing. Each hit shortens a copy of segment to its point. Without withDetail nothing is
     * shortened, and the result is for the last object that is hit. */
    Collision::CollisionResult *FindNearestHit(const Sonicteam::System::Geometry::Line *segment,
                                               u32 group, bool withDetail,
                                               Collision::CollisionFilter filter,
                                               std::intptr_t context,
                                               boost::weak_ptr<CharaColliAttack> attack);
    /* Whether sphere hits the object. False when it has expired or is not active; the rest is as
     * for a segment. */
    bool IsHit(const UnkSphere_80021C04 *sphere, boost::weak_ptr<CharaColliBase> collision,
               Collision::CollisionHitInfo *info);
    /* FindHits for a sphere. */
    Collision::CollisionResultList *FindHits(const UnkSphere_80021C04 *sphere, u32 group,
                                             bool withDetail, Collision::CollisionResultList *hits,
                                             Collision::CollisionFilter filter,
                                             std::intptr_t context,
                                             boost::weak_ptr<CharaColliAttack> attack);
    /* FindHits for a sphere that moves along motion, which the tests shorten to the way up to the
     * hit. The objects that previous holds are skipped (previous can be null). With withDetail set,
     * the results are ordered by the squared length of the way, and a new one drops those whose
     * value is more than 0.001 above its own (CollisionResultList::InsertNearest). When a hit
     * leaves no way at all, the results so far are dropped and the remaining objects are tested
     * with the sphere in place. */
    Collision::CollisionResultList *FindHitsAlongMotion(const UnkSphere_80021C04 *sphere,
                                                        Vector3 *motion, u32 group, bool withDetail,
                                                        Collision::CollisionResultList *hits,
                                                        Collision::CollisionFilter filter,
                                                        std::intptr_t context,
                                                        boost::weak_ptr<CharaColliAttack> attack,
                                                        Collision::CollisionResultList *previous);

    /* Adds collision to the list of its group. Only this class's functions call it. */
    void Add(boost::shared_ptr<CharaColliBase> collision);
    /* Called by CharaColliBaseCharInfo's destructor with the object that is destroyed. From the
     * list of the object's group it removes the entries that have expired or refer to the object.
     * Then, in each list that is not empty and whose group collides with the object's, it removes
     * the expired entries, and from the results of the remaining objects those for expired objects
     * and for this one. The pointer is typed as the base class: the body reads only the group
     * through it and compares it with the objects that the entries refer to. */
    void Remove(CharaColliBase *collision);
    /* Calls DrawDebug of every object, which must all still exist (unchecked); the gadgets call it
     * where they draw their ranges for debugging. The E3 2005 prototype (G9SJ8P) has this function
     * at 0x800EA608 and calls it once per frame from its TestNaitoTask. Here nothing calls it, so
     * the linker removes it, but the copies of the list and iterator functions that it uses stay
     * (USA (GUPE8P) 0x800C4650 to 0x800C46DC). */
    void DrawDebug();
    /* The character info that the object belongs to, or an empty pointer. */
    boost::weak_ptr<CharInfo> GetOwner(boost::weak_ptr<CharaColliBase> collision);
    /* Creates the attack of an object and returns it, or an empty pointer when the object is not a
     * CharaColliBaseCharInfo. */
    boost::weak_ptr<CharaColliAttack> CreateAttack(boost::shared_ptr<CharaColliBase> collision);
    /* The attack of an object (CharaColliBaseCharInfo::field_0x38), or an empty pointer when the
     * object is not a CharaColliBaseCharInfo. */
    boost::weak_ptr<CharaColliAttack> GetAttack(boost::shared_ptr<CharaColliBase> collision);
    /* When attack still exists, opens its object to attacks with a strength above defense, for
     * which callback is called, and returns true; otherwise returns false. */
    bool SetDamageCallback(boost::weak_ptr<CharaColliAttack> attack, AttackLevel defense,
                           AttackCallback callback);
    /* RunAttackCallbacks for attack and the object of every result in hits. */
    void RunAttackCallbacks(boost::weak_ptr<CharaColliAttack> attack,
                            Collision::CollisionResultList *hits, void *payload);
    /* RunAttackCallbacks for attack and the object of result, when that still exists. */
    void RunAttackCallbacks(boost::weak_ptr<CharaColliAttack> attack,
                            Collision::CollisionResult *result, void *payload);
    /* Whether the object of result still exists and has an attack with a damage callback, which
     * SetDamageCallback sets. Weapon::Bullet::TestHit and Vehicle::AirSaucer call it before
     * RunAttackCallbacks. */
    bool HasDamageCallback(Collision::CollisionResult *result);
    /* Whether the bounding spheres of the two objects overlap, with a small tolerance (inferred
     * function, see its definition). */
    bool DoSpheresOverlap(CharaColliBase *collision, CharaColliBase *other);

    /* 0x00 */ CharaColliWeakList *m_groups; /* m_groupCount lists (new[]) */
    /* 0x04 */ int m_groupCount;             /* compared signed (USA (GUPE8P) 0x800C4A0C) */
    /* The bit of column x in row y is set when group x is tested against group y.
     * SetupCullingGroups fills the table. */
    /* 0x08 */ BitTable m_groupTable;
};
CHECK_SIZEOF(CharaColliManager, 0x1C);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* Instance() is kept in Game/CollisionManager.cpp's object (USA (GUPE8P) 0x80021B08), the first
 * file in the link that calls it, with Create() expanded in it because the constructor is out of
 * line. The copies the other callers compile are discarded by the linker. PoleHolder's pooled .bss
 * keeps its 0xC-byte destructor record (0x8057D8A0) and, after the attack list pool's slot, its
 * 0x1C-byte instance slot. Nothing references that copy. */
typedef Sonicteam::System::Singleton<
    SonicteamUSA::System::CharaColli::CharaColliManager,
    Sonicteam::System::CreateStatic<SonicteamUSA::System::CharaColli::CharaColliManager> >
    CharaColliManagerSingleton;

extern "C" {
/* Clips motion, the movement of a point at offset from the centre of a sphere of the given radius,
 * so that the point stops at the sphere's surface (behaviour inferred from its body). When offset
 * already lies within the radius (its squared length at most the squared radius plus 0.001) it
 * zeroes motion, stores the length of offset in distance when distance is not null and returns
 * true. When motion does not point towards the centre it returns false. Otherwise it solves for
 * where the point meets the surface (SolveQuadratic); when a solution lies in [0, 1] it stores the
 * radius in distance (when not null), scales motion down to it and returns true, else it returns
 * false. */
bool fn_800245C8(const RwV3d *offset, RwV3d *motion, float *distance, float radius);
/* Moves point along motion and stores in result where it meets the segment from the origin to axis,
 * returning whether it does (the RwV3d counterpart of fn_800259C0; behaviour from its body). */
bool fn_80025E2C(const RwV3d *point, const RwV3d *motion, const RwV3d *axis, RwV3d *result);
}

/* Returns the vector as a Vector3 (name inferred). */
inline Vector3 ToVector3(const RwV3d *vector) {
    Vector3 result(vector->x, vector->y, vector->z);
    return result;
}

#endif
