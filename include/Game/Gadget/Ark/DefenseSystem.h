#ifndef GAME_GADGET_ARK_DEFENSESYSTEM_H
#define GAME_GADGET_ARK_DEFENSESYSTEM_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

/* The state that the owner stores for the gadget (class name from RTTI, derived from
 * SetAdapterState; member names inferred). It can survive from one creation of the gadget to the
 * next, but not always: when the owner's record has SetAdapter::FLAG_RELEASE_ON_DETACH,
 * SetAdapter::DetachTask (called by Gadget's destructor) destroys and clears it. */
class DefenseSystemSetState : public SetAdapterState {
  public:
    /* m_state values (names inferred from what each state does). The constructor of DefenseSystem
     * passes STATE_NONE as the state it leaves. */
    enum State { STATE_NONE, STATE_INTACT, STATE_DAMAGED, STATE_DESTROYED };

    DefenseSystemSetState();
    virtual ~DefenseSystemSetState() {}

    /* Restores the intact state and the full health (name inferred). */
    void Reset() {
        m_state = STATE_INTACT;
        m_health = 50.0f;
    }

    /* 0x4 */ State m_state;
    /* 0x8 */ float m_health;
};
CHECK_SIZEOF(DefenseSystemSetState, 0xC);

/* DefenseSystem (class name from RTTI; the gadget's descriptor is "DEFENSE_SYSTEM"): a gadget that
 * shows the DEFENSESYSTEM.BIN model turning about its z axis, with a Target at its position, four
 * more Targets around it and a mission target (GiMissionTarget::Create) that the constructor places
 * above the gadget's position (ResetFromOwner does not move it). Its state and health are stored in
 * a DefenseSystemSetState that the owner holds. Outside the destroyed state, attacks subtract their
 * damage from the health, 50 at first, and OnDamage queues the transitions in m_attackFlags: the
 * destruction flag when the health is below zero or nearly zero (IsNearZero); otherwise, in the
 * intact state with no destruction queued, the damage flag when it is below 10 or nearly equal to
 * 10 (IsNearEqual). UpdateBody acts on them when it next runs (Gadget::Update skips it once
 * IsFinished is true). It tests the destruction flag first and clears both flags there, so a hit
 * that uses up the health before the body runs skips the damaged stage. For damage it shows the
 * first break model and enters the damaged state. For destruction it shows the second break model,
 * turns the switch of its com id on (SwitchManager::SetStateAndKeep), adds one to the count of the
 * mission that s_breakModels names if there is one, calls SetAdapter::DeactivateAndKeepState on its
 * owner, enters the destroyed state and finishes (behaviour inferred). Method names marked "(name
 * inferred)" are not original; all member names are inferred. */
class DefenseSystem : public Gadget {
  public:
    /* m_attackFlags bits (names inferred): transitions that OnDamage queues for UpdateBody. */
    enum AttackFlag {
        FLAG_REQUEST_DAMAGED,  /* health below or nearly equal to 10 */
        FLAG_REQUEST_DESTROYED /* health below or nearly equal to zero */
    };

    DefenseSystem(Task *parent, SetAdapter *owner);
    virtual ~DefenseSystem();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Selects the stage's break-model table and requests DEFENSESYSTEM.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, its rotation converted from degrees to radians
     * (SetAdapter::GetRotation) and its com id (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position and rotation, turned by m_angle about the
     * z axis, the Target at the position and the four Targets around it (name inferred). */
    void UpdateModelMatrix();
    /* Leaves state previous and enters state next, then stores next in the set state. Only
     * STATE_INTACT and STATE_DAMAGED select a model entry (0 and 1) and create the particle
     * control; for them OnDamage is registered with the entry's attack object only when that
     * object's weak handle locks. Entering another state only stores it, after the work for the
     * state it leaves (name inferred). */
    void ChangeState(DefenseSystemSetState::State previous, DefenseSystemSetState::State next);
    /* The attack object's callback (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ std::vector<boost::shared_ptr<Target> > m_targets;  /* around the gadget */
    /* 0x4C */ boost::shared_ptr<Target> m_target;                 /* at the gadget's position */
    /* 0x54 */ boost::shared_ptr<GiMissionTarget> m_missionTarget; /* placed above it at first */
    /* 0x5C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x64 */ DefenseSystemSetState *m_setState; /* the owner's state object */
    /* 0x68 */ BitSet32 m_attackFlags;            /* AttackFlag bits */
    /* 0x6C */ u8 m_comId;                        /* the owner's com id (SetAdapter::GetComId) */
    /* 0x70 */ float m_angle; /* the model's turn about the z axis, 12 degrees a second */
    /* 0x74 */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF_GC(DefenseSystem, 0x90);
CHECK_SIZEOF_PS2(DefenseSystem, 0xB0);

#endif
