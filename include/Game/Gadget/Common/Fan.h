#ifndef GAME_GADGET_COMMON_FAN_H
#define GAME_GADGET_COMMON_FAN_H

#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

struct _stMtnPlayWork;

namespace Fan {

/* The gadget parameters in the order of the descriptor's table (names from the table's strings and
 * value labels). The constructor stores the defaults the gadget starts with. */
struct FanParams {
    /* The values of type and form, named after the table's labels "type : UpperWay" and
     * "type : SideWay", "form : Cylinder" and "form : Box". */
    enum Type { TYPE_UPPER_WAY = 0, TYPE_SIDE_WAY = 1 };
    enum Form { FORM_CYLINDER = 0, FORM_BOX = 1 };

    FanParams()
        : type(TYPE_UPPER_WAY), form(FORM_CYLINDER), x(10.0f), y(10.0f), z(10.0f), power(10.0f),
          secActive(-1.0f), secNegative(-1.0f), disp(1), id(-1) {}

    /* 0x00 */ s32 type; /* Type */
    /* 0x04 */ s32 form; /* Form */
    /* 0x08 */ float x;  /* labelled "radius" for a cylinder and "width" for a box */
    /* 0x0C */ float y;  /* labelled "Not in use" for a cylinder and "height" for a box */
    /* 0x10 */ float z;  /* labelled "height" for a cylinder and "depth" for a box */
    /* 0x14 */ float power;
    /* 0x18 */ float secActive;   /* "sec_active" */
    /* 0x1C */ float secNegative; /* "sec_negative" */
    /* 0x20 */ s32 disp;          /* 0 hides the model, other values show it */
    /* 0x24 */ s32 id;            /* "Id": the com id of its switch, or a negative value for none */
};
CHECK_SIZEOF(FanParams, 0x28);

/* Fan::Fan (class name from RTTI; the gadget's descriptors are "FAN" and "FAN STAGE"). The fan runs
 * while its switch is on, or always when it has none; when "sec_active" and "sec_negative" are both
 * positive it also alternates between running and stopped on its timer. While it runs it starts an
 * effect, speeds its motion up and requests a sound, and blows the character infos its collision
 * object touches; while it is stopped it ends the effect and slows the motion down (behaviour
 * inferred). Member and method names are inferred. */
class Fan : public Gadget {
  public:
    /* The values of m_state (names inferred). Nothing stores the unused ones. */
    enum State {
        STATE_START = 0,  /* after construction or a reset, until the next update */
        STATE_ACTIVE = 1, /* also while the fan is stopped (see FLAG_RUNNING) */
        STATE_UNUSED_2 = 2,
        STATE_UNUSED_3 = 3
    };

    /* Flag bits (names inferred). Nothing uses bit 1. */
    enum Flag {
        FLAG_BLOWING = 0, /* the fan has blown a character info in this frame */
        FLAG_RUNNING = 2,
        FLAG_ALTERNATING = 3, /* m_timer switches between running and stopped */
        /* The sound is played without a position: for a sideways fan in stage 501. */
        FLAG_SOUND_WITHOUT_POSITION = 4
    };

    /* modelKey is passed to CreateGadgetModelInfo with the model's file name: the stage's gadget
     * file for "FAN STAGE", the common one for "FAN". */
    Fan(Task *parent, SetAdapter *owner, ResourceKey modelKey);
    virtual ~Fan();
    virtual void UpdateBody(float dt);
    /* Calls m_charCollision's DrawDebug when m_charCollision is not null. */
    virtual void UpdateDebug(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Create the gadget under the Gadget root for the "FAN" and "FAN STAGE" descriptors (names
     * inferred). */
    static void Create(SetAdapter *owner);
    static void CreateStage(SetAdapter *owner);
    /* Both request FAN.BIN (names inferred). */
    static void Initialize();
    static void InitializeStage();
    /* The descriptors' unload hooks; do nothing (names inferred). */
    static void Finalize();
    static void FinalizeStage();

    /* Copies the owner's position, rotation and parameters, restarts the timer and the motion
     * speed, and sets the flag bits from the parameters (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model, and the effect when there is one, at the character info (name inferred). */
    void UpdateModelMatrix();
    /* Creates the collision object of the parameter "form", wraps it in m_charCollision and binds
     * OnCollision (name inferred). */
    void CreateColli();
    /* Follows the switch, starts or ends the effect, spins the motion up or down, and switches
     * between running and stopped when the timer runs out (name inferred). */
    void UpdateRunning(float dt);
    /* Whether position lies within the range of the parameter "form" around center, with a margin
     * of 7.5, after both lose their y components: for a cylinder the distance is tested against
     * "X", for a box the x and z of the offset in the fan's frame against "X" and "Z" (name
     * inferred). The vectors are not const: with const pointers the compiler orders their loads
     * differently from the original. */
    bool IsInRange(Vector3 *position, Vector3 *center);
    /* The collision callback of m_charCollision (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model; /* FAN.BIN */
    /* 0x40 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x48 */ boost::weak_ptr<CharInfo> m_target; /* the character info the fan put in a stream */
    /* 0x50 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x58 */ boost::weak_ptr<_stMtnPlayWork> m_motion;
    /* 0x60 */ FanParams m_params;
    /* 0x88 */ State m_state;
    /* 0x8C */ float m_timer; /* the time left of the current running or stopped phase */
    /* Grows by 0.01 at each update while the fan has a motion and is then added to m_speed while
     * the fan runs or taken from it while it is stopped; zeroed by CopyFromOwner and when the fan
     * switches between running and stopped. */
    /* 0x90 */ float m_speedStep;
    /* 0x94 */ float m_speed;    /* the motion's frame speed, from 0 to 1 */
    /* 0x98 */ BitSet32 m_flags; /* Flag bits */
    /* Unclassified storage in the original 0xA0-byte allocation; no accesses are identified. */
    /* 0x9C */ unsigned char field_0x9C[4];
};
CHECK_SIZEOF(Fan, 0xA0);

} // namespace Fan

#endif
