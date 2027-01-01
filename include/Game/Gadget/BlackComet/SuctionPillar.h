#ifndef GAME_GADGET_BLACKCOMET_SUCTIONPILLAR_H
#define GAME_GADGET_BLACKCOMET_SUCTIONPILLAR_H

#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace SuctionPillar {

/* SuctionPillar::SuctionPillar (class name from RTTI; the gadget's descriptor is "SUCTION PILLAR"):
 * a pillar that, once its character info receives a VacuumCommand, turns the switch of its com id
 * on (if it has one), makes the pads vibrate (GadgetUtility::StartLoopVibrationWithPos) and rises
 * along its local z axis to a fixed height, playing a sound while it moves and another when it
 * stops (behaviour inferred). Method names marked "(name inferred)" are not original; all member
 * names are inferred. */
class SuctionPillar : public Gadget {
  public:
    /* m_state values (names inferred from UpdateBody and ReadOwner). */
    enum State {
        /* Entered by ReadOwner; moves to STATE_ACTIVE on the first update. */
        STATE_START = 0,
        /* Waits for FLAG_TRIGGERED, then rises along local +z until reaching the rise limit. */
        STATE_ACTIVE = 1,
        /* The pillar has reached its rise limit and stopped. */
        STATE_STOPPED = 2
    };

    /* Bit indices in m_flags (name inferred from OnCommand and UpdateBody). */
    enum Flag {
        /* Set on the first VacuumCommand; starts and sustains the rise in STATE_ACTIVE. */
        FLAG_TRIGGERED = 0
    };

    SuctionPillar(Task *parent, SetAdapter *owner);
    virtual ~SuctionPillar();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests SUCTIONPILLAR.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and com id, keeps the position as the base of the rise
     * and resets the state, the flags and the rise (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position and rotation, and the two targets at fixed
     * offsets in the model's frame (name inferred). */
    void UpdateModelMatrix();
    /* The character info's command handler (name inferred): the first VacuumCommand sets
     * FLAG_TRIGGERED, which starts the rise. */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<Target> m_targets[2];
    /* 0x50 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x58 */ State m_state;
    /* 0x5C */ Vector3 m_basePosition; /* the owner's position, where the rise starts */
    /* 0x68 */ BitSet32 m_flags;       /* Flag bits */
    /* 0x6C */ float m_rise;           /* the distance risen so far */
    /* 0x70 */ s32 m_comId;            /* the owner's com id (SetAdapter::GetComId) */
    /* 0x74 */ boost::weak_ptr<Vibration::RequestHandle> m_vibration; /* while it rises */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(SuctionPillar, 0x80);
CHECK_SIZEOF_PS2(SuctionPillar, 0x90);

} // namespace SuctionPillar

#endif
