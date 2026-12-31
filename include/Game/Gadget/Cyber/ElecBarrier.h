#ifndef GAME_GADGET_CYBER_ELECBARRIER_H
#define GAME_GADGET_CYBER_ELECBARRIER_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "layout_check.h"

/* ElecBarrier (class name from RTTI; the gadget's descriptor is "ELEC_BARRIER"). Member names and
 * the names of the non-virtual methods are inferred from the code. */
class ElecBarrier : public Gadget {
  public:
    ElecBarrier(Task *parent, SetAdapter *owner);
    virtual ~ElecBarrier();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize loads "BARRIER.BIN"; Finalize does
     * nothing. */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, rotation, com id and barrier type from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position and rotation (name inferred). */
    void UpdateModelMatrix();

    /* The values of m_state (names inferred). */
    enum State { STATE_WAITING = 0, STATE_FADING = 1 };

    static const char *s_name;

    /* 0x30 */ s32 m_barrierType; /* the parameter "BarrierType" (0-2) */
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ GadgetModelInfo *m_model;
    /* 0x40 */ u8 m_comId;      /* the owner's com id (SetAdapter::GetComId) */
    /* 0x44 */ s32 m_modelType; /* the barrier type the model was set up for (inferred) */
    /* STATE_WAITING waits for the com id's state to become 1, STATE_FADING fades the barrier out
     * (inferred). */
    /* 0x48 */ State m_state;
    /* 0x4C */ float m_timer;
};
CHECK_SIZEOF(ElecBarrier, 0x50);

#endif
