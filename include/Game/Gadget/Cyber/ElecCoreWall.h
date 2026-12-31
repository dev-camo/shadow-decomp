#ifndef GAME_GADGET_CYBER_ELECCOREWALL_H
#define GAME_GADGET_CYBER_ELECCOREWALL_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/System/Render.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpClump;

/* ElecCoreWall (class name from RTTI; the gadget's descriptor is "ELEC_COREWALL"). Member names and
 * the names of the non-virtual methods are inferred from the code. */
class ElecCoreWall : public Gadget {
  public:
    ElecCoreWall(Task *parent, SetAdapter *owner);
    virtual ~ElecCoreWall();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize loads the six "DE0403COREWALL*" model and
     * delta-morph files; Finalize does nothing. */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the gadget (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* The draw layer's callback: when the sphere of radius 1000 around the gadget is in view, draws
     * copies of the clumps turned about the y axis in steps of a 32nd of a turn: the 11 and 21
     * clumps with every delta morph target weight set to the timer while it is below 0.76666665,
     * the 12 and 22 clumps from then on, and nothing while the timer is negative (name
     * inferred). */
    void OnDraw(RednerDrawArgs &args);
    /* The collision callback of m_charCollision: sets the state to STATE_FORWARD when a character
     * info is among the hits (name inferred). */
    void OnCollision(ColliDetectArgs &args);
    /* The callback of m_charCollision for the end of a collision: sets the state to STATE_BACKWARD
     * (name inferred). */
    void OnCollisionEnd(ColliDetectArgs &args);

    /* The values of m_state (names inferred). */
    enum State { STATE_IDLE, STATE_FORWARD, STATE_BACKWARD, STATE_DONE };

    static const char *s_name;

    /* STATE_IDLE at rest, STATE_FORWARD while the timer runs forwards, STATE_BACKWARD while it runs
     * backwards and STATE_DONE once OnDraw has drawn the end of the animation in STATE_FORWARD.
     * Stored as a 4-byte int (not the single-byte State enum) in the PS2 release (SLUS-21261: sw at
     * 0x535AB8 and 0x5371CC, lw at 0x536330). */
    /* 0x30 */ int m_state;
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x44 */ boost::shared_ptr<Render> m_layer;
    /* The clumps of DE0403COREWALL11.DFF, 21.DFF, 12.DFF and 22.DFF. */
    /* 0x4C */ RpClump *m_clump11;
    /* 0x50 */ RpClump *m_clump21;
    /* 0x54 */ RpClump *m_clump12;
    /* 0x58 */ RpClump *m_clump22;
    /* Advanced by dt in STATE_FORWARD and wound back in STATE_BACKWARD; OnDraw uses it as the delta
     * morph target weight of m_clump11 and m_clump21. */
    /* 0x5C */ float m_timer;
    /* Only cleared by the constructor; no other accesses are identified. */
    /* 0x60 */ u32 field_0x60;
    /* 0x64 */ u32 field_0x64;
};
CHECK_SIZEOF(ElecCoreWall, 0x68);

#endif
