#ifndef GAME_GADGET_COMMON_DARKSPINENTRANCE_H
#define GAME_GADGET_COMMON_DARKSPINENTRANCE_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* DarkSpinEntrance (class name from RTTI; the gadget's descriptor is "DARKSPINENTRANCE"). It
 * creates a collision object for its character info and passes the gadget's "radius" parameter to
 * CreateCylinder and to the collision object's SetSize. Method names marked "(name inferred)" are
 * not original. */
class DarkSpinEntrance : public Gadget {
  public:
    DarkSpinEntrance(Task *parent, SetAdapter *owner);
    virtual ~DarkSpinEntrance();
    virtual void UpdateBody(float dt);
    virtual void UpdateDebug(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize and Finalize are empty; Create spawns the
     * gadget under the Gadget root. */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the character info and reads the radius
     * parameter (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Passes the radius, 0, 2.5 and -2 to the collision object's SetSize (name inferred). */
    void UpdateColli();
    /* Calls m_charCollision's DrawDebug, then draws a debug capsule that is turned like the
     * character info, with its centre half the radius behind it. The capsule's half length is half
     * the radius too, its own radius 1.25 (name inferred). */
    void DrawDebug();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x40 */ float m_radius; /* the "radius" parameter */
    /* Unclassified storage in the original 0x48-byte allocation; no accesses are identified. */
    /* 0x44 */ unsigned char field_0x44[4];
};
CHECK_SIZEOF(DarkSpinEntrance, 0x48);

#endif
