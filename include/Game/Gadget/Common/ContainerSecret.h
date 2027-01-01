#ifndef GAME_GADGET_COMMON_CONTAINERSECRET_H
#define GAME_GADGET_COMMON_CONTAINERSECRET_H

#include "Game/Gadget/GadgetPickup.h"
#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Common/ContainerBehavior.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/PickupCharInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Weapon/WeaponKind.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Target;
class SetAdapter;

namespace Container {

/* Container::ContainerSecret (class name from RTTI, with GadgetPickup::PickupBase, GadgetCharInfo
 * and CharInfo as its bases): the SECRET CONTAINER gadget's container. It works like the CONTAINER
 * gadget's Container::ContainerNormal (see Container.h), whose states, flags and commands it
 * shares, with these differences (behaviour inferred from the code):
 * - Its model comes from the file CONTAINERSECRET.BIN and Initialize loads it once; it has no model
 *   parameter, so Reset never reloads the model.
 * - Its one parameter is "weapon" (m_weapon). It passes MODEL_INDEX where ContainerNormal passes
 *   its "model" parameter (CreateThrowContainer, CreateVacuumContainer and SpawnContainerDebris),
 *   SELECT_SECRET (see ContainerSpawn.h) and m_weapon where ContainerNormal passes its
 *   "select" and "value" parameters (CreateThrowContainer, CreateVacuumContainer and
 *   SpawnContainerContents), and SCORE_CONTAINER_WEAPON_SPECIAL where ContainerNormal passes
 *   GetScoreId() (CreateThrowContainer, CreateVacuumContainer and AddScore).
 * - A PickupCommand only keeps the picker; it does not record the command's other values.
 * - A ThrowCommand does not call the model's DisableAllCollisionSettings before it hands the model
 *   to CreateThrowContainer; the update in STATE_BROKEN calls it before SpawnDebris.
 * The methods that Container.h describes for ContainerNormal do the same here unless their comments
 * below say otherwise. Method, member and constant names are inferred, and so are the parameters'
 * pointer, reference and const spellings. */
class ContainerSecret : public GadgetPickup::PickupBase {
  public:
    /* The values of m_state (names inferred from what each state does; the same values as
     * ContainerNormal's). */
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

    /* The bits of m_flags (names inferred; the same bits as ContainerNormal's). Initialize clears
     * them all; nothing else clears one. */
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

    /* What the container passes where ContainerNormal passes its "model" parameter (name inferred
     * from that parameter; it is not a recovered label). */
    enum { MODEL_INDEX = 0 };

    /* Builds the PickupBase with ID_CONTAINER, zeroes m_weapon and calls SetName with
     * "ContainerSecret". */
    ContainerSecret();
    virtual ~ContainerSecret();

    /* As ContainerNormal::SetTransform. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Clears m_flags and sets SWEEP_FLAG_BOUNCE; builds m_charInfo (a PickupCharInfo with
     * ID_CONTAINER), installs OnCommand as its command unit's handler, creates its target
     * (CreateTarget with the range 30 and Vacuum), calls its SetName with "ContainerSecret", sets
     * its category to CATEGORY_GADGET and installs OnSetGrabPosition as its grab position handler.
     * Then it loads the model from CONTAINERSECRET.BIN (CreateGadgetModelInfo with
     * RESOURCE_COMMON_GADGET), calls its CreateModel with MODEL_INDEX and 1 and its
     * EnableCollisionSetting with 0 and m_charInfo and, when the attack object of the model's part
     * 0 locks, switches its attack off (m_attackEnabled), opens it to attacks (m_damageEnabled) and
     * installs OnDamage as its damage callback. Last it enters STATE_START and calls SetTransform
     * with m_charInfo's position and rotation. It does not use owner, and it does not test the
     * model or m_charInfo for null. */
    virtual void Initialize(SetAdapter *owner);
    /* As ContainerNormal::Update, except STATE_BROKEN: it calls the model's
     * DisableAllCollisionSettings (without testing the model pointer) and SpawnDebris, passes
     * SELECT_SECRET, m_weapon and m_charInfo's position and rotation to SpawnContainerContents and
     * the breaker, when its weak pointer locks, to AddScore with SCORE_CONTAINER_WEAPON_SPECIAL,
     * then sets FLAG_DONE. It stays in this state. */
    virtual void Update(float dt);
    /* When m_charInfo is not null, copies the owner's position (SetAdapter::GetPosition) and its
     * rotation converted to radians (SetAdapter::GetRotation) to it, copies the owner's parameter
     * into m_weapon (SetAdapter::GetParams: only when the owner's parameter block is 4 bytes) and
     * raises the position by
     * 10. Then calls SetTransform with m_charInfo's position and rotation, without testing
     * m_charInfo, and enters STATE_START. */
    virtual void Reset(SetAdapter *owner);
    /* True when TEST_PICKED of flags and FLAG_PICKED are set, or TEST_DONE of flags and
     * FLAG_DONE. */
    virtual bool TestFlags(const BitSet32 &flags);

    /* The descriptor's factory: builds a ContainerSecret in a shared pointer, calls its Initialize
     * and Reset with owner and creates a GadgetPickup::SetPickupBaseTask for it under the Gadget
     * root (only when the allocation succeeds; the result is not kept). */
    static void Create(SetAdapter *owner);
    /* Requests CONTAINERSECRET.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* As ContainerNormal::UpdateMotion. */
    void UpdateMotion(float dt);
    /* The model's damage callback; as ContainerNormal::OnDamage. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Passes a copy of the model pointer, MODEL_INDEX and m_charInfo's position and rotation to
     * SpawnContainerDebris. */
    void SpawnDebris();
    /* As ContainerNormal::UpdateHeldPosition. */
    void UpdateHeldPosition();
    /* m_charInfo's grab position handler; as ContainerNormal::OnSetGrabPosition. */
    void OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args);
    /* m_charInfo's command handler; marks every command as received after handling it. The
     * CastCommand and SetTransparentCommand cases are ContainerNormal's. The others:
     * - PickupCommand, in STATE_WAITING with FLAG_PICKED clear: keeps the command's picker, clears
     *   Status::Enabled of m_charInfo's target, calls the model's DisableCollision(0, -1) and
     *   releases m_behavior; enters STATE_PICKED and sets FLAG_MOVING and FLAG_PICKED.
     * - ThrowCommand, in STATE_HELD: keeps the command's thrower as the breaker, sets the gravity
     *   (see m_gravity), resets m_charInfo's acceleration with Vector3::Clear, raises its position
     *   by 10 units and sets its velocity to the grab matrix's rotation applied to (0, 100, -150);
     *   takes the grab matrix's angles (GetRotZXY) and passes the thrower, the model, MODEL_INDEX,
     *   SELECT_SECRET, m_weapon, 0, 1, m_charInfo's position, the angles, m_charInfo's velocity,
     *   the vector of the gravity, 600 units and SCORE_CONTAINER_WEAPON_SPECIAL to
     *   CreateThrowContainer; then releases the model and enters STATE_THROWN.
     * - VacuumCommand, in STATE_WAITING: calls the model's DisableAllCollisionSettings, passes the
     *   command, the model, MODEL_INDEX, SELECT_SECRET, m_weapon, the container's own position and
     *   rotation and SCORE_CONTAINER_WEAPON_SPECIAL to CreateVacuumContainer, releases the model
     *   and enters STATE_VACUUMED.
     * Other commands, and these ones in other states, only get the flag bit. */
    void OnCommand(CharCommand &command);

    /* 0x70 */ boost::shared_ptr<PickupCharInfo> m_charInfo;
    /* 0x78 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x80 */ boost::shared_ptr<ContainerBehavior> m_behavior;
    /* Only the constructor and the destructor touch it; nothing in this file assigns it. */
    /* 0x88 */ boost::shared_ptr<Target> field_0x88;
    /* 0x90 */ State m_state;
    /* The gadget's one parameter, "weapon" (name from its parameter table): a weapon kind, which
     * the label callback names with Weapon::GetName when the kind is available. */
    /* 0x94 */ Weapon::Kind::Id m_weapon;
    /* 0x98 */ boost::weak_ptr<CharInfo> m_picker;  /* from the PickupCommand */
    /* 0xA0 */ boost::weak_ptr<CharInfo> m_breaker; /* from OnDamage or a ThrowCommand */
    /* The gravity after a throw or cast: -320 units per second squared along the command's up
     * direction (names inferred, as in ThrowBomb.cpp). */
    /* 0xA8 */ float m_gravity;
    /* 0xAC */ Vector3 m_gravityDirection;
    /* 0xB8 */ Vector3 m_previousPosition;
    /* 0xC4 */ Matrix34 m_grabMatrix; /* the last matrix of the grab position handler */
    /* 0xF4 */ BitSet32 m_flags;      /* Flag bits */
    /* 0xF8 */ BitSet32 m_sweepFlags; /* SweepFlag bits */
};
CHECK_SIZEOF_GC(ContainerSecret, 0xFC);
CHECK_SIZEOF_PS2(ContainerSecret, 0x150);

} // namespace Container

#endif
