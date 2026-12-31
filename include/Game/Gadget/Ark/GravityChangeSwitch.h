#ifndef GAME_GADGET_ARK_GRAVITYCHANGESWITCH_H
#define GAME_GADGET_ARK_GRAVITYCHANGESWITCH_H

#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table. */
struct GravityChangeSwitchParams {
    GravityChangeSwitchParams() : gravity(0) {}

    /* 0x0 */ s32 gravity; /* GRAVITY: the index of the gravity direction to set */
};
CHECK_SIZEOF(GravityChangeSwitchParams, 0x4);

/* GravityChangeSwitch (class name from RTTI): a gadget with a switch model
 * (GRAVITYCHANGESWITCH.BIN, whose two models are named SwitchEnable and SwitchDisable). An update
 * that finds FLAG_TOUCHED set in m_hitFlags (OnCollision sets it when a player touches the model)
 * tries to start STAGE_EFFECT_GRAVITY_HIT at the gadget (only when the previous effect has
 * expired), passes the index in GRAVITY to SetStageGravityDirection (which sets the stage's gravity
 * direction when its state object exists), tries to play SE_Z7059_CHANGEGRAVITY, makes the pads
 * vibrate and, when the gadget has a com id, sets that id's state to 1; that update leaves the
 * state as it is. Every other update puts the gadget in STATE_DISABLED while
 * GetStageGravityDirection returns the index in GRAVITY and in STATE_ENABLED while it does not
 * (behaviour inferred). Method and member names are inferred. */
class GravityChangeSwitch : public Gadget {
  public:
    /* m_state values (names inferred from UpdateState, SetState and GRAVITYCHANGESWITCH.BIN). */
    enum State { STATE_NONE = 0, STATE_ENABLED = 1, STATE_DISABLED = 2 };

    /* m_hitFlags bits (name inferred from OnCollision and UpdateBody). */
    enum Flag {
        /* Set by OnCollision when a player touches the switch; cleared by UpdateBody. */
        FLAG_TOUCHED = 0
    };

    GravityChangeSwitch(Task *parent, SetAdapter *owner);
    virtual ~GravityChangeSwitch();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Calls CreateStageGravityState and requests GRAVITYCHANGESWITCH.BIN (name inferred). */
    static void Initialize();
    /* Calls DestroyStageGravityState (name inferred). */
    static void Finalize();
    /* Allocates the gadget and, when the allocation succeeds, constructs it under the Gadget root
     * (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and com id into the gadget and sets m_state to
     * STATE_NONE. The parameters are copied only when the owner's parameter size equals
     * sizeof(GravityChangeSwitchParams), 4 (SetAdapter::GetParams); otherwise they keep their
     * values (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's position with its rotation and moves the target
     * object to that position (name inferred). */
    void UpdateModelMatrix();
    /* Enters STATE_DISABLED when GetStageGravityDirection (the current gravity index, 0 without its
     * state object) returns the index in GRAVITY and STATE_ENABLED otherwise, unless the gadget is
     * already in that state (name inferred). */
    void UpdateState();
    /* Calls the model's DeleteAllModels; then, for STATE_ENABLED or STATE_DISABLED, passes 0 or 1
     * to the model's CreateModel, places the model, calls the model's EnableCollisionCallbacks or
     * DisableCollisionCallbacks and sets or clears Status::Enabled of the target. Stores the state
     * in every case (name inferred). */
    void SetState(State state);
    /* The model's collision callback: sets FLAG_TOUCHED in m_hitFlags when a player touches the
     * switch (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ GravityChangeSwitchParams m_params;
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ boost::shared_ptr<GadgetModelInfo> m_model; /* GRAVITYCHANGESWITCH.BIN */
    /* 0x44 */ boost::shared_ptr<Target> m_target;
    /* 0x4C */ State m_state; /* STATE_NONE after CopyFromOwner, then STATE_ENABLED/DISABLED */
    /* 0x50 */ BitSet32 m_hitFlags; /* Flag bits */
    /* 0x54 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x5C */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(GravityChangeSwitch, 0x60);

#endif
