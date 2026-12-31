#ifndef GAME_GADGET_CYBER_ELECKYUU_H
#define GAME_GADGET_CYBER_ELECKYUU_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/System/Render.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct RpClump;

/* ElecKyuu (class name from RTTI; the gadget's descriptor is "ELEC_KYUU"). Member and method names
 * are inferred. */
class ElecKyuu : public Gadget {
  public:
    ElecKyuu(Task *parent, SetAdapter *owner);
    virtual ~ElecKyuu();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize loads "DE0403KYUU1.DFF"; Finalize does
     * nothing. */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Turns the character info about its y axis by a third of a turn per unit of dt (name
     * inferred). */
    void Rotate(float dt);
    /* The draw layer's callback: when the sphere of radius 302.5 around the gadget is in view,
     * draws the clump 16 times at the gadget's position, turned about the y axis in steps of a
     * sixteenth of a turn from the gadget's y rotation (name inferred). */
    void OnDraw(RednerDrawArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<Render> m_layer;
    /* 0x38 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x40 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x48 */ RpClump *m_clump;
    /* Unclassified storage in the original 0x50-byte allocation; no accesses are identified. */
    /* 0x4C */ unsigned char field_0x4C[4];
};
CHECK_SIZEOF(ElecKyuu, 0x50);

#endif
