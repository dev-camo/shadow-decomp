#ifndef GAME_GADGET_CYBER_ELECBOMB_H
#define GAME_GADGET_CYBER_ELECBOMB_H

#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* ElecBombData (class name from RTTI, derived from SetAdapterState): what the owner keeps of an
 * ElecBomb between its creations. The constructor stores ElecBomb::STATE_WAITING in the state when
 * it creates it and restores the state from it otherwise, and the bomb stores
 * ElecBomb::STATE_EXPLODED in it when it explodes (behaviour inferred). */
class ElecBombData : public SetAdapterState {
  public:
    /* Saved ElecBomb::State value (4-byte word in GameCube and PS2). */
    /* 0x04 */ s32 m_state;
};
CHECK_SIZEOF(ElecBombData, 0x8);

/* ElecBomb (class name from RTTI; the gadget's descriptor is "ELEC_BOMB"). Member names and the
 * names of the non-virtual methods are inferred from the code. */
class ElecBomb : public Gadget {
  public:
    ElecBomb(Task *parent, SetAdapter *owner);
    virtual ~ElecBomb();
    virtual void UpdateBody(float dt);
    /* Draws a debug sphere of radius 150 at the character info when there is a model (behaviour
     * inferred). */
    virtual void UpdateDebug(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize loads "ELECBOMB.BIN"; Finalize does
     * nothing. */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position and rotation from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position and y rotation, and the mission target 170
     * units above it (name inferred). */
    void UpdateModelMatrix();
    /* Whether the character info nearest to the bomb is at most 150 units away; if so, it passes
     * that character info and SCORE_ELEC_BOMB to AddScore first (name and behaviour inferred). */
    bool IsCharacterNear();

    /* The values of m_state (names inferred). */
    enum State { STATE_WAITING = 0, STATE_EXPLODING = 1, STATE_EXPLODED = 2 };

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ GadgetModelInfo *m_model;
    /* Unclassified storage; no accesses are identified. */
    /* 0x3C */ u8 field_0x3C[4];
    /* STATE_WAITING waits for a character to come near, STATE_EXPLODING explodes and STATE_EXPLODED
     * has exploded (inferred). */
    /* 0x40 */ State m_state;
    /* 0x44 */ boost::shared_ptr<CharInfo> field_0x44; /* only constructed and destroyed here */
    /* 0x4C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x54 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* Unclassified storage in the original 0x60-byte allocation; no accesses are identified. */
    /* 0x5C */ u8 field_0x5C[4];
};
CHECK_SIZEOF(ElecBomb, 0x60);

#endif
