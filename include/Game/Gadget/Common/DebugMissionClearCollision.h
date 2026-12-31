#ifndef GAME_GADGET_COMMON_DEBUGMISSIONCLEARCOLLISION_H
#define GAME_GADGET_COMMON_DEBUGMISSIONCLEARCOLLISION_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Mission/MissionType.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameter in the order of the descriptor's table. */
struct DebugMissionClearCollisionParams {
    /* The values of type (named after the parameter's label): the three of Mission::Type and this
     * one. */
    enum { TYPE_BOSS = Mission::Type::Count };

    /* 0x0 */ u32 type; /* the parameter "0:DK 1:NM 2:HR 3:BOSS" */
};
CHECK_SIZEOF(DebugMissionClearCollisionParams, 0x4);

/* DebugMissionClearCollision (class name from RTTI; the gadget's descriptor is
 * "DebugDebugMissionClearCollision"). Method names marked "(name inferred)" are not original. */
class DebugMissionClearCollision : public Gadget {
  public:
    DebugMissionClearCollision(Task *parent, SetAdapter *owner);
    virtual ~DebugMissionClearCollision();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize and Finalize are empty; Create spawns the
     * gadget under the Gadget root. */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and parameter into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Queues a debug sphere of the trigger radius and the four debug lines of an M, placed at the
     * gadget and turned about its y axis, in the colours of the type (name inferred). */
    void DrawDebugMarker();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ DebugMissionClearCollisionParams m_params;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(DebugMissionClearCollision, 0x40);

#endif
