#ifndef GAME_GADGET_COMMON_HEALINGUNIT_H
#define GAME_GADGET_COMMON_HEALINGUNIT_H

#include "Game/Common/CharCommand.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetPickup.h"
#include "Game/Common/PickupCharInfo.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class SetAdapter;

namespace HealingUnit {

/* HealingUnit::HealingBlast (class name from RTTI, with Task as its only base): a task with a
 * character info ("HealingBlast") at a position, a collision sphere there with a
 * GadgetCharCollision, and an effect. The first time m_charCollision passes the collision object's
 * hits on, OnCollision sends the character infos in them RecoverCommands (see OnCollision). The
 * 1-second timer counts down from the second update on; the update that finds it <= 0 enters
 * STATE_FINISHED and the next one marks the task finished. Method and member names are inferred,
 * and so are the parameters' pointer, reference and const spellings. */
class HealingBlast : public Task {
  public:
    /* The two sizes of the blast (names inferred from their effects, COMMON_EFFECT_HEALSPHERE and
     * COMMON_EFFECT_HEALSPHERELV2). An enumeration in the original too: the constructor compares a
     * word in the GameCube releases (USA (GUPE8P) 0x80107B18) and a single byte in the PS2 release
     * (SLUS-21261, 0x4446C0), as the enumerations of the two compilers are. */
    enum Type { TYPE_LEVEL1 = 0, TYPE_LEVEL2 = 1 };

    /* The values of m_state (names inferred). Nothing stores STATE_UNUSED_1. */
    enum State { STATE_START = 0, STATE_UNUSED_1 = 1, STATE_RUNNING = 2, STATE_FINISHED = 3 };

    /* Builds the Task under parent, sets the task name to s_name, builds the character info
     * (CreateGadgetCharInfo with ID_HEALING_UNIT and "HealingBlast") and copies *position to its
     * position. TYPE_LEVEL1 gives a collision radius of 20 and COMMON_EFFECT_HEALSPHERE,
     * TYPE_LEVEL2 a radius of 40 and COMMON_EFFECT_HEALSPHERELV2, and any other value a radius of 0
     * and effect 0. Creates the collision sphere at the character info's position (CreateSphere
     * with 0x40000, CULLING_GROUP_PLAYER_ATTACK, 0, an empty owner and g_zeroVector), wraps it in
     * m_charCollision with OnCollision as its collision callback, starts the effect at the position
     * with the direction (0, 1, 0), stores amount, enters STATE_START with the timer at 1 and
     * copies owner. */
    HealingBlast(Task *parent, const boost::weak_ptr<CharInfo> &owner, const Vector3 *position,
                 float amount, Type type);
    /* Clears the effect's active flag while the effect exists, before the members are
     * destroyed. */
    virtual ~HealingBlast();
    /* First the state: STATE_START enters STATE_RUNNING; STATE_RUNNING counts the timer down by dt
     * and enters STATE_FINISHED once it is <= 0 (a NaN timer never is); STATE_FINISHED finishes the
     * task. Then, in every state, updates m_charCollision when it is not null, which can call
     * OnCollision in the same update. */
    virtual void Update(float dt);

    /* Creates a HealingBlast under the Gadget root (only when the allocation succeeds) with owner,
     * position, type and the amount 1. The unit and ThrowVacuumBomb::Bomb::OnHit pass TYPE_LEVEL1,
     * Weapon::Bullet::Cannon::OnHit passes both types. */
    static void Create(const boost::weak_ptr<CharInfo> &owner, const Vector3 *position, Type type);

    /* The collision callback of m_charCollision: sends everything in the collision object that can
     * recover a RecoverCommand with the owner and the amount (ForEachRecoverableHit, SendRecover).
     * Then disables the callbacks of m_charCollision, so this runs once. */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x28 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x30 */ boost::shared_ptr<GadgetCharCollision> m_charCollision; /* of the collision sphere */
    /* 0x38 */ boost::weak_ptr<CharInfo> m_owner; /* the sender of the RecoverCommands */
    /* 0x40 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x48 */ State m_state;
    /* 0x4C */ float m_amount; /* passed to each RecoverCommand; Create passes 1 */
    /* 0x50 */ float m_timer;  /* seconds left in STATE_RUNNING */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(HealingBlast, 0x58);

/* HealingUnit::HealingUnit (class name from RTTI, with GadgetPickup::PickupBase, GadgetCharInfo and
 * CharInfo as its bases): the object that the player picks up, throws or casts. It keeps a
 * PickupCharInfo of its own (m_charInfo, also named "HealingUnit") with a target, and the model of
 * HEALINGUNIT.BIN. Behaviour inferred from the code:
 * - In STATE_WAITING with FLAG_PICKED clear a PickupCommand makes it picked up (see OnCommand); the
 *   next update sends the picker a ReadyCommand only when the picker's weak pointer locks, and
 *   enters STATE_HELD either way. In STATE_HELD each update and each call of the grab position
 *   handler place it at the grab matrix (UpdateHeldPosition).
 * - In STATE_HELD a ThrowCommand or CastCommand starts STATE_FLYING: UpdateMotion moves it under an
 *   acceleration (MoveSphereWithCollision), and a hit enters STATE_BURST. Each update in
 *   STATE_BURST creates a HealingBlast of TYPE_LEVEL1 at its position with the picker as owner and
 *   sets FLAG_DONE.
 * - In STATE_WAITING a VacuumCommand hands the model to CreateVacuumBomb and enters STATE_VACUUMED,
 *   where each update sets FLAG_DONE.
 * GadgetPickup::PickupBaseTask's update calls Update and then TestFlags with TEST_DONE, which
 * reports FLAG_DONE, and finishes the task when it is true. Method, member and constant names are
 * inferred, and so are the parameters' pointer, reference and const spellings unless a comment
 * gives the evidence. */
class HealingUnit : public GadgetPickup::PickupBase {
  public:
    /* The values of m_state (names inferred from what each state does). */
    enum State {
        /* Entered by Reset; the next update enters STATE_WAITING. */
        STATE_START = 0,
        STATE_WAITING = 1,
        STATE_PICKED = 2,
        STATE_HELD = 3,
        STATE_FLYING = 4,
        STATE_BURST = 5,
        STATE_VACUUMED = 6
    };

    /* The bits of m_flags (names inferred). Initialize clears them all; nothing else clears
     * one. */
    enum Flag {
        /* Set by a PickupCommand, a ThrowCommand and a CastCommand; while it is set each update
         * starts with UpdateMotion. */
        FLAG_MOVING = 0,
        /* Set by a PickupCommand; while it is set a PickupCommand is ignored. */
        FLAG_PICKED = 1,
        /* Set by every update in STATE_BURST and STATE_VACUUMED. */
        FLAG_DONE = 2,
        /* Set by a ThrowCommand and a CastCommand: UpdateMotion adds the acceleration. */
        FLAG_ACCELERATE = 3,
        /* Set by a ThrowCommand and a CastCommand: UpdateMotion tests the movement. */
        FLAG_SWEEP = 4
    };

    /* Both constructors build the PickupBase with ID_HEALING_UNIT and call SetName with
     * "HealingUnit"; the second also copies owner. */
    HealingUnit();
    HealingUnit(const boost::weak_ptr<CharInfo> &owner);
    /* When the owner still exists (its weak pointer locks), sends it a new UseCommand naming
     * m_charInfo (a request; the command is null when its allocation fails, and it is sent either
     * way), before the members are destroyed. */
    virtual ~HealingUnit();

    /* Copies the position and rotation to the unit's own character info (PickupBase), and when the
     * model pointer is not null places the model at position, turned about the y axis by the
     * rotation's y. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* owner is not used. Clears m_flags and sets SWEEP_FLAG_BOUNCE; builds m_charInfo (a
     * PickupCharInfo with ID_HEALING_UNIT), installs OnCommand as its command unit's handler,
     * creates its target (CreateTarget with the range 30 and Vacuum), calls its SetName with
     * "HealingUnit" and installs OnSetGrabPosition as its grab position handler; loads the model
     * from HEALINGUNIT.BIN and calls its CreateModel(0, 0) and EnableCollisionSetting(0,
     * m_charInfo). None of the pointers is tested for null. */
    virtual void Initialize(SetAdapter *owner);
    /* Runs UpdateMotion first while FLAG_MOVING is set, then advances the model when the model
     * pointer is not null, then the state:
     * - STATE_START: enters STATE_WAITING.
     * - STATE_PICKED: sends the picker, when it still exists, a new ReadyCommand naming m_charInfo
     *   (a request; null when its allocation fails, sent either way), then enters STATE_HELD.
     * - STATE_HELD: UpdateHeldPosition.
     * - STATE_FLYING: SetTransform with m_charInfo's position and rotation.
     * - STATE_BURST: creates a HealingBlast (the picker as owner, m_charInfo's position,
     *   TYPE_LEVEL1), passes the picker to AddScore with SCORE_HEALING_UNIT when it still exists,
     *   and sets FLAG_DONE; it stays in this state.
     * - STATE_VACUUMED: sets FLAG_DONE.
     * Last, in every state, moves m_charInfo's target to 8 above its position
     * (SetTargetPosition). */
    virtual void Update(float dt);
    /* When m_charInfo is not null, copies the owner's position and rotation to it; then enters
     * STATE_START and calls SetTransform with m_charInfo's position and rotation. */
    virtual void Reset(SetAdapter *owner);
    /* When m_charInfo is not null, copies *position and *rotation to it; then enters STATE_START
     * and calls SetTransform with m_charInfo's position and rotation. */
    virtual void Reset(const Vector3 *position, const Angle3 *rotation);
    /* True when TEST_PICKED of flags and FLAG_PICKED are set, or TEST_DONE of flags and
     * FLAG_DONE. */
    virtual bool TestFlags(const BitSet32 &flags);

    /* The descriptor's factory: builds a HealingUnit in a shared pointer, calls its Initialize and
     * Reset with owner and creates a GadgetPickup::SetPickupBaseTask for it under the Gadget root
     * (only when the allocation succeeds; the result is not kept). */
    static void Create(SetAdapter *owner);
    /* Requests HEALINGUNIT.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Hand out a unit without a descriptor: build a HealingUnit in a shared pointer, call its
     * Initialize with null and its Reset with position and rotation, create a
     * GadgetPickup::PickupBaseTask for it under the Gadget root (only when the allocation succeeds)
     * and call SetRadius(radius) on the result without testing it for null. The task keeps radius
     * squared and, only when that is > 0 (a NaN skips it), also finishes when no camera is closer
     * to the unit than radius (GadgetUtility::IsFarFromCameras; behaviour inferred). The BombServer
     * gadget calls the first one, for a unit with an owner, and SpawnContainerContents the second
     * one. */
    static void Create(const Vector3 *position, const Angle3 *rotation, float radius,
                       const boost::weak_ptr<CharInfo> &owner);
    static void Create(const Vector3 *position, const Angle3 *rotation, float radius);

    /* While FLAG_ACCELERATE is set, adds the gravity (m_gravityDirection * m_gravity) to
     * m_charInfo's acceleration. Advances m_charInfo's position and velocity by IntegrateMotion
     * with that acceleration, a drag of 1 and dt. While FLAG_SWEEP is set, moves a sphere of radius
     * 10 from m_previousPosition to the new position (MoveSphereWithCollision); when it hits
     * something, puts m_charInfo where the sphere has come, with the movement that is left divided
     * by dt as its velocity, and enters STATE_BURST. Then stores m_charInfo's position in
     * m_previousPosition and resets its acceleration with Vector3::Clear. */
    void UpdateMotion(float dt);
    /* Moves m_charInfo to the grab matrix's translation, places the model with the grab matrix
     * (without testing the model pointer) and copies m_charInfo's position and rotation to the
     * unit's own character info (PickupBase::SetTransform). */
    void UpdateHeldPosition();
    /* m_charInfo's grab position handler: copies *args.m_matrix to m_grabMatrix and, in STATE_HELD,
     * calls UpdateHeldPosition. */
    void OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args);
    /* m_charInfo's command handler; marks every command as received after handling it.
     * - PickupCommand, in STATE_WAITING with FLAG_PICKED clear: keeps the command's picker, clears
     *   Status::Enabled of m_charInfo's target, calls the model's DisableCollision(0, -1), enters
     *   STATE_PICKED and sets FLAG_PICKED and FLAG_MOVING.
     * - ThrowCommand and CastCommand, in STATE_HELD: set the gravity (see m_gravity), reset
     *   m_charInfo's acceleration with Vector3::Clear and set its velocity to the grab matrix's
     *   rotation applied to (0, 100, -80) for a throw or (0, 100, 0) for a cast; a throw also sets
     *   m_charInfo's rotation from the grab matrix (GetRotZXY) before the velocity. Both enter
     *   STATE_FLYING and set FLAG_ACCELERATE, FLAG_MOVING and FLAG_SWEEP.
     * - VacuumCommand, in STATE_WAITING: calls the model's DisableAllCollisionSettings, passes the
     *   command, the model, 1 and the unit's own position and rotation to CreateVacuumBomb,
     *   releases the model and enters STATE_VACUUMED.
     * Other commands, and these ones in other states, only get the flag bit. */
    void OnCommand(CharCommand &command);

    /* 0x70 */ State m_state;
    /* 0x74 */ boost::shared_ptr<PickupCharInfo> m_charInfo;
    /* 0x7C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x84 */ boost::weak_ptr<CharInfo> m_picker; /* from the PickupCommand */
    /* The gravity after a throw or cast: -320 units per second squared along the command's up
     * direction (names inferred, as in ThrowBomb.cpp). */
    /* 0x8C */ float m_gravity;
    /* 0x90 */ Vector3 m_gravityDirection;
    /* 0x9C */ Vector3 m_previousPosition;
    /* 0xA8 */ Matrix34 m_grabMatrix;             /* the last matrix of the grab position handler */
    /* 0xD8 */ boost::weak_ptr<CharInfo> m_owner; /* from the second constructor */
    /* 0xE0 */ BitSet32 m_flags;                  /* Flag bits */
    /* 0xE4 */ BitSet32 m_sweepFlags;             /* SweepFlag bits */
};
CHECK_SIZEOF_GC(HealingUnit, 0xE8);
CHECK_SIZEOF_PS2(HealingUnit, 0x130);

} // namespace HealingUnit

#endif
