#ifndef GAME_GADGET_ARK_FOOTINGBREAK_H
#define GAME_GADGET_ARK_FOOTINGBREAK_H

#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table (names from the table's strings). */
struct FootingBreakParams {
    /* 0x00 */ u32 type;          /* FootingBreak::Type ("Type 0:Burst 1:Hover") */
    /* 0x04 */ float waitSec;     /* "WaitSec" */
    /* 0x08 */ float hoverLength; /* "HoverLength point" */
    /* 0x0C */ float hoverSec;    /* "HoverSec" */
    /* 0x10 */ float moveLengthX; /* "MoveLengthX point" */
    /* 0x14 */ float moveLengthY; /* "MoveLengthY point" */
    /* 0x18 */ float moveLengthZ; /* "MoveLengthZ point" */
    /* 0x1C */ float moveSec;     /* "MoveSec" */
};
CHECK_SIZEOF(FootingBreakParams, 0x20);

/* FootingBreak (class name from RTTI; the gadget's descriptor has the same name). Member names and
 * the names of the non-virtual methods are inferred from the code. The gadget keeps two character
 * infos and two instances of FOOTINGBREAK.BIN (whose three models are Whole, Float and Left; the
 * motions WholeShakeMtn and FloatShakeMtn shake the first two): the first pair moves by the
 * parameter "MoveLength" and the second pair hovers where the gadget starts (behaviour
 * inferred). */
class FootingBreak : public Gadget {
  public:
    /* Parameter "Type 0:Burst 1:Hover" values (names from the descriptor label). */
    enum Type { TYPE_BURST = 0, TYPE_HOVER = 1 };

    /* m_state values (names inferred from UpdateBody, SetupModels and FOOTINGBREAK.BIN). */
    enum State {
        STATE_NONE = 0,
        /* Whole hovers until m_comId's switch is on. */
        STATE_HOVERING = 1,
        /* Whole hovers while counting m_timer up to WaitSec. */
        STATE_WAITING = 2,
        /* Whole plays WholeShakeMtn and SE_Z7061_SCAFFOLDOWN1_LP for 2 seconds. */
        STATE_SHAKING_WHOLE = 3,
        /* Float moves by MoveLength over MoveSec while Left hovers. */
        STATE_MOVING = 4,
        /* TYPE_BURST: Float plays FloatShakeMtn and SE_Z7061_SCAFFOLDOWN1_LP for 1 second while
         * Left hovers. */
        STATE_SHAKING_FLOAT = 5,
        /* TYPE_BURST: Float breaks into the pieces of A10603FOOTINGBREAKFLOAT_BRK.DFF (the
         * file's part FloatBrkMdl) while Left keeps hovering. */
        STATE_BROKEN = 6,
        /* TYPE_HOVER: both Float and Left keep hovering. */
        STATE_HOVERING_SPLIT = 7
    };

    FootingBreak(Task *parent, SetAdapter *owner);
    virtual ~FootingBreak();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests FOOTINGBREAK.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, rotation, com id and parameters from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Place each model at its character info's position and rotation (names inferred). */
    void UpdateModelMatrix();
    void UpdateModel2Matrix();
    /* Leaves the current state and enters state (name inferred). */
    void SetState(State state);
    /* Takes down the model parts of the previous state and sets up those of state (name
     * inferred). */
    void SetupModels(State previousState, State state);
    /* The command handlers of the two character infos (names inferred): a SetTransparentCommand
     * sets the transparency of the matching model. */
    void OnCommand(CharCommand &command);
    void OnCommand2(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ FootingBreakParams m_params;
    /* 0x50 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x58 */ boost::shared_ptr<GadgetCharInfo> m_charInfo2;
    /* 0x60 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x68 */ boost::shared_ptr<GadgetModelInfo> m_model2;
    /* 0x70 */ float m_alpha;  /* the last value of a SetTransparentCommand for m_model */
    /* 0x74 */ float m_alpha2; /* the same for m_model2 */
    /* 0x78 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x80 */ State m_state;
    /* 0x84 */ float m_timer;
    /* 0x88 */ Vector3 m_moveStart;
    /* 0x94 */ Vector3 m_moveDelta;
    /* 0xA0 */ float m_hoverTime;
    /* 0xA4 */ Vector3 m_hoverBase;
    /* 0xB0 */ float m_hoverTime2;
    /* 0xB4 */ Vector3 m_hoverBase2;
    /* 0xC0 */ u8 m_comId;
    /* 0xC4 */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF_GC(FootingBreak, 0xE0);
CHECK_SIZEOF_PS2(FootingBreak, 0x130);

#endif
