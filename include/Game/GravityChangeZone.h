#ifndef GAME_GRAVITYCHANGEZONE_H
#define GAME_GRAVITYCHANGEZONE_H

#include "Game/EffectElement.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/GadgetCharCollision.h"
#include "Game/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table. */
struct GravityChangeZoneParams {
    GravityChangeZoneParams() : gravity(0) {}

    /* 0x0 */ s32 gravity; /* GRAVITY: index into the six gravity directions */
};
CHECK_SIZEOF(GravityChangeZoneParams, 0x4);

/* GravityChangeZone (class name from RTTI). When fn_8015D2EC accepts a hit on the zone
 * model, the callback sets a flag. UpdateBody consumes the flag on its next check. It tries to
 * start effect 0xE if the previous effect has expired, asks SetStageGravityDirection to set the
 * gravity direction, sets the state of a nonzero com id to 1 and requests sound 0x773B.
 *
 * That update leaves m_state alone. Otherwise the gadget uses state 2 when GetStageGravityDirection
 * returns the configured index and state 1 when it differs. The gravity setter does nothing
 * without a gravity state object and the getter then returns 0. Behaviour, method names and
 * member names are inferred. */
class GravityChangeZone : public Gadget {
  public:
    GravityChangeZone(Task *parent, SetAdapter *owner);
    virtual ~GravityChangeZone();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Calls CreateStageGravityState and requests GRAVITYCHANGESWITCH.BIN and GRAVITYCHANGEZONE.BIN
     * (name inferred). */
    static void Initialize();
    /* Calls DestroyStageGravityState (name inferred). */
    static void Finalize();
    /* Creates the gadget under task root 11 (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation, parameters and com id into the gadget and clears
     * m_state (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places both models at the character info's position with its rotation (name inferred). */
    void UpdateModelMatrix();
    /* Enters state 2 when the stage's gravity direction is the one in GRAVITY and state 1
     * otherwise, unless the gadget is already in that state (name inferred). */
    void UpdateState();
    /* For state 1 or 2, passes 0 or 1 to the switch model's CreateModel, places the models and
     * clears or sets bit 1 of the zone model's flags; stores the state (name inferred). */
    void SetState(int state);
    /* Records an accepted hit in bit 0. Multiple hits can share one flag (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ GravityChangeZoneParams m_params;
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ boost::shared_ptr<GadgetModelInfo> m_switchModel; /* GRAVITYCHANGESWITCH.BIN */
    /* 0x44 */ boost::shared_ptr<GadgetModelInfo> m_zoneModel;   /* GRAVITYCHANGEZONE.BIN */
    /* 0x4C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_target;
    /* 0x54 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x5C */ s32 m_state; /* 0 after CopyFromOwner, then 1 or 2 (see SetState) */
    /* 0x60 */ UnkBitFlags_80014E04 m_hitFlags; /* bit 0 holds a pending hit */
    /* 0x64 */ u8 m_comId;                      /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(GravityChangeZone, 0x68);

#endif
