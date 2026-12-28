#ifndef GAME_RESEARCHER_H
#define GAME_RESEARCHER_H

#include "Game/CharCommand.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/Target.h"
#include "Game/GiMissionTarget.h"
#include "Game/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* ResearcherCharInfo (class name from RTTI, with CharInfo and GadgetCharInfo as its bases): the
 * character info that the Researcher gadget creates for itself. It adds no members; it only
 * overrides CanRecover. */
class ResearcherCharInfo : public GadgetCharInfo {
  public:
    ResearcherCharInfo(Id id) : GadgetCharInfo(id) {}

    /* True: the gadget takes a RecoverCommand (id 16, see OnCommand). */
    virtual bool CanRecover() {
        return true;
    }
};
CHECK_SIZEOF(ResearcherCharInfo, 0x6C);

/* The word that the gadget parameter "Type 0:FaceUp 1:FaceDown" fills. */
struct ResearcherParams {
    /* 0x0 */ u32 type; /* 0 face up, 1 face down (from the parameter's label) */
};
CHECK_SIZEOF(ResearcherParams, 0x4);

/* Researcher (class name from RTTI; the gadget's descriptor is "Researcher"): the RESEARCHER.BIN
 * model, set up for the type, with a mission target (GiMissionTarget::Create) above it. When its
 * character info receives command id 16 while the gadget waits, it adds one to the count of the
 * hero mission (of the normal one when g_gameState.sequence.isHardMode is set) if there is one,
 * releases the mission target, requests motion 2 of the type from the model and plays sound 0x7634;
 * the gadget then waits half a unit of dt, fades the model out over two units and finishes half a
 * unit later (behaviour inferred). Method names marked "(name inferred)" are not original; all
 * member names are inferred. */
class Researcher : public Gadget {
  public:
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
     * callback AddPartToParticleCtrl (name inferred). */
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
    /* 0 waiting for the command, 1 after it, 2 fading out, 3 faded out (inferred). */
    /* 0x5C */ s32 m_state;
    /* 0x60 */ float m_timer; /* counts down by dt in states 1 to 3 */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(Researcher, 0x68);

#endif
