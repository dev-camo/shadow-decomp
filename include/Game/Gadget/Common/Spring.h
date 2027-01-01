#ifndef GAME_GADGET_COMMON_SPRING_H
#define GAME_GADGET_COMMON_SPRING_H

#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Spring {

/* The gadget parameters in the order of the descriptor's table (names from the table's strings).
 * The constructor clears both before reading them from the owner. */
struct SpringParams {
    SpringParams() : level(0.0f), noControlTime(0.0f) {}

    /* 0x0 */ float level;         /* selects the launch speed */
    /* 0x4 */ float noControlTime; /* seconds the character cannot be controlled */
};
CHECK_SIZEOF(SpringParams, 0x8);

/* Spring::Spring (class name from RTTI; the gadget's descriptor is "SPRING"). Member names and
 * the names of the non-virtual methods are inferred from the code. */
class Spring : public Gadget {
  public:
    /* Flag bits (name inferred). */
    enum Flag {
        FLAG_ENABLED = 0 /* the spring launches what touches it, until a BindCommand comes */
    };

    Spring(Task *parent, SetAdapter *owner);
    virtual ~Spring();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests SPRING.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, rotation and parameters from the owner and sets FLAG_ENABLED alone (name
     * inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position, turned by its x and z rotations, and
     * m_position and the target at (0, 10, 0) in that frame (name inferred). */
    void UpdateModelMatrix();
    /* The command handler of the character info: a BindCommand clears FLAG_ENABLED and bit 0 of the
     * target's flag word, a ReleaseCommand sets both (name inferred). */
    void OnCommand(CharCommand &command);
    /* The model's collision callback: while FLAG_ENABLED is set, launches the players and NPCs that
     * touch the spring (LaunchChar), and calls the model's RequestMotion with 0 when it launched
     * one (name inferred). */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<Target> m_target;
    /* 0x48 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x50 */ SpringParams m_params;
    /* 0x58 */ Vector3 m_position; /* (0, 10, 0) in the model's frame */
    /* 0x64 */ BitSet32 m_flags;   /* Flag bits */
};
CHECK_SIZEOF_GC(Spring, 0x68);
CHECK_SIZEOF_PS2(Spring, 0x80);

} // namespace Spring

#endif
