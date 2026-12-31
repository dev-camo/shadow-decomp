#ifndef GAME_GADGET_CITY_BREAKROAD_H
#define GAME_GADGET_CITY_BREAKROAD_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* BreakRoad (class name from RTTI): the gadget type FALL_HIWAY. Member and method names are
 * inferred (the virtual methods use Gadget's inferred names). */
class BreakRoad : public Gadget {
  public:
    /* State values (names inferred from UpdateBody and OnDamage). */
    enum State {
        STATE_WAIT = 0,
        /* Switch started the animated fall model and motion; next update starts particles and
         * sound. */
        STATE_START_BREAK = 1,
        /* Breaking; counts m_timer to 0.5 s before disabling collision. */
        STATE_BREAKING = 2,
        /* Waiting for the fall motion's work flag 3 before deactivating and finishing. */
        STATE_WAIT_MOTION_END = 3
    };

    BreakRoad(Task *parent, SetAdapter *owner);
    virtual ~BreakRoad();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests BREAKROAD.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Allocates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation (keeping only the rotation about the y axis), the
     * road type parameter and the com id (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position, turned about the y axis (name
     * inferred). */
    void UpdateModelMatrix();
    /* The attack object's callback (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* The parameter "Road Type", copied as a 4-byte block from the owner's parameters, so it
     * stays a 4-byte int on every host. */
    /* 0x30 */ int m_roadType;
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* Owned. The destructor, UpdateModelMatrix, ResetFromOwner and the start of UpdateBody test it
     * for null; the constructor, the state code in UpdateBody and OnDamage assume the allocation
     * succeeded. */
    /* 0x3C */ GadgetModelInfo *m_model;
    /* 0x40 */ State m_state;
    /* 0x44 */ u8 m_comId;      /* the owner's com id (SetAdapter::GetComId) */
    /* 0x48 */ float m_timer;   /* the time spent in STATE_BREAKING */
    /* 0x4C */ int m_modelType; /* the road type the model was set up for */
    /* Created in STATE_START_BREAK, after the switch starts the motion; an accepted attack skips
     * STATE_START_BREAK and leaves it unset. Used without a null test (CreateGadgetParticleCtrl is
     * assumed to succeed). */
    /* 0x50 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
};
CHECK_SIZEOF(BreakRoad, 0x58);

#endif
