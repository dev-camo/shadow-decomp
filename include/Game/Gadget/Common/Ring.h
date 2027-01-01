#ifndef GAME_GADGET_COMMON_RING_H
#define GAME_GADGET_COMMON_RING_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/System/Render.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include "layout_check.h"

class CharCommand;
class ColliDetectArgs;

namespace RegularRing {

/* The values of the "type" parameter, named after the descriptor's labels "type : normal",
 * "type : liner", "type : circle" and "type : parabola". */
enum { TYPE_NORMAL = 0, TYPE_LINER = 1, TYPE_CIRCLE = 2, TYPE_PARABOLA = 3 };

/* The values of the "ghost" parameter, named after the labels "ghost off" and "ghost on". */
enum Ghost { GHOST_OFF = 0, GHOST_ON = 1 };

/* The gadget parameters in the order of the RING descriptor's table, whose entry names give the
 * member names. SetAdapter::GetParams reads them from the owner. The labels that the descriptor
 * shows for param0 and param1 depend on the type: "length" and nothing for a line, "radius" and
 * nothing for a circle, "length" and "height" for a parabola. */
struct RingParams {
    RingParams() : type(TYPE_NORMAL), num(1), param0(0.0f), param1(0.0f), ghost(GHOST_OFF) {}

    /* 0x00 */ s32 type;     /* TYPE_ values */
    /* 0x04 */ s32 num;      /* the number of rings */
    /* 0x08 */ float param0; /* the length of a line or parabola, the radius of a circle */
    /* 0x0C */ float param1; /* the height of a parabola */
    /* 0x10 */ s32 ghost;    /* Ghost */
};
CHECK_SIZEOF(RingParams, 0x14);

/* One ring of the gadget (name inferred; no release names the class). Ring keeps them in an array
 * made with new[] (constructor 0x8011464C, destructor 0x8011323C). */
struct RingElement {
    /* Flag bits (names inferred). Nothing uses bit 0. */
    enum Flag {
        /* The ring is there: it can be collected or is shown as a ghost. The constructor sets
         * it. */
        FLAG_PRESENT = 1,
        /* The ring is drawn with the second clump. It is set when the ring is collected while
         * m_params.ghost is GHOST_ON, and by RingState::Apply with ghost true for every ring whose
         * saved bit is clear, including rings past the count the state was made for, so it does not
         * prove that the ring was collected before. Nothing clears it. */
        FLAG_GHOST = 2,
        FLAG_SUSPENDED = 3 /* Suspend's time runs */
    };

    RingElement();

    /* Sets FLAG_SUSPENDED and the time, clears Status::Enabled of the target when there is a target
     * and calls Disable of the collision object with -1 when there is one (name inferred). */
    void Suspend(float time);
    /* While FLAG_SUSPENDED is set, subtracts dt from the time; when the time is then <= 0 (a NaN
     * time is not), sets Status::Enabled of the target when there is a target, calls Enable of the
     * collision object with -1 when there is one and clears the flag (name inferred). */
    void UpdateSuspension(float dt);

    /* Whether the ring is gone (name inferred, after the function of the other items). Matching
     * workaround: an inferred inline member. The PS2 release (SLUS-21261) inverts the result of the
     * bit test before it branches on it (0x350F9C in ClearTargetFlags, for example), as for the
     * result of a function that returns the opposite. Revisit when a release with a copy turns
     * up. */
    bool IsTaken() const {
        return !m_flags.Test(FLAG_PRESENT);
    }
    /* Clears FLAG_PRESENT. Matching workaround: an inferred inline member (name inferred), of which
     * no copy is known. RingState::Apply, which is short enough to be expanded, stays a call in
     * CreateRings (USA (GUPE8P) 0x801136B0 and 0x801136C4), which the compiler does only to a
     * function that contains a call that could be expanded as well. The E3 2005 prototype (G9SJ8P),
     * where a ring was taken by clearing its clump, expands it. The call is therefore in one of the
     * three statements that change the flags; which one is not known. Revisit when a release with a
     * copy turns up. */
    void Take() {
        m_flags.Reset(FLAG_PRESENT);
    }

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ Vector3 field_0xC;     /* set to the clear value by CreateRings; not read here */
    /* 0x18 */ Angle3 m_rotation;     /* only y is used: the angle the ring is drawn at */
    /* 0x24 */ float m_phase;         /* the angle of the sine that turns the ring */
    /* 0x28 */ float field_0x28;      /* cleared by the constructor; not read here */
    /* 0x2C */ float field_0x2C;      /* cleared by the constructor; not read here */
    /* 0x30 */ RpClump *m_clump;      /* drawn while FLAG_GHOST is clear */
    /* 0x34 */ RpClump *m_ghostClump; /* drawn while FLAG_GHOST is set */
    /* 0x38 */ boost::shared_ptr<Target> m_target;
    /* 0x40 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x48 */ float m_suspendTime; /* the time left of the suspension */
    /* 0x4C */ BitSet32 m_flags;    /* Flag bits */
};
CHECK_SIZEOF_GC(RingElement, 0x50);
CHECK_SIZEOF_PS2(RingElement, 0x60);

/* RegularRing::RingState (class name from RTTI, derived from SetAdapterState): the state that the
 * owner remembers between the creations of a Ring. Bit i of the 128-bit set is set for each ring i
 * that was there and no ghost (FLAG_PRESENT without FLAG_GHOST) when the state was made; the bits
 * of the rings past the count stay clear. */
class RingState : public SetAdapterState {
  public:
    /* Clears the bits, then sets the bit of each ring that is there and no ghost. */
    RingState(const RingElement *rings, int count);
    virtual ~RingState() {}

    /* For each ring: when its bit is set, sets FLAG_PRESENT; otherwise sets FLAG_GHOST when ghost
     * is true, and clears FLAG_PRESENT when it is false. A ring past the count the state was made
     * for has a clear bit, so it is treated the same way (name inferred). */
    void Apply(RingElement *rings, int count, bool ghost);

    /* 0x04 */ BitSet32 m_bits[4];
};
CHECK_SIZEOF(RingState, 0x14);

/* RegularRing::Ring (class name from RTTI; the gadget's descriptor is "RING"): a group of rings
 * (the "num" parameter) placed at the character info, along a line, around a circle or, for the
 * descriptor's "parabola" type, along a line with a sine-shaped offset along x (the "type"
 * parameter). The rings are drawn by a draw layer named "SetRing", and each has a Target and a
 * collision sphere. A ring is collected when a player or NPC that takes items
 * (CharInfo::CanGetItem) touches its collision object, or when a VacuumCommand or a UseCommand
 * names its target. With GHOST_ON, a collected ring stays, is drawn with a second clump and is
 * suspended for a while; with any other value it is removed. The owner keeps a RingState with the
 * rings that are left (behaviour inferred). Method and member names marked "(name inferred)" are
 * not original. */
class Ring : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0,
        STATE_WAITING = 1, /* until the switch of the com id is on */
        STATE_ACTIVE = 2,
        STATE_UNUSED_3 = 3 /* nothing stores it */
    };

    /* Flag bits (name inferred). */
    enum Flag {
        FLAG_HIDDEN = 0 /* set together with STATE_WAITING: OnDraw draws nothing */
    };

    Ring(Task *parent, SetAdapter *owner);
    /* Unless SetAdapter::IsDeactivated returns true for the owner, replaces the owner's state with
     * a new RingState of the rings (the old one is deleted by SetAdapter::DeleteState); then
     * destroys the rings. */
    virtual ~Ring();
    /* STATE_START: a gadget with a com id above 0 enters STATE_WAITING, sets FLAG_HIDDEN and clears
     * the targets' Status::Enabled; every other enters STATE_ACTIVE and clears FLAG_HIDDEN.
     * STATE_WAITING: once the switch of the com id is on (SwitchManager), enters STATE_ACTIVE,
     * clears FLAG_HIDDEN and sets the targets' Status::Enabled. STATE_ACTIVE, only while there are
     * rings: each ring that is there runs UpdateSuspension(dt), adds 0.01 to its phase (once per
     * update, not scaled by dt) and adds 0.05 times the sine of the new phase to its y rotation.
     * When no ring is there, it calls Gadget::DeactivateUntilOutOfRange if m_params.ghost is
     * GHOST_ON and Gadget::Deactivate otherwise, and finishes the task; otherwise it runs
     * CollectTouchedRings. The state changes take effect in the next update. */
    virtual void UpdateBody(float dt);
    /* Reads the owner again. When m_params.num differs from m_count and is > 0, makes the rings
     * anew and places them; when it equals the count, places the existing rings again (if there are
     * any); a num <= 0 that differs keeps the old rings. Then runs CollectTouchedRings,
     * UpdatePositions and DrawDebug. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests RING.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and rotation into the character info, its parameter block into
     * m_params only when the owner's parameter size is 0x14 (SetAdapter::GetParams compares it at
     * 0x800C9DD4) and its com id into m_comId, and clears the state and the flags (name
     * inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When params.num > 0: makes params.num rings, applies the owner's RingState when the owner
     * holds one (with ghost true unless m_params.ghost is GHOST_OFF), gives each ring that is there
     * a target (LightDash for a ghost; Vacuum and Magnet as well for another ring) and a collision
     * sphere of radius 5, and creates the draw layer when there is none (name inferred). */
    void CreateRings(const RingParams &params);
    /* Releases the targets and the collision objects, deletes the rings and sets the count to 0
     * (name inferred). */
    void DestroyRings();
    /* Places the rings that are there by params.type and turns each to the character info's y
     * rotation; does nothing while there are no rings (name inferred). */
    void PlaceRings(const RingParams &params);
    /* Collects each ring whose collision object is touched by a player or NPC that takes items
     * (IsTouched): in ghost mode (GHOST_ON) the ring gets FLAG_GHOST, Suspend(1.0f) and the target
     * flag word 8; otherwise its collision object and target are released, FLAG_PRESENT is cleared
     * and PlayCommonEffect plays COMMON_EFFECT_RING_GET at its position (name inferred). */
    void CollectTouchedRings();
    /* Moves each ring's target and collision object to the ring's position (name inferred). */
    void UpdatePositions();
    /* Calls DrawDebug of the collision object of each ring that has one (name inferred). */
    void DrawDebug();
    /* Clears (ClearTargetFlags) or sets (SetTargetFlags) Status::Enabled of the target of each ring
     * that is there and has a target (names inferred). */
    void ClearTargetFlags();
    void SetTargetFlags();
    /* Gives the ring to the first player or NPC of args that takes items (GiveRing), or nothing
     * when ghost is set, and returns whether there was one (name inferred). */
    bool IsTouched(ColliDetectArgs &args, bool ghost);
    /* The character info's command handler (name inferred). */
    void OnCommand(CharCommand &command);
    /* The draw layer's callback: draws the rings that are there and in the camera's view
     * (name inferred). */
    void OnDraw(RednerDrawArgs &args);

    static const char *s_name;

    /* 0x30 */ RingElement *m_rings;
    /* 0x34 */ s32 m_count;
    /* 0x38 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x40 */ RingParams m_params;
    /* 0x54 */ boost::shared_ptr<Render> m_layer;
    /* 0x5C */ s32 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* 0x60 */ State m_state;
    /* 0x64 */ BitSet32 m_flags; /* Flag bits; hides Task::m_flags */
};
CHECK_SIZEOF(Ring, 0x68);

} // namespace RegularRing

#endif
