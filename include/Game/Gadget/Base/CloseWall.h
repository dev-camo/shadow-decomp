#ifndef GAME_GADGET_BASE_CLOSEWALL_H
#define GAME_GADGET_BASE_CLOSEWALL_H

#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace CloseWall {

/* The gadget parameters in the order of the descriptor's table (names from the table's strings).
 * The constructor stores the table's default values. */
struct SetCloseWallParams {
    SetCloseWallParams() : width(40.0f), speed(4.0f) {}

    /* 0x0 */ float width; /* twice the distance of each wall from the position at the start */
    /* 0x4 */ float speed; /* m_offset shrinks by speed times dt at each update while closing */
};
CHECK_SIZEOF(SetCloseWallParams, 0x8);

/* CloseWall::SetCloseWall (class name from RTTI; the gadget's descriptor is "CLOSE WALL"). Member
 * names and the names of the non-virtual methods are inferred from the code. */
class SetCloseWall : public Gadget {
  public:
    /* m_state values (names inferred from UpdateBody, ReadOwner and OnCommand). */
    enum State {
        STATE_START,   /* after construction or a reset */
        STATE_WAIT,    /* waiting for a RideCommand */
        STATE_CLOSING, /* moving the two walls towards m_position */
        STATE_CLOSED   /* stopped at s_closedOffset */
    };

    SetCloseWall(Task *parent, SetAdapter *owner);
    virtual ~SetCloseWall();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests CLOSEWALL.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, rotation and parameters from the owner, returns to STATE_START with the
     * walls half the width away from the position, and places both character infos there with the
     * gadget's rotation (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places each model at its character info's position, turned by its y rotation (name
     * inferred). */
    void UpdateModelMatrices();
    /* The command handler of both character infos: a RideCommand starts the closing once the gadget
     * is waiting (name inferred). */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo[2];
    /* 0x40 */ boost::shared_ptr<GadgetModelInfo> m_model[2];
    /* 0x50 */ SetCloseWallParams m_params;
    /* 0x58 */ State m_state;
    /* 0x5C */ Vector3 m_position;
    /* 0x68 */ Angle3 m_rotation;
    /* 0x74 */ float m_offset; /* the distance of each wall from m_position */
};
CHECK_SIZEOF_GC(SetCloseWall, 0x78);
CHECK_SIZEOF_PS2(SetCloseWall, 0x80);

} // namespace CloseWall

#endif
