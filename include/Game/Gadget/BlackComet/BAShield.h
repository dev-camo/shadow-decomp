#ifndef GAME_GADGET_BLACKCOMET_BASHIELD_H
#define GAME_GADGET_BLACKCOMET_BASHIELD_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace BAShield {

/* BAShield::BAShield (class name from RTTI): a gadget that shows the BASHIELD.BIN model and turns
 * it on and off with the switch of its com id. With the parameter "type" 0 it is on while the
 * switch is off, with any other type while the switch is on (behaviour inferred). Method names
 * marked "(name inferred)" are not original. */
class BAShield : public Gadget {
  public:
    /* m_state values (names inferred): STATE_START after construction or a reset, STATE_RUN while
     * following the switch, STATE_END never set here (present in the original dispatch; the
     * sibling BDHologram gadget uses state 2 for STATE_TRIGGERED). */
    enum State { STATE_START, STATE_RUN, STATE_END };

    /* m_flags bits (name inferred). */
    enum Flag { FLAG_OFF };

    BAShield(Task *parent, SetAdapter *owner);
    virtual ~BAShield();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Gadget type hooks (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation, parameter and com id into the gadget and clears its
     * state and flags (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's position, turned about the y axis by the character
     * info's rotation (name inferred). */
    void UpdateModelMatrix();
    /* Replaces the particle control, if there is one, and calls Play on the new one; calls the
     * model's DisableCollision and plays SE_Z9060_BASHIELD2 (name inferred). */
    void TurnOff();
    /* Replaces the particle control, if there is one, and calls PlayRefExternal on the new one;
     * calls the model's EnableCollision and plays SE_Z9059_BASHIELD1 (name inferred). */
    void TurnOn();
    /* Creates the particle control and hands it to the model's parts (name inferred). */
    void CreateParticleCtrl();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ State m_state;   /* STATE_START until the first update after construction or reset */
    /* 0x4C */ s32 m_type;      /* the parameter "type" */
    /* 0x50 */ s32 m_modelType; /* m_type when the model's parts were last set up (inferred) */
    /* 0x54 */ s32 m_comId;
    /* 0x58 */ BitSet32 m_flags; /* Flag bits (FLAG_OFF: turned off, inferred) */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(BAShield, 0x60);

} // namespace BAShield

#endif
