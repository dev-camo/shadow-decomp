#ifndef GAME_GADGET_COMMON_BOMB_H
#define GAME_GADGET_COMMON_BOMB_H

#include "Game/Gadget/GadgetPickup.h"
#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Common/ContainerBehavior.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/PickupCharInfo.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class SetAdapter;

namespace Bomb {

/* Bomb::BombBlast (class name from RTTI, with Task as its only base): the blast of a bomb, a
 * collision sphere at a fixed position. Its first update requests SE_CN08_BOMB (AudioManager::Play
 * plays nothing when its sound setup returns null); after 0.13 seconds, when m_charCollision is not
 * null, it asks for an attack object for the sphere (CreateAttack gives one only for a collision
 * object that passes its dynamic cast) and grows its radius from 5 to 50 over the next 0.87
 * seconds, then finishes. Method and member names are inferred, and so are the parameters' pointer
 * and const spellings. */
class BombBlast : public Task {
  public:
    /* The values of m_state (names inferred). */
    enum State { STATE_START = 0, STATE_WAITING = 1, STATE_GROWING = 2, STATE_FINISHED = 3 };

    /* Builds the Task under parent, sets the task name to s_name and copies *position to
     * m_position. Creates the collision sphere there (CreateSphere with 0x40000,
     * CULLING_GROUP_EXPLOSION, 0, an empty owner, g_zeroVector and 1) and wraps it in
     * m_charCollision, starts COMMON_EFFECT_BOMB at the position with the direction (0, 1, 0)
     * without keeping it, and enters STATE_START with the timer and the radius at 0. */
    BombBlast(Task *parent, const Vector3 *position);
    virtual ~BombBlast();
    /* First the state:
     * - STATE_START: sets the timer to 0 and the radius to 5, requests SE_CN08_BOMB at m_position
     *   from AudioManager::Play (which plays nothing when its sound setup returns null) and enters
     *   STATE_WAITING.
     * - STATE_WAITING: adds dt to the timer; once it is >= 0.13 (a NaN timer never is), enters
     *   STATE_GROWING with the timer at 0 and, when m_charCollision is not null, creates the
     *   collision object's attack object (CreateAttack) and, when that locks, enables its attack,
     *   an explosion with the strength 3 and the damage 4, and installs OnHitBefore as the callback
     *   before a hit; then, still only when m_charCollision is not null, passes the radius to the
     *   collision object's SetSize.
     * - STATE_GROWING: adds dt to the timer and, once it is >= 0.87, sets it to 0.87 and enters
     *   STATE_FINISHED; sets the radius to (50 - 5) / 0.87 * timer + 5, limited to 50 once it is >=
     *   50, and passes it to the collision object's SetSize when m_charCollision is not null.
     * - STATE_FINISHED: finishes the task.
     * Then, in every state, updates m_charCollision when it is not null. */
    virtual void Update(float dt);

    /* Creates a BombBlast at position under the Gadget root (only when the allocation succeeds).
     * The bomb and ThrowVacuumBomb::Bomb::OnHit are the callers. */
    static void Create(const Vector3 *position);

    /* The attack object's callback; it does nothing. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x28 */ Vector3 m_position;
    /* 0x34 */ boost::shared_ptr<GadgetCharCollision> m_charCollision; /* of the collision sphere */
    /* 0x3C */ float m_radius;
    /* 0x40 */ float m_timer;
    /* 0x44 */ State m_state;
};
CHECK_SIZEOF_GC(BombBlast, 0x48);
CHECK_SIZEOF_PS2(BombBlast, 0x60);

/* Bomb::Bomb (class name from RTTI, with GadgetPickup::PickupBase, GadgetCharInfo and CharInfo as
 * its bases): the BOMB gadget's bomb, an object that the player picks up, throws or casts, and that
 * bursts by requesting a BombBlast (built only when its allocation succeeds). It keeps a
 * PickupCharInfo of its own (m_charInfo, also named "Bomb") with a target, the model of BOMB.BIN
 * and a ContainerBehavior. Behaviour inferred from the code:
 * - The update after Initialize or Reset (STATE_START) creates m_behavior, or resets it when it
 *   exists, and enters STATE_WAITING, where each update passes the position, lowered by 10, through
 *   m_behavior's SetTransform, Update and GetPosition when m_behavior is not null, and enters
 *   STATE_BURST when m_comId is > 0 and its switch is on (SwitchManager).
 * - In STATE_WAITING with FLAG_PICKED clear a PickupCommand makes it picked up (see OnCommand); the
 *   next update sends the picker a ReadyCommand only when the picker's weak pointer locks, and
 *   enters STATE_HELD either way. In STATE_HELD each update and each call of the grab position
 *   handler place it at the grab matrix (UpdateHeldPosition).
 * - In STATE_HELD a ThrowCommand or CastCommand starts STATE_FLYING: UpdateMotion moves it under an
 *   acceleration (MoveSphereWithCollision), and a hit enters STATE_BURST.
 * - In STATE_WAITING an attack that is not a jump enters STATE_BURST (see OnDamage).
 * - Each update in STATE_BURST creates a BombBlast at its position (only when the allocation
 *   succeeds), passes the breaker to AddScore with SCORE_BOMB when the breaker's weak pointer
 *   locks, and sets FLAG_DONE.
 * - In STATE_WAITING a VacuumCommand hands the model to CreateVacuumBomb and enters STATE_VACUUMED,
 *   where each update does the same as STATE_BURST without the BombBlast.
 * GadgetPickup::PickupBaseTask's update calls Update and then TestFlags with TEST_DONE, which
 * reports FLAG_DONE, and finishes the task when it is true. Method, member and constant names are
 * inferred, and so are the parameters' pointer, reference and const spellings. */
class Bomb : public GadgetPickup::PickupBase {
  public:
    /* The values of m_state (names inferred from what each state does). */
    enum State {
        /* Entered by Initialize and Reset. */
        STATE_START = 0,
        STATE_WAITING = 1,
        STATE_PICKED = 2,
        STATE_HELD = 3,
        /* Entered by a ThrowCommand or a CastCommand. */
        STATE_FLYING = 4,
        /* Entered by OnDamage, by UpdateMotion's sweep test and by Update in STATE_WAITING. */
        STATE_BURST = 5,
        /* Entered by a VacuumCommand. */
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

    /* Both constructors build the PickupBase with ID_BOMB and call SetName with "Bomb"; the second
     * also copies owner. */
    Bomb();
    Bomb(const boost::weak_ptr<CharInfo> &owner);
    /* When the owner still exists (its weak pointer locks), sends it a new UseCommand naming
     * m_charInfo (a request; the command is null when its allocation fails, and it is sent either
     * way), before the members are destroyed. */
    virtual ~Bomb();

    /* Copies the position and rotation to the bomb's own character info (PickupBase); then, when
     * the model pointer is not null, places the model at position, turned about the y, x and z
     * axes by the rotation. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* owner is not used. Clears m_flags and sets SWEEP_FLAG_BOUNCE; builds m_charInfo (a
     * PickupCharInfo with ID_BOMB), installs OnCommand as its command unit's handler, creates its
     * target (CreateTarget with the range 30, Vacuum and Weapon), calls its SetName with "Bomb",
     * sets its category to CATEGORY_GADGET and installs OnSetGrabPosition as its grab position
     * handler; loads the model from BOMB.BIN and calls its CreateModel(0, 0) and its
     * EnableCollisionSetting with "col" and m_charInfo; when the attack object of the model's entry
     * 0 locks, switches its attack off (m_attackEnabled), opens it to attacks (m_damageEnabled) and
     * installs OnDamage as its damage callback. Then enters STATE_START, clears m_comId and calls
     * SetTransform with m_charInfo's position and rotation. The attack object is used only when its
     * weak pointer locks; none of the other pointers is tested for null. */
    virtual void Initialize(SetAdapter *owner);
    /* Runs UpdateMotion first while FLAG_MOVING is set (its sweep test can enter STATE_BURST, which
     * the state switch below then handles in the same update), then advances the model when the
     * model pointer is not null, then the state:
     * - STATE_START: when m_behavior is null, creates a ContainerBehavior at m_charInfo's position
     *   with the model (none when the allocation fails) and keeps it in m_behavior; otherwise calls
     *   m_behavior's Reset with m_charInfo's position and rotation. Then enters STATE_WAITING.
     * - STATE_WAITING: when m_behavior is not null, lowers m_charInfo's position by 10, passes it
     *   and the rotation to m_behavior's SetTransform, calls its Update, copies its position back
     *   with GetPosition and raises the position by 10. Then, when m_comId is > 0 and its switch is
     *   on, enters STATE_BURST (handled from the next update on). Last, in either case,
     *   SetTransform with m_charInfo's position and rotation.
     * - STATE_PICKED: sends the picker, when its weak pointer locks, a new ReadyCommand naming
     *   m_charInfo (a request; null when its allocation fails, sent either way), then enters
     *   STATE_HELD.
     * - STATE_HELD: UpdateHeldPosition.
     * - STATE_FLYING: SetTransform with m_charInfo's position and rotation.
     * - STATE_BURST: creates a BombBlast at m_charInfo's position (only when the allocation
     *   succeeds), passes the breaker, when its weak pointer locks, to AddScore with SCORE_BOMB and
     *   sets FLAG_DONE. It keeps this state, but FLAG_DONE finishes the task after this update.
     * - STATE_VACUUMED: the same without the BombBlast.
     * Last, in every state, moves m_charInfo's target to its position (SetTargetPosition). */
    virtual void Update(float dt);
    /* When m_charInfo is not null, copies the owner's position (SetAdapter::GetPosition) and its
     * rotation converted to radians (SetAdapter::GetRotation) to it, the owner's com id to m_comId
     * (SetAdapter::GetComId) and raises m_charInfo's position by 10. Then enters STATE_START and
     * calls SetTransform with m_charInfo's position and rotation. */
    virtual void Reset(SetAdapter *owner);
    /* When m_charInfo is not null, copies *position and *rotation to it and raises its position by
     * 10. Then enters STATE_START, clears m_comId and calls SetTransform with m_charInfo's position
     * and rotation. */
    virtual void Reset(const Vector3 *position, const Angle3 *rotation);
    /* True when TEST_PICKED of flags and FLAG_PICKED are set, or TEST_DONE of flags and
     * FLAG_DONE. */
    virtual bool TestFlags(const BitSet32 &flags);

    /* The descriptor's factory: builds a Bomb in a shared pointer, calls its Initialize and Reset
     * with owner and creates a GadgetPickup::SetPickupBaseTask for it under the Gadget root (only
     * when the allocation succeeds; the result is not kept). */
    static void Create(SetAdapter *owner);
    /* Requests BOMB.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Hands out a bomb without a descriptor: builds a Bomb with owner in a shared pointer, calls
     * its Initialize with null and its Reset with position and rotation, creates a
     * GadgetPickup::PickupBaseTask for it under the Gadget root (only when the allocation succeeds)
     * and calls SetRadius(radius) on the result without testing it for null. The task keeps radius
     * squared and, only when that is > 0 (a NaN skips it), also finishes when no camera is closer
     * to the bomb than radius (GadgetUtility::IsFarFromCameras; behaviour inferred). The BombServer
     * gadget is the only caller. */
    static void Create(const Vector3 *position, const Angle3 *rotation, float radius,
                       const boost::weak_ptr<CharInfo> &owner);

    /* While FLAG_ACCELERATE is set, adds the gravity (m_gravityDirection * m_gravity) to
     * m_charInfo's acceleration. Advances m_charInfo's position and velocity by IntegrateMotion
     * with that acceleration, a drag of 1 and dt. While FLAG_SWEEP is set, moves a sphere of radius
     * 10 from m_previousPosition to the new position (MoveSphereWithCollision); when it hits
     * something, puts m_charInfo where the sphere has come, with the movement that is left divided
     * by dt as its velocity, and enters STATE_BURST. Then stores m_charInfo's position in
     * m_previousPosition and resets its acceleration with Vector3::Clear. */
    void UpdateMotion(float dt);
    /* The damage callback of the model. In STATE_WAITING, an attack that is not a jump and whose
     * attack object still exists makes its owner the breaker, enters STATE_BURST and gets
     * ATTACK_RESULT_DESTROYED. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Moves m_charInfo to the grab matrix's translation, copies its position and rotation to the
     * bomb's own character info (PickupBase::SetTransform) and places the model (without testing
     * the model pointer) with a copy of the grab matrix moved by (0, 10, 0) along its own axes
     * (Matrix34::Translate). */
    void UpdateHeldPosition();
    /* m_charInfo's grab position handler: copies *args.m_matrix to m_grabMatrix and, in STATE_HELD,
     * calls UpdateHeldPosition. */
    void OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args);
    /* m_charInfo's command handler; marks every command as received after handling it.
     * - PickupCommand, in STATE_WAITING with FLAG_PICKED clear: keeps the command's picker, clears
     *   Status::Enabled of m_charInfo's target, calls the model's DisableCollision(0, -1) and
     *   releases m_behavior; enters STATE_PICKED and sets FLAG_PICKED and FLAG_MOVING.
     * - ThrowCommand and CastCommand, in STATE_HELD: set the gravity (see m_gravity), reset
     *   m_charInfo's acceleration with Vector3::Clear, raise its position by 10 units and set its
     *   velocity to the grab matrix's rotation applied to (0, 100, -150) for a throw or (0, 100, 0)
     *   for a cast; a throw first keeps the command's thrower as the breaker, and sets m_charInfo's
     *   rotation from the grab matrix (GetRotZXY) before the velocity. Both enter STATE_FLYING and
     *   set FLAG_ACCELERATE, FLAG_MOVING and FLAG_SWEEP.
     * - VacuumCommand, in STATE_WAITING: calls the model's DisableAllCollisionSettings, passes the
     *   command, the model, 0 and the bomb's own position and rotation to CreateVacuumBomb,
     *   releases the model and enters STATE_VACUUMED.
     * Other commands, and these ones in other states, only get the flag bit. */
    void OnCommand(CharCommand &command);

    /* 0x70 */ boost::shared_ptr<PickupCharInfo> m_charInfo;
    /* 0x78 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x80 */ boost::shared_ptr<ContainerBehavior> m_behavior;
    /* 0x88 */ State m_state;
    /* 0x8C */ s32 m_comId;                         /* the owner's com id (SetAdapter::GetComId) */
    /* 0x90 */ boost::weak_ptr<CharInfo> m_picker;  /* from the PickupCommand */
    /* 0x98 */ boost::weak_ptr<CharInfo> m_breaker; /* from OnDamage or a ThrowCommand */
    /* The gravity after a throw or cast: -320 units per second squared along the command's up
     * direction (names inferred, as in ThrowBomb.cpp). */
    /* 0xA0 */ float m_gravity;
    /* 0xA4 */ Vector3 m_gravityDirection;
    /* 0xB0 */ Vector3 m_previousPosition;
    /* 0xBC */ Matrix34 m_grabMatrix;             /* the last matrix of the grab position handler */
    /* 0xEC */ boost::weak_ptr<CharInfo> m_owner; /* from the second constructor */
    /* 0xF4 */ BitSet32 m_flags;                  /* Flag bits */
    /* 0xF8 */ BitSet32 m_sweepFlags;             /* SweepFlag bits */
};
CHECK_SIZEOF_GC(Bomb, 0xFC);
CHECK_SIZEOF_PS2(Bomb, 0x150);

} // namespace Bomb

#endif
