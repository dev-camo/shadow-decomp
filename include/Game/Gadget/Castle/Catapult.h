#ifndef GAME_GADGET_CASTLE_CATAPULT_H
#define GAME_GADGET_CASTLE_CATAPULT_H

#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Catapult {

/* The gadget parameters in the order of the descriptor's table (names from the table's strings).
 * The constructor clears them before reading them from the owner. */
struct CatapultParams {
    CatapultParams() : model(0), level(0.0f), noControlTime(0.0f), x(0.0f), y(0.0f), z(0.0f) {}

    /* 0x00 */ s32 model;           /* the model entry to show */
    /* 0x04 */ float level;         /* selects the launch speed */
    /* 0x08 */ float noControlTime; /* seconds the launched character cannot be controlled */
    /* 0x0C */ float x;             /* degrees */
    /* 0x10 */ float y;             /* degrees; no code here reads it */
    /* 0x14 */ float z;             /* degrees */
};
CHECK_SIZEOF(CatapultParams, 0x18);

/* Catapult::Catapult (class name from RTTI; the gadget's descriptor is "CATAPULT"): shows the
 * CATAPULT.BIN model entry that the parameter "model" selects. A RideCommand sets FLAG_RIDDEN and
 * plays SE_Z5072_CATAPULT1 at the character info; a LeaveCommand then clears that bit and enters
 * STATE_RISING for 1.5 seconds (see OnCommand), and a UseCommand, accepted only in STATE_RIDDEN
 * with FLAG_RIDDEN set, records the character that uses the catapult and sets FLAG_LAUNCH; the next
 * update then launches that character, if its weak pointer still locks, along the y axis turned by
 * the character info's rotations and the parameters X and Z, with a speed that the parameter
 * "level" selects (behaviour inferred). Member names and the names of the non-virtual methods are
 * inferred. */
class Catapult : public Gadget {
  public:
    /* The values of m_state (names inferred from the motions that the states play). */
    enum State {
        STATE_START = 0,  /* after construction, a reset or STATE_RISING, until the next update */
        STATE_READY = 1,  /* waits for a RideCommand */
        STATE_RIDDEN = 2, /* a character stands on the catapult and has pressed it down */
        STATE_RISING = 3  /* until m_timer has run out; a RideCommand is accepted as well */
    };

    /* The numbers of the motions of JG0301CATAPULTLG.MTP and JG0301CATAPULTSM.MTP, with their names
     * in those files. */
    enum Motion { MOTION_DOWN = 1, MOTION_UP = 2 };

    /* Flag bits (names inferred). */
    enum Flag {
        FLAG_LAUNCH = 0, /* the next update launches m_user */
        FLAG_RIDDEN = 1  /* from a RideCommand to the LeaveCommand or UseCommand */
    };

    Catapult(Task *parent, SetAdapter *owner);
    virtual ~Catapult();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests CATAPULT.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, rotation and parameters from the owner and returns to STATE_START (name
     * inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info, turned about the y axis by the character info's
     * rotation (name inferred). */
    void UpdateModelMatrix();
    /* The character info's command handler (name inferred). In STATE_READY or STATE_RISING a
     * RideCommand sets FLAG_RIDDEN, enters STATE_RIDDEN, passes m_modelIndex and 1 to the model's
     * RequestMotion, sets the character info's id to ID_CATAPULT_RIDDEN and plays
     * SE_Z5072_CATAPULT1 at the character info. In STATE_RIDDEN with FLAG_RIDDEN set, a
     * LeaveCommand enters STATE_RISING for 1.5 seconds, calls the model's EnableCollisionCallbacks
     * and passes m_modelIndex and 2 to its RequestMotion, and a UseCommand records its user and
     * sets FLAG_LAUNCH; both clear FLAG_RIDDEN and set the id back to ID_CATAPULT, and the
     * UseCommand plays SE_Z5073_CATAPULT2. */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::weak_ptr<CharInfo> m_user; /* the user of the last UseCommand */
    /* 0x48 */ s32 m_modelIndex; /* the entry identifier passed to the model lookup */
    /* 0x4C */ CatapultParams m_params;
    /* 0x64 */ State m_state;
    /* 0x68 */ float m_timer;    /* the seconds left in STATE_RISING */
    /* 0x6C */ BitSet32 m_flags; /* Flag bits */
};
CHECK_SIZEOF(Catapult, 0x70);

} // namespace Catapult

#endif
