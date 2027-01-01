#ifndef GAME_GADGET_COMMON_DASHRING_H
#define GAME_GADGET_COMMON_DASHRING_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace DashRing {

/* The gadget parameters in the order of the descriptor's table. */
struct DashRingParams {
    DashRingParams() : level(0.0f), noControlTime(0.0f) {}

    /* 0x0 */ float level;         /* 0 to 15: selects the launch speed */
    /* 0x4 */ float noControlTime; /* seconds the character cannot be controlled */
};
CHECK_SIZEOF(DashRingParams, 0x8);

/* DashRing::DashRing (class name from RTTI; the gadget's descriptor is "DASHRING"): a ring that,
 * when a character touches the "col" node of its model, takes the character's control for a time,
 * places it at the ring and launches it along the ring's direction with a speed that the level
 * selects; it keeps a sound running at its position (behaviour inferred). Member and method names
 * are inferred. */
class DashRing : public Gadget {
  public:
    DashRing(Task *parent, SetAdapter *owner);
    virtual ~DashRing();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests DASHRING.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, rotation and parameters from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info with its rotation about the y, x and z axes (name
     * inferred). */
    void UpdateModelMatrix();
    /* The model's collision callback: launches the players and NPCs that touch the ring
     * (LaunchChar; name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x48 */ DashRingParams m_params;
    /* 0x50 */ AudioLoopHandle m_sound;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(DashRing, 0x70);
CHECK_SIZEOF_PS2(DashRing, 0x80);

} // namespace DashRing

#endif
