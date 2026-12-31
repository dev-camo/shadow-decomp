#ifndef GAME_GADGET_COMMON_JUMPBOARD_H
#define GAME_GADGET_COMMON_JUMPBOARD_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetUtility.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table. */
struct JumpBoardParams {
    JumpBoardParams() : level(0.0f), angle(0.0f), noControlTime(0.0f) {}

    /* 0x0 */ float level;         /* selects the launch speed */
    /* 0x4 */ float angle;         /* degrees */
    /* 0x8 */ float noControlTime; /* seconds the character cannot be controlled */
};
CHECK_SIZEOF(JumpBoardParams, 0xC);

namespace JumpBoard {

/* JumpBoard::JumpBoard (class name from RTTI; the gadget's descriptor is "JUMP_BOARD"): a board
 * that launches a character that touches its "col" node along a direction turned by the gadget's
 * rotation and angle, with a speed that the gadget's level selects (behaviour inferred). Member
 * and method names are inferred. */
class JumpBoard : public Gadget {
  public:
    JumpBoard(Task *parent, SetAdapter *owner);
    virtual ~JumpBoard();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests JUMPBOARD.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads position, rotation and parameters from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position with its rotation (name inferred). */
    void UpdateModelMatrix();
    /* The model's collision callback (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x48 */ JumpBoardParams m_params;
    /* Unclassified storage in the original 0x58-byte allocation; no accesses are identified. */
    /* 0x54 */ unsigned char field_0x54[4];
};
CHECK_SIZEOF(JumpBoard, 0x58);

} // namespace JumpBoard

#endif
