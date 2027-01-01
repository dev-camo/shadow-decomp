#ifndef GAME_GADGET_LAB_RESEARCHER_H
#define GAME_GADGET_LAB_RESEARCHER_H

#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* ResearcherCharInfo (class name from RTTI, with CharInfo and GadgetCharInfo as its bases): the
 * character info that the Researcher gadget creates for itself. It adds no members; it only
 * overrides CanRecover. */
class ResearcherCharInfo : public GadgetCharInfo {
  public:
    ResearcherCharInfo(Id id) : GadgetCharInfo(id) {}

    /* True: the gadget takes a RecoverCommand (see OnCommand). */
    virtual bool CanRecover() {
        return true;
    }
};
CHECK_SIZEOF_GC(ResearcherCharInfo, 0x6C);
CHECK_SIZEOF_PS2(ResearcherCharInfo, 0x90);

/* The word that the gadget parameter "Type 0:FaceUp 1:FaceDown" fills. */
struct ResearcherParams {
    /* Researcher::Type value (0:FaceUp, 1:FaceDown, from the parameter label). */
    /* 0x0 */ u32 type;
};
CHECK_SIZEOF(ResearcherParams, 0x4);

/* Researcher (class name from RTTI; the gadget's descriptor is "Researcher"): the RESEARCHER.BIN
 * model, set up for the type, with a mission target (GiMissionTarget::Create) above it. When its
 * character info receives a RecoverCommand while the gadget waits, it adds one to the count of the
 * hero mission (of the normal one when g_gameState.sequence.isHardMode is set) if there is one,
 * releases the mission target, requests MOTION_RECOVER of the type from the model and plays
 * SE_Z6052_GOODJOB; the gadget then waits half a unit of dt, fades the model out over two units and
 * finishes half a unit later (behaviour inferred). Method names marked "(name inferred)" are not
 * original; all member names are inferred. */
class Researcher : public Gadget {
  public:
    /* Placement posture types (names from parameter label "Type 0:FaceUp 1:FaceDown"). */
    enum Type { TYPE_FACE_UP = 0, TYPE_FACE_DOWN = 1 };

    /* Gadget states stored in m_state (names inferred from UpdateBody, ResetFromOwner, and
     * OnCommand; m_state stays s32 because the PS2 release SLUS-21261 accesses it as a four-byte
     * word at 0x622648, 0x622944, 0x622988, 0x6229DC, 0x622AB8, and 0x623008). */
    enum State {
        STATE_WAITING = 0,
        STATE_DELAY_FADE = 1,
        STATE_FADING_OUT = 2,
        STATE_WAIT_FINISH = 3
    };

    /* The numbers of the motions of A20401RESFACEUP.MTP and A20401RESFACEDOWN.MTP (names inferred;
     * in the files the second has the name of the first with "recov" behind it). */
    enum Motion { MOTION_LIE = 1, MOTION_RECOVER = 2 };

    Researcher(Task *parent, SetAdapter *owner);
    virtual ~Researcher();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests RESEARCHER.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and parameters and clears m_timer (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Sets up the model's entries for the type, passes the character info to the model together
     * with the type, places the model, creates m_particleCtrl and passes it to the model's part
     * callback GadgetUtility::AddPartToParticleCtrl (name inferred). */
    void SetupModel();
    /* Places the model at the character info's position, turned by its y rotation, and m_target at
     * that position (name inferred). */
    void UpdateModelMatrix();
    /* The character info's command handler (name inferred; the meaning of the ids is unknown). */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ boost::shared_ptr<Target> m_target;
    /* 0x50 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x58 */ ResearcherParams m_params;
    /* Current gadget state (State; see UpdateBody, ResetFromOwner, and OnCommand). */
    /* 0x5C */ s32 m_state;
    /* Counts down by dt in STATE_DELAY_FADE, STATE_FADING_OUT, and STATE_WAIT_FINISH. */
    /* 0x60 */ float m_timer;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(Researcher, 0x68);

#endif
