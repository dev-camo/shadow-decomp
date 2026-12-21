#ifndef GAME_SETSELOOP_H
#define GAME_SETSELOOP_H

#include "Game/CharaColliBase.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table (names from the table's strings
 * and value labels). fn_800C9DBC copies them from the owner's record only when its parameter size
 * is 0x1C; for another size it sets flag 0x20000000 of the record and copies nothing. Nothing else
 * initialises them, so such an owner leaves them indeterminate after construction and unchanged
 * by ResetFromOwner. */
struct SetSeLoopParams {
    /* "SEID": the sound that the gadget plays. The table allows values up to 0xFFFFF, but
     * fn_801D53C4 receives only the low 16 bits. */
    /* 0x00 */ u32 seId;
    /* "TYPE": 0 "Type:FlatDamping" (the volume falls off with the distance from the range's
     * centre), 1 "Type:PanCtrl" (the sound plays at the gadget's position). */
    /* 0x04 */ s32 type;
    /* "RangeType": 0 "Range:Sphare", 1 "Range:Box", 2 "Range:Cylinder". ReadOwner replaces 2 with
     * 3, the value of a cylinder in the probe code (the CharaColliBase range factory takes 0 to 4
     * for a sphere, box, capsule, cylinder and plane, and the SET_SE_ONE_SHOT gadget lists the
     * labels in that order). */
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
 * while characters are inside a probe range (a sphere, box or cylinder by "RangeType"). For each
 * character in the probe's hits for which the character info's fn_80078B4C reports true, each
 * update passes "SEID" to fn_801D53C4 with the gadget as the sound's owner: for "Type:PanCtrl" at
 * the gadget's position, with arg4 3 and arg5 0, and for "Type:FlatDamping" without a position,
 * with arg4 2 and a volume value as arg5. That value comes from a distance fraction: for a sphere
 * the distance from the centre over the radius, and for a box or cylinder the distance along the
 * range's z axis (m_segment) from its middle over its half length, so a hit on a side wall level
 * with the middle has fraction 0 and one at either end has 1. A radius that fn_8000A950 treats as
 * 0, or a zero-length axis, gives 1. Up to "DampingRate" the value is 0; above it, it falls
 * linearly to -128 at fraction 1, except that a "DampingRate" that fn_801C455C treats as 1 keeps
 * it at 0. Every request uses the gadget as its owner key, so several qualifying hits in one
 * update may renew one sound rather than start several. Behaviour inferred; method names marked
 * "(name inferred)" are not original. */
class SetSeLoop : public Gadget {
  public:
    SetSeLoop(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~SetSeLoop();
    virtual void UpdateBody(float dt);
    /* Reads the owner again (ReadOwner); creates the probe again when "RangeType" changed,
     * otherwise passes "ColliParam0", -2, "ColliParam1" and "ColliParam2" to the probe's SetSize;
     * then calls DrawRange. */
    virtual void ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner);

    /* Creates the gadget under task layer 11 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    /* Copies the owner's position and rotation into the character info and its parameter block
     * into m_params (only when the sizes match, see SetSeLoopParams), replaces "RangeType" 2 with 3
     * and, for "Type:FlatDamping" with a box or cylinder, sets m_segment to the range's z axis from
     * -"ColliParam2" to "ColliParam2" in the gadget's placement; otherwise clears both ends of
     * m_segment (name inferred). Requires a character info and an owner with a record; on the copy
     * path the record's 0x1C parameter bytes must be readable. */
    void ReadOwner(UnkGadgetOwner_800C9CD0 *owner);
    /* Releases the probe and creates the one of "RangeType" (flags 0x50100), or none for another
     * value (name inferred). Requires a character info. UpdateBody and ResetFromOwner use the
     * probe without checking for one either. */
    void CreateCollision();
    /* Calls the probe's UnkSlot26 and, for "Type:FlatDamping", draws the range scaled by
     * "DampingRate" (the sphere's radius, the box's z half length or the cylinder's half length)
     * with fn_802E0E84, fn_802E0D94 or fn_802E0B7C in the colour lbl_805F1378 with 0x80 as its
     * first byte (name inferred). This is the nominal shape only; the degenerate cases in the
     * class comment are not drawn differently. The probe is not checked: CreateCollision leaves it empty
     * for a "RangeType" other than 0, 1 and 3. */
    void DrawRange();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* 0x40 */ SetSeLoopParams m_params;
    /* 0x5C */ Sonicteam::System::Geometry::Line m_segment;
    /* 0x74 */ u8 field_0x74[4]; /* not used by this file */
};
CHECK_SIZEOF(SetSeLoop, 0x78);

#endif
