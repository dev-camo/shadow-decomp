#ifndef GAME_GADGET_COMMON_CAPTURECAGE_H
#define GAME_GADGET_COMMON_CAPTURECAGE_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

/* The gadget parameters in the order of the CAPTURE_CAGE descriptor's table, which labels all three
 * "N/A". CopyFromOwner copies them from the owner (only when the owner's parameter block is 0xC
 * bytes: SetAdapter::GetParams compares the size at 0x800C9DD4); nothing else in the file reads
 * them. */
struct CaptureCageParams {
    CaptureCageParams() : field_0x0(1.0f), field_0x4(1.0f), field_0x8(1.0f) {}

    /* 0x00 */ float field_0x0;
    /* 0x04 */ float field_0x4;
    /* 0x08 */ float field_0x8;
};
CHECK_SIZEOF(CaptureCageParams, 0xC);

namespace CaptureCage {

/* CaptureCage::CaptureCage (class name from RTTI; the gadget's descriptor is "CAPTURE_CAGE"): a
 * cage of the CAPTURECAGE.BIN model that binds the nearest enemy that touches it and releases it
 * when the cage breaks (behaviour inferred); names inferred.
 *
 * The model's collision callback does nothing while FLAG_BROKEN or FLAG_CAPTURED of m_stateFlags is
 * set. Otherwise it selects the nearest of the enemies that touch the cage (SelectNearest), stores
 * it in m_captured, which any later call can replace again, and sends it a BindCommand with the
 * cage's character info.
 *
 * OnDamage, the damage callback of model part 0's attack object (set only when the constructor
 * could attach the character info to part 0 and the attack object locks), acts in STATE_INTACT on
 * an attack that is neither a body blow nor a jump and whose attack object still exists: it
 * subtracts the attack's damage from m_health and, when m_health <= 0 (false for NaN), enters
 * STATE_BREAKING with ATTACK_RESULT_DESTROYED and gives the attacker, if there is one,
 * SCORE_CAPTURE_CAGE; otherwise the result is ATTACK_RESULT_DAMAGED. Every other attack is blocked.
 *
 * Each update first advances the model when there is one (GadgetModelInfo::Update, which can run
 * the collision callback), then by state: STATE_START enters STATE_INTACT; STATE_INTACT does
 * nothing (OnDamage acts in it); STATE_BREAKING (entered by OnDamage, handled on the next update)
 * calls the model's DisableAllCollisionSettings and DeleteAllModels, starts the crash effect,
 * passes 1 and 0 to the model's CreateModel, attempts to attach the character info to part 1
 * (EnableCollisionSetting, result ignored), places the model, sets m_timer to 10 and enters
 * STATE_CRASHING; then, unless m_captured has expired, sends the enemy a ReleaseCommand with the
 * cage's character info, resets m_captured and clears FLAG_CAPTURED; in either case it sets
 * FLAG_BROKEN. STATE_CRASHING subtracts dt from m_timer; then, while FLAG_BLINKING is clear, once
 * m_timer <= 2 it makes the model blink (StartBlink) and sets FLAG_BLINKING (nothing in this file
 * clears it); then, once m_timer <= 0, it enters STATE_DONE (both tests are false for NaN).
 * STATE_DONE calls Gadget::Deactivate and finishes the task. The STATE_BREAKING and STATE_CRASHING
 * code uses the model without testing for one.
 *
 * CopyFromOwner enters STATE_START and sets m_health to 5 and m_timer to 0; it does not touch
 * m_stateFlags or m_captured. Nothing in this file sets FLAG_CAPTURED. */
class CaptureCage : public Gadget {
  public:
    /* The values of m_state (names inferred from what each state does). */
    enum State { STATE_START, STATE_INTACT, STATE_BREAKING, STATE_CRASHING, STATE_DONE };

    /* The bits of m_stateFlags (names inferred from where they are set and tested). Nothing in this
     * file sets FLAG_CAPTURED; it is cleared together with m_captured. */
    enum Flag { FLAG_CAPTURED = 0, FLAG_BROKEN = 1, FLAG_BLINKING = 2 };

    CaptureCage(Task *parent, SetAdapter *owner);
    virtual ~CaptureCage();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests CAPTURECAGE.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and rotation and the parameters (see CaptureCageParams), then
     * enters STATE_START and sets m_health to 5 and m_timer to 0 (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model, when there is one, at the character info's position, turned by its y
     * rotation (name inferred). */
    void UpdateModelMatrix();
    /* The attack object's callback (name inferred; behaviour in the class comment). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The model's collision callback (name inferred; behaviour in the class comment). */
    void OnCollision(ColliDetectArgs &args);
    /* When ResourceManager::GetData returns a clump for CAPTCAGECRSH01.DFF (key
     * RESOURCE_COMMON_GADGET), breaks that clump into pieces 20 above the character info's place
     * (SetEffectCrash3D_R): with a speed of 1.3 and a time of 150, they bounce at the character
     * info's height, and the clump's particle effects play. Otherwise it does nothing (name
     * inferred). */
    void StartCrashEffect();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* The nearest hit of the last collision callback that found one (see the class comment). */
    /* 0x40 */ boost::weak_ptr<CharInfo> m_captured;
    /* 0x48 */ CaptureCageParams m_params;
    /* A State value (see the class comment). */
    /* 0x54 */ State m_state;
    /* 0x58 */ float m_health; /* 5 after CopyFromOwner; lowered by OnDamage */
    /* 0x5C */ float m_timer;  /* 10 when the cage breaks, counted down by dt in STATE_CRASHING */
    /* 0x60 */ BitSet32 m_stateFlags; /* Flag bits */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(CaptureCage, 0x68);

} // namespace CaptureCage

#endif
