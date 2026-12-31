#ifndef GAME_GADGET_CYBER_ELECBLOCK_H
#define GAME_GADGET_CYBER_ELECBLOCK_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/CharInfo.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the ELEC_BIGBLOCK descriptor's table, whose entry names
 * give the member names. SetAdapter::GetParams reads them from the owner. */
struct ElecBlockParams {
    /* 0x00 */ s32 blockType; /* 0 to 9; the model entry id passed to CreateModel */
    /* 0x04 */ float scaleX;
    /* 0x08 */ float scaleY;
    /* 0x0C */ float scaleZ;
    /* 0x10 */ float searchRange;
    /* 0x14 */ float initialY;
    /* 0x18 */ s32 collisionFlag; /* 0 FALSE, 1 TRUE */
};
CHECK_SIZEOF(ElecBlockParams, 0x1C);

/* ElecBlock (class name from RTTI; the gadget's descriptor is "ELEC_BIGBLOCK"): a block of the
 * BIGBLOCK.BIN model that starts "Initial Y" above or below its position and, once the nearest
 * character info comes within its search range, accelerates back to its position and stops there
 * (behaviour inferred). Method names marked "(name inferred)" are not original. */
class ElecBlock : public Gadget {
  public:
    /* The values of m_state (names inferred, the words as in ElecFireWall). Nothing in this unit
     * stores STATE_SETTLING and STATE_UNUSED_4. */
    enum State {
        STATE_WAITING = 0,  /* until a character info comes into range */
        STATE_MOVING = 1,   /* accelerates to the position */
        STATE_SETTLING = 2, /* eases m_height to 0 with Integrate */
        STATE_AT_REST = 3,
        STATE_UNUSED_4 = 4
    };

    ElecBlock(Task *parent, SetAdapter *owner);
    virtual ~ElecBlock();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the block under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests BIGBLOCK.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and parameters into the block (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's position raised by m_height, turned by its yaw
     * and scaled by the parameters (name inferred). */
    void UpdateModelMatrix();
    /* Advances a position and a velocity by duration under a constant acceleration and a drag
     * coefficient, as IntegrateMotion does for vectors (name inferred). */
    void Integrate(float *position, float *velocity, float acceleration, float drag,
                   float duration);
    /* True when the nearest character info is within the search range (name inferred). */
    bool IsCharInfoInRange();
    /* Gives the model's collision box its size, the half extents at scale 1 times the "Scale"
     * parameters, and moves it down by half its height (name inferred). */
    void ApplyScale();

    static const char *s_name;

    /* 0x30 */ ElecBlockParams m_params;
    /* 0x4C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x54 */ GadgetModelInfo *m_model;
    /* 0x58 */ s32 m_loadedBlockType; /* the block type the model was set up with */
    /* 0x5C */ State m_state;
    /* 0x60 */ float m_height; /* offset above the position; starts at m_params.initialY */
    /* 0x64 */ float m_speed;  /* rate of change of m_height (inferred) */
    /* 0x68 */ boost::shared_ptr<CharInfo> field_0x68; /* only constructed and destroyed */
};
CHECK_SIZEOF(ElecBlock, 0x70);

#endif
