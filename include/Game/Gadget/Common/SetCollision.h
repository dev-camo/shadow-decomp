#ifndef GAME_GADGET_COMMON_SETCOLLISION_H
#define GAME_GADGET_COMMON_SETCOLLISION_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SetCollision {

/* The values of the "kind" parameter, named after the descriptor's labels. */
enum Kind {
    KIND_GUARD = 0,
    KIND_NOT_AVAILABLE = 1,
    KIND_START = 2,
    KIND_DAMAGE = 3,
    KIND_DEAD = 4,
    KIND_CHAOS_CONTROL_CANCEL_ON = 5,
    KIND_CHAOS_CONTROL_CANCEL_OFF = 6,
    KIND_CHAOS_CONTROL_STOP = 7,
    KIND_FLY_END = 8,
    KIND_LAUNCH_CONTINUE = 9,
    KIND_NO_INPUT = 10,
    KIND_GOAL = 11,
    KIND_OFF = 12
};

/* The values of the "form" parameter, named after the descriptor's labels. */
enum Form { FORM_SPHERE = 0, FORM_BOX = 1, FORM_CYLINDER = 2 };

/* The values of the "appear" parameter, after the descriptor's labels "Disappear", "Appear" and "No
 * Use". The switch is that of "Id". */
enum Appear {
    DISAPPEAR_ON_SWITCH = 0, /* active from the start until the switch is on */
    APPEAR_ON_SWITCH = 1,    /* active once the switch is on; its collision is off until then */
    APPEAR_NO_USE = 2        /* as APPEAR_ON_SWITCH, but its collision is on from the start */
};

/* The gadget parameters in the order of the descriptor's table (names from the table's strings
 * and value labels). The constructor stores the defaults the gadget starts with. */
struct SetCollisionParams {
    SetCollisionParams()
        : kind(KIND_GUARD), form(FORM_SPHERE), x(1.0f), y(1.0f), z(1.0f), id(0),
          appear(APPEAR_ON_SWITCH) {}

    /* 0x00 */ s32 kind; /* Kind */
    /* 0x04 */ s32 form; /* Form */
    /* 0x08 */ float x;  /* labelled "Radius" for a sphere or cylinder, "Width" for a box */
    /* 0x0C */ float y;  /* labelled "Height" for a box, empty otherwise */
    /* 0x10 */ float z;  /* labelled "Depth" for a box, "Height" for a cylinder, else empty */
    /* "Id": the com id whose switch UpdateBody reads and the "Start" and "Off" callbacks set */
    /* 0x14 */ s32 id;
    /* 0x18 */ s32 appear; /* Appear */
};
CHECK_SIZEOF(SetCollisionParams, 0x1C);

/* SetCollision::SetCollision (class name from RTTI; the gadget's descriptor is "SETCOLLISION"): a
 * collision object without a model, a sphere, box or cylinder by the parameter "form", sized by
 * "X", "Y" and "Z". The constructor copies the owner's parameter block (SetAdapter::GetParams, only
 * when its size is that of SetCollisionParams) before it creates the collision object. "kind" says
 * what the collision object does to those who touch it: it selects its flags and culling group, the
 * id of the character info and the collision callback (CreateCollision). For a "form" outside 0-2
 * no collision object is created, and m_charCollision is given an empty pointer, which
 * CreateCollision's SetSize call still uses.
 *
 * Each update first updates m_charCollision, when it is not null, whose callback can move the
 * gadget from STATE_ACTIVE to STATE_FINISHED before the state is read. STATE_WAIT_APPEAR ends once
 * the switch of "Id" is on (SwitchManager); the gadget then calls the collision object's Enable(-1)
 * when m_charCollision is not null. With APPEAR_ON_SWITCH the constructor has called the collision
 * object's Disable(-1). Behaviour inferred; method names marked "(name inferred)" are not
 * original. */
class SetCollision : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0,
        STATE_WAIT_APPEAR = 1, /* until the switch is on; skipped with DISAPPEAR_ON_SWITCH */
        STATE_ACTIVE = 2,      /* with DISAPPEAR_ON_SWITCH until the switch is on */
        STATE_FINISHED = 3     /* the next update deactivates the gadget and finishes the task */
    };

    SetCollision(Task *parent, SetAdapter *owner);
    virtual ~SetCollision();
    virtual void UpdateBody(float dt);
    /* Calls m_charCollision's DrawDebug when m_charCollision is not null. */
    virtual void UpdateDebug(float);
    /* Copies the owner's settings (CopyFromOwner) and, when "form" or "kind" changed, releases
     * m_charCollision and creates the collision object again; then passes "X", "Y", "Z" and -2 to
     * the collision object's SetSize when m_charCollision is not null. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the character info, when there is one, and
     * the parameters when the owner's parameter block has their size (SetAdapter::GetParams) (name
     * inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Creates the collision object of the parameter "form" with the flags of "kind", sets the id of
     * the character info, when there is one, to that of "kind"
     * (CharInfo::ID_CHAOS_CONTROL_CANCEL_ON to ID_NO_INPUT for the kinds of the same names, ID_NONE
     * for the others), wraps the collision object in a new GadgetCharCollision, binds the callback
     * of "kind" when it has one of those below and passes "X", "Y", "Z" and -2 to the collision
     * object's SetSize (name inferred). */
    void CreateCollision();
    /* The collision callback of KIND_NOT_AVAILABLE; it does nothing (name inferred). */
    void OnCollisionNotAvailable(ColliDetectArgs &args);
    /* The callback of KIND_START: in STATE_ACTIVE, when a player or NPC touches the collision
     * object, turns the switch of "Id" on and enters STATE_FINISHED (name inferred). */
    void OnCollisionStart(ColliDetectArgs &args);
    /* The callback of KIND_GOAL: in STATE_ACTIVE, when a player or NPC touches the collision
     * object, requests StageAction::Goal and enters STATE_FINISHED (name inferred). */
    void OnCollisionGoal(ColliDetectArgs &args);
    /* The callback of KIND_OFF: in STATE_ACTIVE, when a player or NPC touches the collision object,
     * turns the switch of "Id" off and enters STATE_FINISHED (name inferred). */
    void OnCollisionOff(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetCharCollision> m_charCollision; /* of the collision object */
    /* 0x40 */ SetCollisionParams m_params;
    /* 0x5C */ State m_state;
};
CHECK_SIZEOF(SetCollision, 0x60);

} // namespace SetCollision

#endif
