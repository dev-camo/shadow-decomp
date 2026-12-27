#ifndef GAME_CONTAINERWEAPON_H
#define GAME_CONTAINERWEAPON_H

#include "Game/CharCommand.h"
#include "Game/CharaColliAttack.h"
#include "Game/ContainerBehavior.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetPickup.h"
#include "Game/PickupCharInfo.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/WeaponKind.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Target;
class SetAdapter;

namespace Container {

/* The WEAPON_CONTAINER gadget's parameters, in the order of its parameter table ("kind",
 * "weapon"; member names from the table). */
struct ContainerWeaponParams {
    ContainerWeaponParams() : kind(0), weapon(Weapon::Kind::None) {}

    /* The model's index, used where ContainerNormal uses its "model" parameter; the table entry's
     * field_0x10, an integer limit by inference (see Game/GadgetTypeInfo.h), is 2. */
    /* 0x0 */ s32 kind;
    /* A weapon kind, which the table's label callback names with fn_8005BEEC when fn_8005BF14
     * accepts it; the table entry's field_0x10 is 0x47. */
    /* 0x4 */ Weapon::Kind::Id weapon;
};
CHECK_SIZEOF(ContainerWeaponParams, 0x8);

/* Container::ContainerWeapon (class name from RTTI, with GadgetPickup::PickupBase, GadgetCharInfo
 * and CharInfo as its bases): the WEAPON_CONTAINER gadget's container. It works like the CONTAINER
 * gadget's Container::ContainerNormal (see Game/Container.h), whose states, flags and commands it
 * shares, with these differences (behaviour inferred from the code):
 * - Its model comes from the resource 0xCE, and its model index is its "kind" parameter.
 * - Where ContainerNormal passes its "select" and "value" parameters (fn_8027B338, fn_80254384 and
 *   fn_8033E828) it passes SELECT_WEAPON and its "weapon" parameter, and where ContainerNormal
 *   passes GetScoreId() (fn_8027B338, fn_80254384 and AddScore) it passes SCORE_CONTAINER_WEAPON.
 * - Initialize does not copy the owner's parameters; only ResetFromOwner does.
 * - Of a PickupCommand's data it keeps only the picker; it does not record the command's vectors
 *   and float.
 * - A ThrowCommand does not call the model's DisableAllCollisionSettings before it hands the model
 *   to fn_8027B338.
 * - ReleaseModel calls the model's DisableAllCollisionSettings and DeleteAllModels without testing
 *   the model pointer.
 * The methods that Container.h describes for ContainerNormal do the same here unless their comments
 * below say otherwise. Method, member and constant names are inferred, and so are the parameters'
 * pointer, reference and const spellings. */
class ContainerWeapon : public GadgetPickup::PickupBase {
  public:
    /* The values of m_state (names inferred from what each state does; the same values as
     * ContainerNormal's). */
    enum State {
        /* Entered by Initialize and ResetFromOwner. */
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

    /* What the container passes where ContainerNormal passes its "select" parameter (name inferred
     * from that parameter; it is not a recovered label). */
    enum {
        /* The value of ContainerNormal's "select" label "Weapon"; for it fn_8033E828 passes the
         * position, the rotation, the vector (0, 1, 0), the value and -1 to SpawnScatteringWeapon
         * (see Game/fn_8033E644.h). */
        SELECT_WEAPON = 2
    };

    /* Builds the PickupBase with ID_CONTAINER, zeroes m_params and calls SetName with
     * "ContainerWeapon". */
    ContainerWeapon();
    virtual ~ContainerWeapon();

    /* As ContainerNormal::SetTransform. */
    virtual void SetTransform(const Vector3 *position, const UnkRotation3 *rotation);
    /* As ContainerNormal::Initialize, with "ContainerWeapon" as m_charInfo's name, except that it
     * does not call SetAdapter::GetParams, so it loads the model of m_params.kind as it stands (0
     * when Create calls it, right after the constructor). It does not use owner. */
    virtual void Initialize(SetAdapter *owner);
    /* As ContainerNormal::Update, except STATE_BROKEN: it calls SpawnDebris, passes SELECT_WEAPON,
     * m_params.weapon and m_charInfo's position and rotation to fn_8033E828 and the breaker, when
     * its weak pointer locks, to AddScore with SCORE_CONTAINER_WEAPON, then sets FLAG_DONE. It
     * stays in this state. */
    virtual void Update(float dt);
    /* As ContainerNormal::ResetFromOwner, with m_params (copied by SetAdapter::GetParams only when
     * the owner's parameter block is 8 bytes) in place of ContainerNormal's parameters: the model
     * is reloaded when m_params.kind changes. */
    virtual void ResetFromOwner(SetAdapter *owner);
    /* True when bit 0 of flags and FLAG_PICKED are set, or bit 1 of flags and FLAG_DONE. */
    virtual bool TestFlags(const UnkBitFlags_80014E04 &flags);

    /* The descriptor's factory: builds a ContainerWeapon in a shared pointer, calls its Initialize
     * and ResetFromOwner with owner and creates a GadgetPickup::SetPickupBaseTask for it under
     * task root 11 (only when the allocation succeeds; the result is not kept). */
    static void Create(SetAdapter *owner);

    /* Releases m_behavior and calls the model's DisableAllCollisionSettings and DeleteAllModels,
     * without testing the model pointer. */
    void ReleaseModel();
    /* As ContainerNormal::LoadModel, with the resource 0xCE. */
    void LoadModel(int index);
    /* As ContainerNormal::UpdateMotion. */
    void UpdateMotion(float dt);
    /* The model's damage callback; as ContainerNormal::OnDamage. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Passes a copy of the model pointer, m_params.kind and m_charInfo's position and rotation to
     * fn_8033E644. */
    void SpawnDebris();
    /* As ContainerNormal::UpdateHeldPosition. */
    void UpdateHeldPosition();
    /* m_charInfo's grab position handler; as ContainerNormal::OnSetGrabPosition. */
    void OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args);
    /* m_charInfo's command handler; marks every command as received after handling it. The
     * CastCommand (0x12) and SetTransparentCommand (0x17) cases are ContainerNormal's. The others:
     * - PickupCommand (0x11), in STATE_WAITING with FLAG_PICKED clear: keeps the command's picker,
     *   clears bit 0 of m_charInfo's target flags, calls the model's DisableCollision(0, -1) and
     *   releases m_behavior; enters STATE_PICKED and sets FLAG_MOVING and FLAG_PICKED.
     * - ThrowCommand (0x13), in STATE_HELD: as ContainerNormal's, but without the call of the
     *   model's DisableAllCollisionSettings, and with m_params.kind, SELECT_WEAPON, m_params.weapon
     *   and SCORE_CONTAINER_WEAPON for fn_8027B338.
     * - VacuumCommand (0x14), in STATE_WAITING: calls the model's DisableAllCollisionSettings,
     *   passes the command, the model, m_params.kind, SELECT_WEAPON, m_params.weapon, the
     *   container's own position and rotation and SCORE_CONTAINER_WEAPON to fn_80254384, releases
     *   the model and enters STATE_VACUUMED.
     * Other commands, and these ones in other states, only get the flag bit. */
    void OnCommand(CharCommand &command);

    /* 0x70 */ boost::shared_ptr<PickupCharInfo> m_charInfo;
    /* 0x78 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x80 */ boost::shared_ptr<ContainerBehavior> m_behavior;
    /* Only the constructor and the destructor touch it; nothing in this file assigns it. */
    /* 0x88 */ boost::shared_ptr<Target> field_0x88;
    /* 0x90 */ s32 m_modelIndex; /* the m_params.kind last passed to LoadModel */
    /* 0x94 */ s32 m_state;      /* a State */
    /* 0x98 */ ContainerWeaponParams m_params;
    /* 0xA0 */ boost::weak_ptr<CharInfo> m_picker;  /* from the PickupCommand */
    /* 0xA8 */ boost::weak_ptr<CharInfo> m_breaker; /* from OnDamage or a ThrowCommand */
    /* 0xB0 */ float field_0xB0;   /* -320 after a throw or cast; scales field_0xB4 */
    /* 0xB4 */ Vector3 field_0xB4; /* the vector of the last of those commands */
    /* 0xC0 */ Vector3 m_previousPosition;
    /* 0xCC */ Matrix34 m_grabMatrix;        /* the last matrix of the grab position handler */
    /* 0xFC */ UnkBitFlags_80014E04 m_flags; /* Flag bits */
    /* 0x100 */ UnkBitFlags_80014E04 m_sweepFlags; /* passed to fn_801BFC28 */

  private:
    /* Reconstruction safeguard: Initialize binds OnCommand and OnSetGrabPosition, and LoadModel
     * binds OnDamage, to this object (in m_charInfo's handlers and the model's attack object), so a
     * member-wise copy would share m_charInfo and m_model with handlers that still call the
     * original. Declared and not defined. */
    ContainerWeapon(const ContainerWeapon &);
    ContainerWeapon &operator=(const ContainerWeapon &);
};
CHECK_SIZEOF(ContainerWeapon, 0x104);

} // namespace Container

#endif
