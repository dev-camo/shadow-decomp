#ifndef GAME_GADGET_BASE_MAGMAGUARD_H
#define GAME_GADGET_BASE_MAGMAGUARD_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace MagmaGuard {

/* MagmaGuard::SetMagmaGuard (class name from RTTI; the gadget's descriptor is "MAGMA GUARD"): a
 * gadget, in the namespace MagmaGuard, that shows the MAGMAGUARD.BIN model with a mission target
 * (GiMissionTarget::Create) above it. An attack subtracts its damage from a health of 12; when the
 * health falls to 10.8, 6 and 0 or below, the particle control (m_particleCtrl) is passed the
 * numbers 1, 2 and 3 through PlayRefExternal (the last two after the previous number through
 * Deactivate). Once the health is used up, the next update turns the switch of the gadget's com id
 * on (SwitchManager), adds one to the count of the dark mission if there is one, and sets
 * SetAdapter::FLAG_TYPE_SPECIFIC of the owner; a gadget whose owner has that flag starts active
 * (behaviour inferred). Method and member names are inferred. */
class SetMagmaGuard : public Gadget {
  public:
    /* m_state values (names inferred from UpdateBody, CopyFromOwner and OnDamage). */
    enum State {
        STATE_START,      /* after construction or a reset */
        STATE_WAITING,    /* not yet activated; attacks can reduce health */
        STATE_ACTIVATING, /* health is used up; next UpdateBody flips the switch and marks owner */
        STATE_ACTIVE,     /* activated (or started active from SetAdapter::FLAG_TYPE_SPECIFIC) */
        STATE_UNUSED_4    /* nothing stores it, and the update has nothing to do in it */
    };

    /* The numbers of the motions of BS0602LAVASWITCHTOP.MTP and BS0802LAVESWITCHTOP.MTP. Their
     * names in those files end in "_spin" and "_shk". */
    enum Motion { MOTION_SPIN = 1, MOTION_SHAKE = 2 };

    /* m_flags bits (names inferred). */
    enum Flag {
        FLAG_DAMAGE_1, /* particle effect 1 started (health at or below 90%, 10.8) */
        FLAG_DAMAGE_2, /* particle effect 2 started (health at or below 50%, 6.0) */
        FLAG_DAMAGE_3, /* particle effect 3 started (health at or below 0) */
        FLAG_ACTIVATED /* activated or started active; plays SE_Z8076_DEFMACHINE3_LP */
    };

    SetMagmaGuard(Task *parent, SetAdapter *owner);
    virtual ~SetMagmaGuard();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests MAGMAGUARD.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and com id into the gadget, restores the full health
     * and clears the flags (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's matrix and the mission target above the character
     * info's position (name inferred). */
    void UpdateModelMatrix();
    /* The damage callback of the model (name inferred). In STATE_WAITING and while m_recoveryTime
     * is not positive, a body blow, a Chaos Blast, a bullet, a stick, a laser or an explosion takes
     * its damage from the health and gets ATTACK_RESULT_DAMAGED; every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x48 */ State m_state;
    /* 0x4C */ s32 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* 0x50 */ float m_health;
    /* 0.5 after a hit that leaves health, counted down by dt; attacks are ignored while it is
     * positive. */
    /* 0x54 */ float m_recoveryTime;
    /* 0x58 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* Flag bits (inferred). Hides Task::m_flags. */
    /* 0x60 */ BitSet32 m_flags;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(SetMagmaGuard, 0x68);

} // namespace MagmaGuard

#endif
