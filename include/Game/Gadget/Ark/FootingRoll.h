#ifndef GAME_GADGET_ARK_FOOTINGROLL_H
#define GAME_GADGET_ARK_FOOTINGROLL_H

#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table (names from the table's strings).
 * ReadOwner converts the two angles from degrees to radians. */
struct FootingRollParams {
    /* 0x00 */ u32 model;          /* "Model 0:Small 1:Large" (FootingRoll::Model values) */
    /* 0x04 */ float moveLengthX;  /* "MoveLengthX point" */
    /* 0x08 */ float moveLengthY;  /* "MoveLengthY point" */
    /* 0x0C */ float moveLengthZ;  /* "MoveLengthZ point" */
    /* 0x10 */ float moveSec;      /* "MoveSec" */
    /* 0x14 */ float movePauseSec; /* "MovePauseSec" */
    /* 0x18 */ s32 rotType;        /* "RotType 0:OneWay 1:RT" (FootingRoll::RotType values) */
    /* 0x1C */ s32 rotAxis;        /* "RotAxis 0:X 1:Y 2:Z" (FootingRoll::RotAxis values) */
    /* 0x20 */ float rotSpd;       /* "RotSpd deg/sec" */
    /* 0x24 */ float rotMax;       /* "RotMax(RT Only) deg" */
};
CHECK_SIZEOF(FootingRollParams, 0x28);

/* FootingRoll (class name from RTTI; the gadget's descriptor has the same name). Member names and
 * the names of the non-virtual methods are inferred from the code. Once the state of its com id
 * becomes 1 (or at once without a com id), the footing moves back and forth by "MoveLength",
 * pausing at each end, while it turns about one of its axes, either all the way round
 * (ROT_TYPE_ONE_WAY) or to and fro within "RotMax" (ROT_TYPE_RT) (behaviour inferred). */
class FootingRoll : public Gadget {
  public:
    /* Parameter values (names from s_paramInfo labels: "Model 0:Small 1:Large",
     * "RotType 0:OneWay 1:RT", "RotAxis 0:X 1:Y 2:Z"). */
    enum Model { MODEL_SMALL = 0, MODEL_LARGE = 1 };
    enum RotType { ROT_TYPE_ONE_WAY = 0, ROT_TYPE_RT = 1 };
    enum RotAxis { ROT_AXIS_X = 0, ROT_AXIS_Y = 1, ROT_AXIS_Z = 2 };

    /* The names of the three enumerations are inferred from UpdateBody. */
    enum State { STATE_WAITING = 0, STATE_ACTIVE = 1 };
    enum MovePhase { MOVE_PHASE_MOVING = 0, MOVE_PHASE_PAUSED = 1 };
    enum Direction { DIRECTION_FORWARD = 0, DIRECTION_BACK = 1 };

    FootingRoll(Task *parent, SetAdapter *owner);
    virtual ~FootingRoll();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests FOOTINGROLL.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, rotation, parameters and com id from the owner and restarts the
     * movement and the turn (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Sets the character info's rotation to the owner's rotation turned by m_angle about the axis
     * "RotAxis", then places the model at the character info's position with that rotation (name
     * inferred). */
    void UpdateModelMatrix();
    /* The command handler of the character info (name inferred): for a SetTransparentCommand it
     * passes the alpha to the model's SetOpacity when it is below 1 and calls the model's
     * ResetOpacity otherwise. */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ FootingRollParams m_params;
    /* 0x58 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x60 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x68 */ State m_state;
    /* 0x6C */ MovePhase m_movePhase;
    /* 0x70 */ float m_moveTimer;
    /* 0x74 */ Direction m_moveDirection;
    /* 0x78 */ Direction m_turnDirection; /* used when RotType is ROT_TYPE_RT */
    /* 0x7C */ float m_angle;             /* radians about the axis "RotAxis" */
    /* 0x80 */ u8 m_comId;
};
CHECK_SIZEOF_GC(FootingRoll, 0x88);
CHECK_SIZEOF_PS2(FootingRoll, 0x80);

#endif
