#ifndef GAME_SUPERCOMPUTER_H
#define GAME_SUPERCOMPUTER_H

#include "Game/CharaColliAttack.h"
#include "Game/CrashInfoCtrl.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/Target.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/GiMissionTarget.h"
#include "Game/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SuperComputer {

/* SuperComputer::SetSuperComputer (class name from RTTI): a gadget, in the namespace
 * SuperComputer, that shows the SUPERCOMPUTER.BIN model with a mission target
 * (GiMissionTarget::Create) and a Target above it. An attack subtracts its damage from a health of
 * 50. Below 37.5, 25 and 12.5 the gadget enters damage stages 0 to 2; at 0 or below it enters stage
 * 3, which starts the crash effect (StartCrashEffect) and switches to the wreck model. On the next
 * update it calls AddCount(1, 0) on the mission that fn_800740E4 returns for 0 when it locks to a
 * non-null pointer, turns the switch of the owner's com id on (SwitchManager::SetStateAndKeep),
 * passes its owner on through
 * Gadget::DeactivateAndKeepState and hands the Target to fn_801E7108 (behaviour inferred). Method
 * and member names are inferred. */
class SetSuperComputer : public Gadget {
  public:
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
    /* The damage callback of the model (name inferred). In states 1 to 4 and while m_recoveryTime
     * is not positive, a Chaos Blast, a bullet, a stick, a laser or an explosion takes its damage
     * from the health and gets ATTACK_RESULT_DAMAGED, or ATTACK_RESULT_DESTROYED once the health is
     * used up. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* True in states 1 to 4, the states in which attacks can damage the gadget (name inferred). */
    bool IsDamageable() const;
    /* Stage 0 creates the particle control (m_particleCtrl) for the model; stages 1 and 2 pass it
     * the previous stage's value (25, 50) through Deactivate and every stage passes the next one
     * (25, 50, 75, -1 for stage 3) through PlayExternal. Stage 3 first calls StartCrashEffect,
     * switches to the wreck model and creates a new particle control. Every stage plays sound
     * 0x7843 and sets flag bit 1 (name inferred). */
    void EnterDamageStage(int stage);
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
    /* 0 after construction or a reset, 1 to 4 while attacks can damage the gadget (one more for
     * each damage stage entered), 5 once the health is used up, 6 when finished (inferred). */
    /* 0x64 */ s32 m_state;
    /* 0x68 */ float m_health;
    /* 0.2 after a hit, counted down by dt; attacks are ignored while it is positive. */
    /* 0x6C */ float m_recoveryTime;
    /* Bit 0: set once the gadget is destroyed, bit 1: set by every damage stage and cleared on
     * destruction; each update plays sound 0x7845 while bit 1 is set and 0x785F while bit 0 is
     * clear (inferred). Hides Task::m_flags. */
    /* 0x70 */ UnkBitFlags_80014E04 m_flags;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(SetSuperComputer, 0x78);

} // namespace SuperComputer

#endif
