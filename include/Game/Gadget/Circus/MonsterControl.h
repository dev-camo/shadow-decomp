#ifndef GAME_GADGET_CIRCUS_MONSTERCONTROL_H
#define GAME_GADGET_CIRCUS_MONSTERCONTROL_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table. ReadOwner converts the three
 * lengths from metres to the game's units. */
struct MonsterControlParams {
    /* The values of kind, named after the descriptor's label "0:START 1:MISS 2:END". What they do
     * stands at Monster::OnControl. An enumeration in the original too: the member is a word in the
     * GameCube releases and a single byte in the PS2 release (SLUS-21261, 0x42BF84), as the
     * enumerations of the two compilers are. */
    enum Kind { KIND_START = 0, KIND_MISS = 1, KIND_END = 2 };

    /* 0x0 */ Kind kind;     /* passed on to the monster */
    /* 0x4 */ float xLength; /* X_LENGTH m */
    /* 0x8 */ float yLength; /* Y_LENGTH m */
    /* 0xC */ float zLength; /* Z_LENGTH m */
};
CHECK_SIZEOF(MonsterControlParams, 0x10);

/* MonsterControl (class name from RTTI; the gadget's descriptor has the same name): a collision box
 * sized by the three length parameters. When a player is in it, the gadget passes its kind
 * parameter to the Monster gadget's character info, which then calls DisableCollision (behaviour
 * inferred). Method names marked "(name inferred)" are not original. */
class MonsterControl : public Gadget {
  public:
    MonsterControl(Task *parent, SetAdapter *owner);
    virtual ~MonsterControl();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* The descriptor's load hook; does nothing (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads parameters, position and rotation from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Gives the collision object the gadget's position, rotation and lengths (name inferred). */
    void UpdateColli();
    /* The collision callback (name inferred). */
    void OnCollision(ColliDetectArgs &args);
    /* Disables the callbacks of m_charCollision (name inferred). MonsterCharInfo calls it after
     * passing the kind on. */
    void DisableCollision();

    static const char *s_name;

    /* 0x30 */ Vector3 m_position;
    /* 0x3C */ Angle3 m_rotation;
    /* 0x48 */ MonsterControlParams m_params;
    /* 0x58 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
};
CHECK_SIZEOF_GC(MonsterControl, 0x60);
CHECK_SIZEOF_PS2(MonsterControl, 0x70);

#endif
