#ifndef GAME_GADGET_COMMON_MISSIONCLEARCOLLISION_H
#define GAME_GADGET_COMMON_MISSIONCLEARCOLLISION_H

#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class GiMissionTarget;

/* The gadget parameters in the order of the descriptor's table. */
struct MissionClearCollisionParams {
    /* 0x0 */ u32 type;     /* the parameter "0:DK 1:NM 2:HR" */
    /* 0x4 */ float radius; /* the parameter "COLLI_RADIUS point" */
};
CHECK_SIZEOF(MissionClearCollisionParams, 0x8);

/* MissionClearCollision (class name from RTTI; the gadget's descriptor has the same name). Method
 * names marked "(name inferred)" are not original. */
class MissionClearCollision : public Gadget {
  public:
    MissionClearCollision(Task *parent, SetAdapter *owner);
    virtual ~MissionClearCollision();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize and Finalize are empty; Create spawns the
     * gadget under the Gadget root. */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and parameters into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Queues a debug sphere of the radius in the colour of the type (name inferred). */
    void DrawDebugRange();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ MissionClearCollisionParams m_params;
    /* 0x40 */ boost::shared_ptr<GiMissionTarget> m_missionTarget; /* not created for type 1 */
};
CHECK_SIZEOF(MissionClearCollision, 0x48);

#endif
