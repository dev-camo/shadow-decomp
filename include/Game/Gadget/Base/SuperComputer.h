#ifndef GAME_GADGET_BASE_SUPERCOMPUTER_H
#define GAME_GADGET_BASE_SUPERCOMPUTER_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetBuilderCrashInfoCtrl.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SuperComputer {

/* SuperComputer::SetSuperComputer (class name from RTTI): a gadget, in the namespace SuperComputer,
 * that shows the SUPERCOMPUTER.BIN model with a mission target (GiMissionTarget::Create) and a
 * Target above it. An attack subtracts its damage from a health of 50. Below 37.5, 25 and 12.5 the
 * gadget enters DAMAGE_STAGE_1 to DAMAGE_STAGE_3; at 0 or below it enters DAMAGE_STAGE_WRECK, which
 * starts the crash effect (StartCrashEffect) and switches to the wreck model. On the next update it
 * adds one to the count of the dark mission if there is one, turns the switch of the owner's com id
 * on (SwitchManager::SetStateAndKeep), passes its owner on through Gadget::DeactivateAndKeepState
 * and hands the Target to Target::Release (behaviour inferred). Method and member names are
 * inferred. */
class SetSuperComputer : public Gadget {
  public:
    /* m_state values (names inferred from UpdateBody, CopyFromOwner and IsDamageable). */
    enum State {
        STATE_START,      /* after construction or a reset */
        STATE_INTACT,     /* health >= 37.5; attacks accepted */
        STATE_DAMAGED_1,  /* entered after DAMAGE_STAGE_1 (health < 37.5); attacks accepted */
        STATE_DAMAGED_2,  /* entered after DAMAGE_STAGE_2 (health < 25.0); attacks accepted */
        STATE_DAMAGED_3,  /* entered after DAMAGE_STAGE_3 (health < 12.5); attacks accepted */
        STATE_DESTROYING, /* DAMAGE_STAGE_WRECK (health <= 0); next update enters STATE_FINISHED */
        STATE_FINISHED    /* deactivated and destroyed */
    };

    /* EnterDamageStage parameter values (names inferred from UpdateBody and EnterDamageStage). */
    enum DamageStage {
        DAMAGE_STAGE_1,    /* creates particle control and calls PlayExternal(25) */
        DAMAGE_STAGE_2,    /* deactivates 25 and calls PlayExternal(50) */
        DAMAGE_STAGE_3,    /* deactivates 50 and calls PlayExternal(75) */
        DAMAGE_STAGE_WRECK /* runs crash effect, switches to wreck model, PlayExternal(-1) */
    };

    /* m_flags bits (names inferred). */
    enum Flag {
        /* Set in STATE_DESTROYING; plays SE_Z8095_SPCOMPUTER while clear. */
        FLAG_DESTROYED,
        /* Set by EnterDamageStage, cleared on destruction; plays SE_Z8069_SPCOMPUTER5_LP. */
        FLAG_DAMAGED_SOUND
    };

    SetSuperComputer(Task *parent, SetAdapter *owner);
    virtual ~SetSuperComputer();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests SUPERCOMPUTER.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the gadget and restores the full health
     * (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info, turned about the y axis by the character info's
     * rotation, and the mission target and the Target above it (name inferred). */
    void UpdateModelMatrix();
    /* The damage callback of the model (name inferred). In STATE_INTACT to STATE_DAMAGED_3 and
     * while m_recoveryTime is not positive, a Chaos Blast, a bullet, a stick, a laser or an
     * explosion takes its damage from the health and gets ATTACK_RESULT_DAMAGED, or
     * ATTACK_RESULT_DESTROYED once the health is used up. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* True in STATE_INTACT to STATE_DAMAGED_3, the states in which attacks can damage the gadget
     * (name inferred). */
    bool IsDamageable() const;
    /* DAMAGE_STAGE_1 creates the particle control (m_particleCtrl) for the model; DAMAGE_STAGE_2
     * and DAMAGE_STAGE_3 pass it the previous stage's value (25, 50) through Deactivate and every
     * stage passes the next one (25, 50, 75, -1 for DAMAGE_STAGE_WRECK) through PlayExternal.
     * DAMAGE_STAGE_WRECK first calls StartCrashEffect, switches to the wreck model and creates a
     * new particle control. Every stage plays SE_Z8067_SPCOMPUTER3 and sets FLAG_DAMAGED_SOUND
     * (name inferred). */
    void EnterDamageStage(DamageStage stage);
    /* Starts the crash effect (SetEffectCrash3D_R) with the clump of the crash part, at the
     * gadget's position plus the part's (name inferred). */
    void StartCrashEffect();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x50 */ boost::shared_ptr<Target> m_target;
    /* 0x58 */ GadgetBuilder::GadgetData *m_gadgetData; /* the data of the model's file */
    /* 0x5C */ boost::shared_ptr<GadgetBuilder::CrashInfoCtrl> m_crashInfo;
    /* 0x64 */ State m_state;
    /* 0x68 */ float m_health;
    /* 0.2 after a hit, counted down by dt; attacks are ignored while it is positive. */
    /* 0x6C */ float m_recoveryTime;
    /* Flag bits (inferred). Hides Task::m_flags. */
    /* 0x70 */ BitSet32 m_flags;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(SetSuperComputer, 0x78);

} // namespace SuperComputer

#endif
