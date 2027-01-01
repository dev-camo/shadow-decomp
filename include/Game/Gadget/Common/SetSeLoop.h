#ifndef GAME_GADGET_COMMON_SETSELOOP_H
#define GAME_GADGET_COMMON_SETSELOOP_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Math/Geometry.h"
#include "Game/Collision/RangeType.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table (names from the table's strings and
 * value labels). SetAdapter::GetParams copies them from the owner's record only when its parameter
 * size is 0x1C; for another size it sets FLAG_ERROR of the record and copies nothing. Nothing
 * else initialises them, so such an owner leaves them indeterminate after construction and
 * unchanged by ResetFromOwner. */
struct SetSeLoopParams {
    /* "SEID": the sound that the gadget plays. The table allows values up to 0xFFFFF, but
     * AudioManager::Play receives only the low 16 bits. */
    /* 0x00 */ u32 seId;
    /* "TYPE": SetSeLoop::Type values (TYPE_FLAT_DAMPING = "Type:FlatDamping", where the volume
     * falls off with distance from the sphere centre or the box or cylinder middle plane;
     * TYPE_PAN_CTRL = "Type:PanCtrl", where the sound plays at the gadget's position). */
    /* 0x04 */ s32 type;
    /* "RangeType": RANGE_SPHERE ("Range:Sphare"), RANGE_BOX ("Range:Box") or RANGE_PARAM_CYLINDER
     * ("Range:Cylinder"), which ReadOwner replaces with RANGE_CYLINDER. */
    /* 0x08 */ s32 rangeType;
    /* "ColliParam0" to "ColliParam2": the radius of a sphere or cylinder, the half lengths of a
     * box along x, y and z, and the half length of a cylinder (in "ColliParam2"); the value labels
     * give these names by range type. */
    /* 0x0C */ float colliParam0;
    /* 0x10 */ float colliParam1;
    /* 0x14 */ float colliParam2;
    /* "DampingRate": for "Type:FlatDamping", the part of the range (0 to 1) in which the sound
     * plays at full volume (label "FlatDampingRate(0-1)"). */
    /* 0x18 */ float dampingRate;
};
CHECK_SIZEOF(SetSeLoopParams, 0x1C);

/* SetSeLoop (class name from RTTI; the gadget's descriptor is "SET_SE_LOOP"): a sound that plays
 * while players are inside its range (a sphere, box or cylinder by "RangeType"). For each player in
 * the collision object's hits (CharInfo::IsPlayer), each update passes "SEID" to AudioManager::Play
 * with the gadget as the sound's owner: for "Type:PanCtrl" at the gadget's position with the volume
 * 0, and for "Type:FlatDamping" without a position and with a volume that comes from a distance
 * fraction: for a sphere the distance from the centre over the radius, and for a box or cylinder
 * the distance along the range's z axis (m_segment) from its middle over its half length, so a hit
 * on a side wall level with the middle has fraction 0 and one at either end has 1. A radius that
 * IsNearZero treats as 0, or a zero-length axis, gives 1. Up to "DampingRate" the volume is 0;
 * above it, it falls linearly to -128 at fraction 1, except that a "DampingRate" that IsNearEqual
 * treats as 1 keeps it at 0. Every request uses the gadget as its owner key, so several qualifying
 * hits in one update may renew one sound rather than start several. Behaviour inferred; method
 * names marked "(name inferred)" are not original. */
class SetSeLoop : public Gadget {
  public:
    /* Parameter "TYPE" values (names from s_typeLabels: "Type:FlatDamping", "Type:PanCtrl"). */
    enum Type { TYPE_FLAT_DAMPING = 0, TYPE_PAN_CTRL = 1, TYPE_COUNT = 2 };

    /* The value of parameter "RangeType" for a cylinder: this gadget has no capsule (name inferred
     * from its label "Range:Cylinder"). */
    enum { RANGE_PARAM_CYLINDER = 2 };

    SetSeLoop(Task *parent, SetAdapter *owner);
    virtual ~SetSeLoop();
    virtual void UpdateBody(float dt);
    /* Reads the owner again (ReadOwner); creates the collision object again when "RangeType"
     * changed, otherwise passes "ColliParam0", "ColliParam1", "ColliParam2" and -2 to the collision
     * object's SetSize; then calls DrawRange. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the character info and its parameter block
     * into m_params (only when the sizes match, see SetSeLoopParams), replaces
     * RANGE_PARAM_CYLINDER with RANGE_CYLINDER and, for TYPE_FLAT_DAMPING with a box or cylinder,
     * sets m_segment to the range's z axis from -"ColliParam2" to "ColliParam2" in the gadget's
     * placement; otherwise clears both ends of m_segment (name inferred). Requires a character info
     * and an owner with a record; on the copy path the record's 0x1C parameter bytes must be
     * readable. */
    void ReadOwner(SetAdapter *owner);
    /* Releases the collision object and creates the one of "RangeType" (flags 0x50100), or none for
     * another value (name inferred). Requires a character info. UpdateBody and ResetFromOwner use
     * the collision object without checking for one either. */
    void CreateCollision();
    /* Calls the collision object's DrawDebug and, for TYPE_FLAT_DAMPING, draws the range scaled by
     * "DampingRate" (the sphere's radius, the box's z half length or the cylinder's half length) in
     * a translucent magenta (name inferred). This is the nominal shape only; the degenerate cases
     * in the class comment are not drawn differently. The collision object is not checked:
     * CreateCollision leaves it empty for a "RangeType" other than RANGE_SPHERE, RANGE_BOX and
     * RANGE_CYLINDER. */
    void DrawRange();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x40 */ SetSeLoopParams m_params;
    /* 0x5C */ Sonicteam::System::Geometry::Line m_segment;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment (0x80 bytes in the PS2
 * release (SLUS-21261), allocation at 0x648978). */
CHECK_SIZEOF_GC(SetSeLoop, 0x78);
CHECK_SIZEOF_PS2(SetSeLoop, 0x80);

#endif
