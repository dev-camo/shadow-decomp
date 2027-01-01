#ifndef GAME_GADGET_COMMON_CONTAINERHARD_H
#define GAME_GADGET_COMMON_CONTAINERHARD_H

#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Common/Container.h"
#include "Game/Gadget/Common/ContainerBehavior.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetPickup.h"
#include "Game/Common/PickupCharInfo.h"
#include "Game/Common/ScoreData.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Target;
class SetAdapter;

namespace Container {

/* Container::ContainerHard (class name from RTTI, with GadgetPickup::PickupBase, GadgetCharInfo and
 * CharInfo as its bases): the HRD_CONTAINER gadget's container. It works like the CONTAINER
 * gadget's Container::ContainerNormal (see Container.h), whose states, flags, commands and
 * parameter table ("model", "select" and "value", read into a ContainerParams) it shares, with
 * these differences (behaviour inferred from the code):
 * - Its model comes from CONTAINERHARD.BIN.
 * - GetScoreId returns the rows of the hard containers.
 * - OnDamage blocks body blows, jumps and dashes, where ContainerNormal blocks only jumps.
 * - Initialize does not copy the owner's parameters; only Reset does.
 * - Of a PickupCommand's data it keeps only the picker; it does not record the command's other
 *   values.
 * - A ThrowCommand does not call the model's DisableAllCollisionSettings before it hands the model
 *   to CreateThrowContainer.
 * - ReleaseModel calls the model's DisableAllCollisionSettings and DeleteAllModels without testing
 *   the model pointer.
 * The methods that Container.h describes for ContainerNormal do the same here unless their comments
 * below say otherwise. Method, member and constant names are inferred, and so are the parameters'
 * pointer, reference and const spellings. */
class ContainerHard : public GadgetPickup::PickupBase {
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

    /* Builds the PickupBase with ID_CONTAINER, zeroes m_params and calls SetName with
     * "ContainerHard". */
    ContainerHard();
    virtual ~ContainerHard();

    /* As ContainerNormal::SetTransform. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* As ContainerNormal::Initialize, with "ContainerHard" as m_charInfo's name, except that it
     * does not call SetAdapter::GetParams, so it loads the model of m_params.model as it stands (0
     * when Create calls it, right after the constructor). It does not use owner. */
    virtual void Initialize(SetAdapter *owner);
    /* As ContainerNormal::Update. */
    virtual void Update(float dt);
    /* As ContainerNormal::Reset. */
    virtual void Reset(SetAdapter *owner);
    /* True when TEST_PICKED of flags and FLAG_PICKED are set, or TEST_DONE of flags and
     * FLAG_DONE. */
    virtual bool TestFlags(const BitSet32 &flags);

    /* The descriptor's factory: builds a ContainerHard in a shared pointer, calls its Initialize
     * and Reset with owner and creates a GadgetPickup::SetPickupBaseTask for it under the Gadget
     * root (only when the allocation succeeds; the result is not kept). */
    static void Create(SetAdapter *owner);
    /* Requests CONTAINERHARD.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* What the container is worth (name inferred): passed to AddScore when it breaks, and to
     * CreateThrowContainer and CreateVacuumContainer, which build its thrown and its vacuumed
     * form. */
    ScoreId GetScoreId() const {
        switch (m_params.model) {
        case ContainerParams::MODEL_ARMY:
            return SCORE_CONTAINER_HARD_GUN;
        case ContainerParams::MODEL_BK:
            return SCORE_CONTAINER_HARD_BK;
        case ContainerParams::MODEL_EGG:
            return SCORE_CONTAINER_HARD_EGG;
        default:
            return SCORE_UNKNOWN;
        }
    }

    /* Releases m_behavior and calls the model's DisableAllCollisionSettings and DeleteAllModels,
     * without testing the model pointer. */
    void ReleaseModel();
    /* As ContainerNormal::LoadModel, with CONTAINERHARD.BIN. */
    void LoadModel(int index);
    /* As ContainerNormal::SpawnContents. */
    void SpawnContents();
    /* As ContainerNormal::UpdateMotion. */
    void UpdateMotion(float dt);
    /* The damage callback of the model; as ContainerNormal::OnDamage, except that it blocks body
     * blows and dashes too, not only jumps. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* As ContainerNormal::SpawnDebris. */
    void SpawnDebris();
    /* As ContainerNormal::UpdateHeldPosition. */
    void UpdateHeldPosition();
    /* m_charInfo's grab position handler; as ContainerNormal::OnSetGrabPosition. */
    void OnSetGrabPosition(PickupCharInfo::SetGrabPositionArgs &args);
    /* m_charInfo's command handler; as ContainerNormal::OnCommand, except:
     * - PickupCommand, in STATE_WAITING with FLAG_PICKED clear: keeps the command's picker, clears
     *   Status::Enabled of m_charInfo's target, calls the model's DisableCollision(0, -1) and
     *   releases m_behavior; enters STATE_PICKED and sets FLAG_MOVING and FLAG_PICKED.
     * - ThrowCommand, in STATE_HELD: does not call the model's DisableAllCollisionSettings. */
    void OnCommand(CharCommand &command);

    /* 0x70 */ boost::shared_ptr<PickupCharInfo> m_charInfo;
    /* 0x78 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x80 */ boost::shared_ptr<ContainerBehavior> m_behavior;
    /* Only the constructor and the destructor touch it; nothing in this file assigns it. */
    /* 0x88 */ boost::shared_ptr<Target> field_0x88;
    /* 0x90 */ s32 m_modelIndex; /* the m_params.model last passed to LoadModel */
    /* 0x94 */ State m_state;
    /* 0x98 */ ContainerParams m_params;
    /* 0xA4 */ boost::weak_ptr<CharInfo> m_picker;  /* from the PickupCommand */
    /* 0xAC */ boost::weak_ptr<CharInfo> m_breaker; /* from OnDamage or a ThrowCommand */
    /* The gravity after a throw or cast: -320 units per second squared along the command's up
     * direction (names inferred, as in ThrowBomb.cpp). */
    /* 0xB4 */ float m_gravity;
    /* 0xB8 */ Vector3 m_gravityDirection;
    /* 0xC4 */ Vector3 m_previousPosition;
    /* 0xD0 */ Matrix34 m_grabMatrix;  /* the last matrix of the grab position handler */
    /* 0x100 */ BitSet32 m_flags;      /* Flag bits */
    /* 0x104 */ BitSet32 m_sweepFlags; /* SweepFlag bits */

  private:
    /* Reconstruction safeguard: Initialize binds OnCommand and OnSetGrabPosition, and LoadModel
     * binds OnDamage, to this object (in m_charInfo's handlers and the model's attack object), so a
     * member-wise copy would share m_charInfo and m_model with handlers that still call the
     * original. Declared and not defined. */
    ContainerHard(const ContainerHard &);
    ContainerHard &operator=(const ContainerHard &);
};
CHECK_SIZEOF_GC(ContainerHard, 0x108);
CHECK_SIZEOF_PS2(ContainerHard, 0x160);

} // namespace Container

#endif
