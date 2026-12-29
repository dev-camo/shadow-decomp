#ifndef GAME_GOALRING_H
#define GAME_GOALRING_H

#include "Game/EffectElement.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetCharCollision.h"
#include "Game/AudioLoopHandle.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace GoalRing {

/* GoalRing::GoalRing (class name from RTTI; the gadget's descriptor is "GOALRING"): a gadget, in
 * the namespace GoalRing, that shows the GOALRING.BIN model with a sound and two effects at the
 * owner's position. Its parameter "color" selects the model entry (CreateModel; inferred) and,
 * through a table of effect ids, a colour effect; colour 7 has no colour effect. When the model's
 * collision callback reports a character, it completes the goal mission
 * (MissionManager::CompleteGoalMission), calls the model's DisableCollisionCallbacks, stops the
 * sound and, unless the colour is 7, sets g_gameState.currentStage.goalTouched to 1 (behaviour
 * inferred). Method and member names are inferred. */
class GoalRing : public Gadget {
  public:
    GoalRing(Task *parent, SetAdapter *owner);
    virtual ~GoalRing();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests GOALRING.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and parameter "color" into the gadget (name
     * inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's position and passes that position to both
     * effects and, while the sound handle is set, to the sound (name inferred). */
    void UpdatePositions();
    /* The model's collision callback (name inferred). */
    void OnCollision(ColliDetectArgs &args);
    /* While there is a model: clears the active flag of the current colour effect and, when the
     * table has an effect for m_shownColor, starts the effect of color (name inferred; every
     * caller passes m_shownColor). */
    void SetColorEffect(int color);

    static const char *s_name;

    /* The colour of the colour effect; the constructor also passes it to CreateModel to select
     * the model entry (inferred). */
    /* 0x30 */ s32 m_shownColor;
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ boost::shared_ptr<GadgetModelInfo> m_model;              /* GOALRING.BIN */
    /* 0x44 */ s32 m_color;                                             /* the parameter "color" */
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effect; /* the common effect 0x8E */
    /* 0x50 */ boost::weak_ptr<Effect::System::EffectElement> m_colorEffect;
    /* 0x58 */ AudioLoopHandle m_sound; /* SE_SY13_GOALRING */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(GoalRing, 0x78);

} // namespace GoalRing

#endif
