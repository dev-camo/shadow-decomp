#ifndef GAME_GADGET_COMMON_CONTAINER_H
#define GAME_GADGET_COMMON_CONTAINER_H

#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Common/ContainerBehavior.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetPickup.h"
#include "Game/Common/PickupCharInfo.h"
#include "Game/Common/ScoreData.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "Game/Gadget/Common/ContainerSpawn.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class SetAdapter;

namespace Container {

/* The CONTAINER gadget's parameters, in the order of its parameter table ("model", "select",
 * "value"; member names from the table). */
struct ContainerParams {
    /* The values of model, named after the model entries of CONTAINER.BIN: "info_army_wood",
     * "info_bk_wood" and "info_egg_wood". Those of CONTAINERHARD.BIN are "info_army_metal",
     * "info_bk_metal" and "info_egg_metal". */
    enum Model { MODEL_ARMY = 0, MODEL_BK = 1, MODEL_EGG = 2 };

    ContainerParams() : model(MODEL_ARMY), select(SELECT_NONE), value(0) {}

    /* 0x0 */ s32 model;  /* Model */
    /* 0x4 */ s32 select; /* Select: what the container holds */
    /* 0x8 */ s32 value;  /* its meaning depends on select (see Select) */
};
CHECK_SIZEOF(ContainerParams, 0xC);

/* Container::ContainerNormal (class name from RTTI, with GadgetPickup::PickupBase, GadgetCharInfo
 * and CharInfo as its bases): the CONTAINER gadget's container, an object that the player picks up,
 * throws or casts, or breaks with an attack. It keeps a PickupCharInfo of its own (m_charInfo, also
 * named "ContainerNormal") with a target, the model of CONTAINER.BIN and a ContainerBehavior.
 * Behaviour inferred from the code:
 * - The update after Initialize or Reset (STATE_START) creates m_behavior, or resets it when it
 *   exists, and enters STATE_WAITING, where each update passes the position, lowered by 10, through
 *   m_behavior's SetTransform, Update and GetPosition when m_behavior is not null.
 * - In STATE_WAITING with FLAG_PICKED clear a PickupCommand makes it picked up (see OnCommand); the
 *   next update sends the picker a ReadyCommand only when the picker's weak pointer locks, and
 *   enters STATE_HELD either way. In STATE_HELD each update and each call of the grab position
 *   handler place it at the grab matrix (UpdateHeldPosition).
 * - In STATE_HELD a ThrowCommand passes the model and the parameters to CreateThrowContainer,
 *   releases the model and enters STATE_THROWN; a CastCommand starts STATE_FLYING, where
 *   UpdateMotion moves it (MoveSphereWithCollision), and a hit enters STATE_BROKEN.
 * - In STATE_WAITING an attack that is not a jump enters STATE_BROKEN (see OnDamage); the update in
 *   STATE_BROKEN calls SpawnDebris (SpawnContainerDebris, which uses the model's entries only when
 *   the model is not null) and SpawnContents (SpawnContainerContents, which creates nothing for
 *   SELECT_NONE and lowers the position by 10 for SELECT_HEAL_UNIT), then sets FLAG_DONE (see
 *   Update).
 * - In STATE_WAITING a VacuumCommand hands the model to CreateVacuumContainer and enters
 *   STATE_VACUUMED.
 * GadgetPickup::PickupBaseTask's update calls Update and then TestFlags with TEST_DONE, which
 * reports FLAG_DONE, and finishes the task when it is true. Method, member and constant names are
 * inferred, and so are the parameters' pointer, reference and const spellings. */
class ContainerNormal : public GadgetPickup::PickupBase {
  public:
    /* The values of m_state (names inferred from what each state does). */
    enum State {
        /* Entered by Initialize and Reset. */
        STATE_START = 0,
        STATE_WAITING = 1,
        STATE_PICKED = 2,
        STATE_HELD = 3,
        /* Entered by a ThrowCommand; each update sets FLAG_DONE. */
        STATE_THROWN = 4,
        /* Entered by a CastCommand. */
        STATE_FLYING = 5,
        /* Entered by a VacuumCommand; each update sets FLAG_DONE. */
        STATE_VACUUMED = 6,
        /* Entered by OnDamage and by UpdateMotion's sweep test. */
        STATE_BROKEN = 7
    };

    /* The bits of m_flags (names inferred). Initialize clears them all; nothing else clears
     * one. */
    enum Flag {
        /* Set by a PickupCommand and a CastCommand; while it is set each update starts with
         * UpdateMotion. */
        FLAG_MOVING = 0,
        /* Set by a PickupCommand; while it is set a PickupCommand is ignored. */
        FLAG_PICKED = 1,
        /* Set by every update in STATE_THROWN, STATE_VACUUMED and STATE_BROKEN. */
        FLAG_DONE = 2,
        /* Set by a CastCommand: UpdateMotion adds the acceleration. */
        FLAG_ACCELERATE = 3,
        /* Set by a CastCommand: UpdateMotion tests the movement. */
        FLAG_SWEEP = 4
    };

    /* Builds the PickupBase with ID_CONTAINER and calls SetName with "ContainerNormal". */
    ContainerNormal();
    virtual ~ContainerNormal();

    /* Copies the position and rotation to the container's own character info (PickupBase); when
     * the model pointer is not null, places the model at position, turned about the y, x and z axes
     * by the rotation; then, when m_behavior is not null, passes position and rotation to its
     * SetTransform. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Clears m_flags, sets SWEEP_FLAG_BOUNCE and copies the owner's parameters into m_params
     * (SetAdapter::GetParams: only when the owner's parameter block is 0xC bytes); builds
     * m_charInfo (a PickupCharInfo with ID_CONTAINER), installs OnCommand as its command unit's
     * handler, creates its target (CreateTarget with the range 30 and Vacuum), calls its SetName
     * with "ContainerNormal", sets its category to CATEGORY_GADGET and installs OnSetGrabPosition
     * as its grab position handler; then loads the model of m_params.model (LoadModel), enters
     * STATE_START and calls SetTransform with m_charInfo's position and rotation. None of the
     * pointers is tested for null. */
    virtual void Initialize(SetAdapter *owner);
    /* Runs UpdateMotion first while FLAG_MOVING is set (its sweep test can enter STATE_BROKEN,
     * which the state switch below then handles in the same update), then advances the model when
     * the model pointer is not null, then the state:
     * - STATE_START: when m_behavior is null, creates a ContainerBehavior at m_charInfo's position
     *   with the model (none when the allocation fails) and keeps it in m_behavior; otherwise calls
     *   m_behavior's Reset with m_charInfo's position and rotation. Then enters STATE_WAITING.
     * - STATE_WAITING: when m_behavior is not null, lowers m_charInfo's position by 10, passes it
     *   and the rotation to m_behavior's SetTransform, calls its Update, copies its position back
     *   with GetPosition and raises the position by 10; then, whether m_behavior is null or not,
     *   SetTransform with m_charInfo's position and rotation.
     * - STATE_PICKED: sends the picker, when its weak pointer locks, a new ReadyCommand naming
     *   m_charInfo (a request; null when its allocation fails, sent either way), then enters
     *   STATE_HELD.
     * - STATE_HELD: UpdateHeldPosition.
     * - STATE_THROWN and STATE_VACUUMED: set FLAG_DONE.
     * - STATE_FLYING: SetTransform with m_charInfo's position and rotation.
     * - STATE_BROKEN: SpawnDebris and SpawnContents; passes the breaker, when its weak pointer
     *   locks, to AddScore with GetScoreId(); sets FLAG_DONE. It stays in this state.
     * Last, in every state, moves m_charInfo's target to its position (SetTargetPosition). */
    virtual void Update(float dt);
    /* When m_charInfo is not null, copies the owner's position (SetAdapter::GetPosition) and its
     * rotation converted to radians (SetAdapter::GetRotation) to it and raises the position by 10.
     * Copies the owner's parameters into m_params (SetAdapter::GetParams: only when the owner's
     * parameter block is 0xC bytes); when m_params.model then differs from its value before the
     * copy, calls ReleaseModel and loads the model of the new m_params.model. Then calls
     * SetTransform with m_charInfo's position and rotation and enters STATE_START. */
    virtual void Reset(SetAdapter *owner);
    /* True when TEST_PICKED of flags and FLAG_PICKED are set, or TEST_DONE of flags and
     * FLAG_DONE. */
    virtual bool TestFlags(const BitSet32 &flags);

    /* The descriptor's factory: builds a ContainerNormal in a shared pointer, calls its Initialize
     * and Reset with owner and creates a GadgetPickup::SetPickupBaseTask for it under the Gadget
     * root (only when the allocation succeeds; the result is not kept). */
    static void Create(SetAdapter *owner);
    /* Requests CONTAINER.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* What the container is worth (name inferred): passed to AddScore when it breaks, and to
     * CreateThrowContainer and CreateVacuumContainer, which build its thrown and its vacuumed
     * form. */
    ScoreId GetScoreId() const {
        switch (m_params.model) {
        case ContainerParams::MODEL_ARMY:
            return SCORE_CONTAINER_GUN;
        case ContainerParams::MODEL_BK:
            return SCORE_CONTAINER_BK;
        case ContainerParams::MODEL_EGG:
            return SCORE_CONTAINER_EGG;
        default:
            return SCORE_UNKNOWN;
        }
    }

    /* Releases m_behavior and, when the model pointer is not null, calls the model's
     * DisableAllCollisionSettings and DeleteAllModels. */
    void ReleaseModel();
    /* Loads the model from CONTAINER.BIN (CreateGadgetModelInfo) and calls its CreateModel with
     * index and 1 and its EnableCollisionSetting with "col" and m_charInfo; when the attack object
     * of the model's entry 0 locks, switches its attack off (m_attackEnabled), opens it to attacks
     * (m_damageEnabled) and installs OnDamage as its damage callback. */
    void LoadModel(int index);
    /* Passes m_params.select, m_params.value and m_charInfo's position and rotation to
     * SpawnContainerContents. */
    void SpawnContents();
    /* While FLAG_ACCELERATE is set, adds the gravity (m_gravityDirection * m_gravity) to
     * m_charInfo's acceleration. Advances m_charInfo's position and velocity by IntegrateMotion
     * with that acceleration, a drag of 1 and dt. While FLAG_SWEEP is set, moves a sphere of radius
     * 10 from m_previousPosition to the new position (MoveSphereWithCollision); when it hits
     * something, puts m_charInfo where the sphere has come, with the movement that is left divided
     * by dt as its velocity, and enters STATE_BROKEN. Then stores m_charInfo's position in
     * m_previousPosition and resets its acceleration with Vector3::Clear. */
    void UpdateMotion(float dt);
    /* The damage callback of the model. In STATE_WAITING, an attack that is not a jump and whose
     * attack object still exists makes its owner the breaker, enters STATE_BROKEN and gets
     * ATTACK_RESULT_DESTROYED. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Passes a copy of the model pointer, m_params.model and m_charInfo's position and rotation to
     * SpawnContainerDebris. */
    void SpawnDebris();
    /* Moves m_charInfo to the grab matrix's translation, copies its position and rotation to the
     * container's own character info (PickupBase::SetTransform) and places the model (without
     * testing the model pointer) with a copy of the grab matrix moved by (0, 10, 0) along its own
     * axes (Matrix34::Translate). */
    void UpdateHeldPosition();
    /* m_charInfo's grab position handler: copies *args.m_matrix to m_grabMatrix and, in STATE_HELD,
     * calls UpdateHeldPosition. */
    void OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args);
    /* m_charInfo's command handler; marks every command as received after handling it.
     * - PickupCommand, in STATE_WAITING with FLAG_PICKED clear: sets the gravity (see m_gravity)
     *   and the four values that begin with m_pick, keeps the command's picker, clears
     *   Status::Enabled of m_charInfo's target, calls the model's DisableCollision(0, -1) and
     *   releases m_behavior; enters STATE_PICKED and sets FLAG_PICKED and FLAG_MOVING.
     * - ThrowCommand, in STATE_HELD: keeps the command's thrower as the breaker, sets the gravity,
     *   resets m_charInfo's acceleration with Vector3::Clear, raises its position by 10 units and
     *   sets its velocity to the grab matrix's rotation applied to (0, 100, -150); calls the
     *   model's DisableAllCollisionSettings, takes the grab matrix's angles (GetRotZXY) and passes
     *   the thrower, the model, the parameters, m_charInfo's position, the angles, m_charInfo's
     *   velocity, the vector of the gravity and GetScoreId() to CreateThrowContainer; then releases
     *   the model and enters STATE_THROWN.
     * - CastCommand, in STATE_HELD: sets the gravity, resets m_charInfo's acceleration, raises its
     *   position by 10 units and sets its velocity to the grab matrix's rotation applied to
     *   (0, 100, 0); enters STATE_FLYING and sets FLAG_ACCELERATE, FLAG_MOVING and FLAG_SWEEP.
     * - VacuumCommand, in STATE_WAITING: calls the model's DisableAllCollisionSettings, passes the
     *   command, the model, the parameters, the container's own position and rotation and
     *   GetScoreId() to CreateVacuumContainer, releases the model and enters STATE_VACUUMED.
     * - SetTransparentCommand, in any state: when its alpha is < 1, passes it to the model's
     *   SetOpacity, otherwise (also for a NaN) calls its ResetOpacity; either only when the model
     *   pointer is not null.
     * Other commands, and these ones in other states, only get the flag bit. */
    void OnCommand(CharCommand &command);

    /* 0x70 */ boost::shared_ptr<PickupCharInfo> m_charInfo;
    /* 0x78 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x80 */ boost::shared_ptr<ContainerBehavior> m_behavior;
    /* 0x88 */ s32 m_modelIndex; /* the m_params.model last passed to LoadModel */
    /* 0x8C */ ContainerParams m_params;
    /* 0x98 */ boost::weak_ptr<CharInfo> m_breaker; /* from OnDamage or a ThrowCommand */
    /* 0xA0 */ boost::weak_ptr<CharInfo> m_picker;  /* from the PickupCommand */
    /* The gravity after a pickup, throw or cast: -320 units per second squared along the command's
     * up direction (names inferred, as in ThrowBomb.cpp). */
    /* 0xA8 */ float m_gravity;
    /* 0xAC */ Vector3 m_gravityDirection;
    /* 0xB8 */ Vector3 m_previousPosition;
    /* The container's way to the player when it is picked up, from its own position to the point 10
     * units above the command's, with m_pickTime and m_pickDuration. A PickupCommand sets the four,
     * and nothing here reads them; a ThrowBomb stores the same ones and flies along a parabola with
     * them (names inferred from it). */
    /* 0xC4 */ Vector3 m_pickStart;
    /* 0xD0 */ Vector3 m_pickTarget;
    /* 0xDC */ Matrix34 m_grabMatrix;  /* the last matrix of the grab position handler */
    /* 0x10C */ float m_pickTime;      /* begins at 0 */
    /* 0x110 */ float m_pickDuration;  /* the command's */
    /* 0x114 */ BitSet32 m_flags;      /* Flag bits */
    /* 0x118 */ BitSet32 m_sweepFlags; /* SweepFlag bits */
    /* 0x11C */ State m_state;
};
CHECK_SIZEOF_GC(ContainerNormal, 0x120);
CHECK_SIZEOF_PS2(ContainerNormal, 0x180);

} // namespace Container

#endif
