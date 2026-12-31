#ifndef GAME_GADGET_ARK_GRAVITYCHANGEZONE_H
#define GAME_GADGET_ARK_GRAVITYCHANGEZONE_H

#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table. */
struct GravityChangeZoneParams {
    GravityChangeZoneParams() : gravity(0) {}

    /* 0x0 */ s32 gravity; /* GRAVITY: index into the six gravity directions */
};
CHECK_SIZEOF(GravityChangeZoneParams, 0x4);

/* GravityChangeZone (class name from RTTI). When a player touches the zone model, the callback sets
 * FLAG_TOUCHED. UpdateBody consumes it on its next check. It tries to start
 * STAGE_EFFECT_GRAVITY_HIT if the previous effect has expired, asks SetStageGravityDirection to set
 * the gravity direction, sets the state of a nonzero com id to 1 and requests
 * SE_Z7059_CHANGEGRAVITY.
 *
 * That update leaves m_state alone. Otherwise the gadget uses STATE_DISABLED when
 * GetStageGravityDirection returns the configured index and STATE_ENABLED when it differs (the
 * switch model uses GRAVITYCHANGESWITCH.BIN, whose models are SwitchEnable and SwitchDisable). The
 * gravity setter does nothing without a gravity state object and the getter then returns 0.
 * Behaviour, method names and member names are inferred. */
class GravityChangeZone : public Gadget {
  public:
    /* m_state values (names inferred from UpdateState, SetState and GRAVITYCHANGESWITCH.BIN). */
    enum State { STATE_NONE = 0, STATE_ENABLED = 1, STATE_DISABLED = 2 };

    /* m_hitFlags bits (name inferred from OnCollision and UpdateBody). */
    enum Flag {
        /* Set by OnCollision when a player touches the zone; cleared by UpdateBody. */
        FLAG_TOUCHED = 0
    };

    GravityChangeZone(Task *parent, SetAdapter *owner);
    virtual ~GravityChangeZone();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Calls CreateStageGravityState and requests GRAVITYCHANGESWITCH.BIN and GRAVITYCHANGEZONE.BIN
     * (name inferred). */
    static void Initialize();
    /* Calls DestroyStageGravityState (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation, parameters and com id into the gadget and sets m_state
     * to STATE_NONE (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places both models at the character info's position with its rotation (name inferred). */
    void UpdateModelMatrix();
    /* Enters STATE_DISABLED when the stage's gravity direction is the one in GRAVITY and
     * STATE_ENABLED otherwise, unless the gadget is already in that state (name inferred). */
    void UpdateState();
    /* For STATE_ENABLED or STATE_DISABLED, passes 0 or 1 to the switch model's CreateModel, places
     * the models and enables or disables the zone model's collision callbacks; stores the state
     * (name inferred). */
    void SetState(State state);
    /* Records an accepted hit in FLAG_TOUCHED. Multiple hits can share one flag (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ GravityChangeZoneParams m_params;
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ boost::shared_ptr<GadgetModelInfo> m_switchModel; /* GRAVITYCHANGESWITCH.BIN */
    /* 0x44 */ boost::shared_ptr<GadgetModelInfo> m_zoneModel;   /* GRAVITYCHANGEZONE.BIN */
    /* 0x4C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x54 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x5C */ State m_state; /* STATE_NONE after CopyFromOwner, then STATE_ENABLED/DISABLED */
    /* 0x60 */ BitSet32 m_hitFlags; /* Flag bits */
    /* 0x64 */ u8 m_comId;          /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(GravityChangeZone, 0x68);

#endif
