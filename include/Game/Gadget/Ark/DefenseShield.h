#ifndef GAME_GADGET_ARK_DEFENSESHIELD_H
#define GAME_GADGET_ARK_DEFENSESHIELD_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The state that the owner keeps for a defense shield (class name from RTTI, derived from
 * SetAdapterState): the health that attacks use up, 25 when new (member name inferred). It can
 * survive from one creation of the shield to the next, but not always: when the owner's record has
 * SetAdapter::FLAG_RELEASE_ON_DETACH, SetAdapter::DetachTask (called by Gadget's destructor)
 * destroys and clears it. */
class DefenseShieldSetState : public SetAdapterState {
  public:
    DefenseShieldSetState() : m_health(25.0f) {}
    virtual ~DefenseShieldSetState() {}

    /* 0x04 */ float m_health;
};
CHECK_SIZEOF(DefenseShieldSetState, 0x8);

/* DefenseShield (class name from RTTI; the gadget's descriptor is "DEFENSE_SHIELD"): the gadget of
 * a shield (model file DEFENSESHIELD.BIN) whose health is kept in a DefenseShieldSetState that the
 * owner keeps. Attacks take their damage off the health in STATE_INTACT and STATE_DAMAGED.
 * STATE_BROKEN is requested when the health is below 0 or within 0.0001 of it, or when the switch
 * of the com id is on (SwitchManager). An attack that leaves the health above that requests
 * STATE_DAMAGED only when the shield is in STATE_INTACT, no request for STATE_BROKEN is pending and
 * the health is below 5 or within 0.0001 of it. UpdateBody carries out the requests, STATE_BROKEN
 * first. The constructor makes the same tests to choose the first state. STATE_INTACT,
 * STATE_DAMAGED and STATE_BROKEN pass 0, 1 and 2 to the model's CreateModel (behaviour inferred).
 * Method and member names marked "(name inferred)" are not original. */
class DefenseShield : public Gadget {
  public:
    /* m_state values (names inferred from DEFENSESHIELD.BIN models "Shield", "ShieldHalfBreak" and
     * "ShieldBreak", and from ChangeState, UpdateBody and OnDamage). */
    enum State {
        STATE_NONE,    /* initial value before the constructor calls ChangeState */
        STATE_INTACT,  /* model entry 0 ("Shield"); attacks accepted */
        STATE_DAMAGED, /* model entry 1 ("ShieldHalfBreak"); health <= 5, attacks accepted */
        STATE_BROKEN   /* model entry 2 ("ShieldBreak"); health <= 0 or switch on */
    };

    /* m_flags bits (names inferred): requests that UpdateBody carries out when it runs
     * (Gadget::Update skips it while IsFinished returns true). FLAG_REQUEST_BROKEN takes priority
     * and clears both. */
    enum Flag {
        FLAG_REQUEST_DAMAGED, /* request transition to STATE_DAMAGED */
        FLAG_REQUEST_BROKEN   /* request transition to STATE_BROKEN */
    };

    DefenseShield(Task *parent, SetAdapter *owner);
    virtual ~DefenseShield();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests DEFENSESHIELD.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, the rotation and the com id from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model and m_target at the character info (name inferred). */
    void UpdateModelMatrix();
    /* For previousState STATE_INTACT to STATE_BROKEN, releases the particle control and calls the
     * model's DeleteAllModels and DisableAllCollisionSettings; then sets up state and stores it in
     * m_state (name inferred). */
    void ChangeState(State previousState, State state);
    /* The damage callback (behaviour inferred): every attack gets ATTACK_RESULT_DAMAGED and, in
     * STATE_INTACT and STATE_DAMAGED, takes its damage off the kept health. When the health is
     * below 0 or within 0.0001 of 0, the result becomes ATTACK_RESULT_DESTROYED, the attacker, if
     * any, gets SCORE_ARK_DEFENSE_SHIELD and the callback sets FLAG_REQUEST_BROKEN. Otherwise, in
     * STATE_INTACT with FLAG_REQUEST_BROKEN clear, a health below 5 or within 0.0001 of it sets
     * FLAG_REQUEST_DAMAGED, and a damage of 1 or more plays SE_Z7051_BARRIER1. UpdateBody carries
     * out the requests when it runs; FLAG_REQUEST_BROKEN overrides FLAG_REQUEST_DAMAGED. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* The names of the members below are inferred. */
    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<Target> m_target;
    /* Present in STATE_INTACT and STATE_DAMAGED. */
    /* 0x48 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* The owner's state object, read back with dynamic_cast by the constructor. */
    /* 0x50 */ DefenseShieldSetState *m_setState;
    /* 0x54 */ State m_state;
    /* 0x58 */ BitSet32 m_flags; /* Flag bits */
    /* 0x5C */ u8 m_comId;       /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(DefenseShield, 0x60);

#endif
