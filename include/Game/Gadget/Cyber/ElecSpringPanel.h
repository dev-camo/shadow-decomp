#ifndef GAME_GADGET_CYBER_ELECSPRINGPANEL_H
#define GAME_GADGET_CYBER_ELECSPRINGPANEL_H

#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table (names from the table's strings).
 * SetAdapter::GetParams copies them from the owner only when the owner's parameter size is 8
 * (compare at 0x800C9DD4, USA (GUPE8P)). The constructor stores no defaults, so they stay
 * uninitialised when that first copy is skipped. */
struct SpringPanelParams {
    /* 0x0 */ float level;         /* selects the launch speed; parameter range 0 to 15 */
    /* 0x4 */ float noControlTime; /* seconds the character cannot be controlled */
};
CHECK_SIZEOF(SpringPanelParams, 0x8);

/* SpringPanel (class name from RTTI; the gadget's descriptor is "ELEC_SPRING"): a spring of the
 * SPRINGPANEL.BIN model. Each player that touches the model is sent commands that take its control
 * for a time, place it at m_position, give it the panel's y rotation and launch it along the
 * panel's y axis turned by its x and z rotations, with a speed that the parameter "level" selects.
 * The colour of its "mat" part cycles with the fractional part of a global float (behaviour
 * inferred). A BindCommand sent to its character info clears Status::Enabled of the Target, a
 * ReleaseCommand sets it. Member names, the names of the non-virtual methods and the parameters'
 * pointer and reference spellings are inferred. */
class SpringPanel : public Gadget {
  public:
    SpringPanel(Task *parent, SetAdapter *owner);
    virtual ~SpringPanel();
    virtual void UpdateBody(float dt);
    /* Updates the colour of the "mat" part; the argument is not used (behaviour inferred). */
    virtual void UpdateDebug(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests SPRINGPANEL.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and its rotation (converted to radians) into the character
     * info, and the owner's parameters into m_params only when the owner's parameter size is 8
     * (SetAdapter::GetParams); otherwise m_params keeps its values (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When the model pointer is non-null: places the model at the character info's position,
     * turned by its x and z rotations, sets m_position to (0, 20, 0) in that frame and, when the
     * Target pointer is non-null, places the Target there. Without a model nothing is updated
     * (name inferred). */
    void UpdateModelMatrix();
    /* Sets the colour of the model's "mat" part from t, g_gameState.clock.stageTime minus
     * its integer part (truncated toward zero): below 0.5 it fades from s_cycleColor0 to
     * s_cycleColor1, otherwise below 0.8333333f from s_cycleColor1 to s_cycleColor2, otherwise
     * below 1 from s_cycleColor2 back to s_cycleColor0. Any t below 0.5 takes the first branch: a
     * negative non-integer float gives a negative t, a negative integer gives 0, and a float below
     * the int range converts to the lowest int (0x80159380), which leaves t negative. A t of 1 or
     * more (a float above the int range) or a NaN takes none and leaves the colour unchanged.
     * Neither the model pointer nor the part's state is tested for null (name inferred). */
    void UpdateColor();
    /* The command handler of the character info: a BindCommand clears Status::Enabled of the Target
     * and a ReleaseCommand sets it (name inferred). */
    void OnCommand(CharCommand &command);
    /* The model's collision callback: launches the players that touch the panel (LaunchChar), then
     * calls the model's DisableCollisionCallbacks with 1.0 when it launched one and the model
     * pointer is non-null (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ Vector3 m_position; /* (0, 20, 0) in the model's frame */
    /* 0x3C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x44 */ GadgetModelInfo *m_model;
    /* 0x48 */ SpringPanelParams m_params;
    /* 0x50 */ boost::shared_ptr<Target> m_target;
};
CHECK_SIZEOF_GC(SpringPanel, 0x58);
CHECK_SIZEOF_PS2(SpringPanel, 0x60);

#endif
