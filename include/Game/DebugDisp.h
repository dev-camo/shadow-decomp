#ifndef GAME_DEBUGDISP_H
#define GAME_DEBUGDISP_H

#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Four colour bytes in alpha, red, green, blue order (inferred): Test::EffBelt reads the first
 * byte as alpha and passes the next three to RwIm3DVertexSetRGBA as red, green and blue.
 * fn_802E0E84 picks a queue by comparing the first byte with 0xFF. */
struct UnkDebugColor_802E0E84 {
    UnkDebugColor_802E0E84() {}
    /* Sets the four bytes in order (fn_8040D2D8); out of line, as in the original. */
    UnkDebugColor_802E0E84(u8 b0, u8 b1, u8 b2, u8 b3);
    /* Sets the first byte to 0xFF and the other three in order (fn_8040D2EC); out of line, as in
     * the original. Weapon::DarkHammer passes it to Test::EffLocusMultiVtx. */
    UnkDebugColor_802E0E84(u8 b1, u8 b2, u8 b3);

    /* 0x0 */ u8 field_0x0;
    /* 0x1 */ u8 field_0x1;
    /* 0x2 */ u8 field_0x2;
    /* 0x3 */ u8 field_0x3;
};
CHECK_SIZEOF(UnkDebugColor_802E0E84, 0x4);

struct UnkSphere_80021C04;
class Render;

namespace SonicteamUSA {
namespace System {

/* DebugDisp (class name from RTTI): the task that draws the debug shapes. The creators below queue
 * each new shape in a static list; three draw layers, at render levels 2, 6 and 14, draw their
 * queued shapes and move them to a list of drawn shapes, which Update deletes (behaviour inferred).
 * GameSystem creates the only instance; its constructor takes the task of layer 0 as its own
 * parent and loads the shapes' models. */
class DebugDisp : public Task {
  public:
    DebugDisp();
    /* Destroys each of the five model clumps that is not null and clears its pointer, then deletes
     * the three layers. */
    virtual ~DebugDisp();
    /* Deletes the shapes that the layers drew (Task's per-frame slot; dt is not used). */
    virtual void Update(float dt);

  private:
    /* Loads the five model clumps from "DebugModels.one"; a model the file does not have stays
     * null. Name inferred; a member function because the constructor passes this, which it does
     * not read (inferred). */
    void LoadModels();

    /* The layers that draw the shapes at render levels 2, 6 and 14 (names inferred). Level 2 draws
     * the opaque shapes (colour byte 0 is 0xFF), level 6 the others. */
    /* 0x28 */ Render *m_opaqueLayer;
    /* 0x2C */ Render *m_translucentLayer;
    /* 0x30 */ Render *m_level14Layer;
    /* 0x34 */ u8 field_0x34[0x38 - 0x34];
};
CHECK_SIZEOF(DebugDisp, 0x38);

} // namespace System
} // namespace SonicteamUSA

extern "C" {
/* Subtracts each byte of amount from the same byte of color, stopping at 0 (behaviour from its
 * body; the original function name is unknown). The amount is passed by reference: Test::EffBelt
 * builds it in a temporary at the call. */
void fn_8040D254(UnkDebugColor_802E0E84 *color, const UnkDebugColor_802E0E84 &amount);
/* Creates a SonicteamUSA::System::DebugDispSphere (class name from RTTI) of the given radius at
 * center and queues it (behaviour inferred; the original function name is unknown). The colour is
 * passed by reference, so a caller may build it in a temporary at the call. */
void fn_802E0E84(const Fn8040Vector3 *center, const UnkDebugColor_802E0E84 &color, float radius);
/* Passes the sphere's centre, the colour and the sphere's radius to fn_802E0E84 (behaviour from
 * its body). */
void fn_802E0F3C(const UnkSphere_80021C04 *sphere, const UnkDebugColor_802E0E84 &color);
/* Creates a SonicteamUSA::System::DebugDispLine (Game/DebugDispLine.h) for the segment with the
 * given colour and width and queues it (behaviour inferred). fn_802E0B58 below is its caller with
 * a width of 0.0f (the float at 0x805F90F8), which the line draws as a thin line. */
void fn_802E0AA0(const Sonicteam::System::Geometry::Line &segment,
                 const UnkDebugColor_802E0E84 &color, float width);
/* The same with a width of 0 (behaviour inferred). */
void fn_802E0B58(const Sonicteam::System::Geometry::Line &segment,
                 const UnkDebugColor_802E0E84 &color);
/* Creates a SonicteamUSA::System::DebugDispCylinder (Game/DebugDispCylinder.h) at center with the
 * given rotation (radians), colour, rotation order (the order the cylinder hands to fn_8001E070
 * when it is drawn; 0 in the known callers), half length and radius and queues it (behaviour
 * inferred). */
void fn_802E0B7C(const Fn8040Vector3 *center, const UnkRotation3 *rotation,
                 const UnkDebugColor_802E0E84 &color, int order, float halfLength, float radius);
/* Creates a SonicteamUSA::System::DebugDispCapsule (Game/DebugDispCapsule.h) at position with the
 * given rotation, colour, rotation order, half length and radius and queues it (behaviour
 * inferred; the original function name is unknown). */
void fn_802E0C88(const Fn8040Vector3 *position, const UnkRotation3 *rotation,
                 const UnkDebugColor_802E0E84 &color, int order, float halfLength, float radius);
/* Forwards to fn_802E0C88 with the colour lbl_805F06D8 (behaviour inferred from the 0x28-byte
 * wrapper; the original function name is unknown). fn_802E0C88 creates a
 * SonicteamUSA::System::DebugDispCapsule (Game/DebugDispCapsule.h) at position with the given
 * rotation, rotation order (the order the capsule hands to fn_8001E070 when it is drawn), half
 * length and radius and queues it. */
void fn_802E0D6C(const Fn8040Vector3 *position, const UnkRotation3 *rotation, int order,
                 float halfLength, float radius);
/* Forwards to fn_802E0B7C (a cylinder) with the colour lbl_805F06D8 and order as its rotation order
 * (behaviour inferred from the 0x28-byte wrapper; the original function name is unknown). The const
 * reference parameters are inferred from ElecFan's range drawing, which matches the original only
 * with the centre and the rotation as temporaries of the call: with either or both bound to a named
 * const reference first (the forms a pointer parameter would need), or with both as named objects,
 * it differs in 10 stack offsets or is one to four instructions longer. Helicopter and Tornado
 * build the rotation as a temporary of the call too, but compile to the same code with the
 * temporary bound to a named const reference, and the callers that pass named objects compile to
 * the same code with pointer parameters. fn_802E0B7C and fn_802E0D6C keep pointers: their known
 * callers pass named objects only. */
void fn_802E0C60(const Fn8040Vector3 &center, const UnkRotation3 &rotation, int order,
                 float halfLength, float radius);
/* Creates a SonicteamUSA::System::DebugDispBox (Game/DebugDispBox.h) at center with the given half
 * size, rotation, colour and rotation order and queues it (behaviour inferred; the original
 * function name is unknown). */
void fn_802E0D94(const Fn8040Vector3 *center, const Fn8040Vector3 *halfSize,
                 const UnkRotation3 *rotation, const UnkDebugColor_802E0E84 &color, int order);
/* Forwards to fn_802E0D94 with the colour lbl_805F06D8; that function creates a
 * SonicteamUSA::System::DebugDispBox (Game/DebugDispBox.h) and queues it (behaviour inferred). The
 * ELEC_BAR gadget passes the centre, half sizes and rotation of the box its bars move in, and 0 as
 * order, the rotation order the box hands to fn_8001E070 when it is drawn. */
void fn_802E0E5C(const Fn8040Vector3 *center, const Fn8040Vector3 *halfSize,
                 const UnkRotation3 *rotation, int order);
/* Draws three lines through center with fn_802E0B58 and the colour lbl_805F06D8, along the x, the
 * y and the z axis, each from center - halfLength to center + halfLength on its axis (behaviour
 * inferred from its body; the const pointer spelling is inferred). */
void fn_8015F5D8(const Fn8040Vector3 *center, float halfLength);
}

/* The default colour of the debug shapes: the bytes C0 FF FF FF, set by DebugDisp.cpp's static
 * initializer (purpose inferred). Several gadgets pass it when they draw their range. */
extern UnkDebugColor_802E0E84 lbl_805F06D8;

/* A .sbss colour that the startup code at 0x8040D304 sets to the bytes FF 00 FF 00 (purpose
 * unknown); the Coaster gadget draws its debug line with it. */
extern UnkDebugColor_802E0E84 lbl_805F1370;

/* .sbss colours that the same startup code sets to the bytes FF 00 00 00 (lbl_805F1360) and
 * FF FF 00 00 (lbl_805F137C) (purpose unknown); the SHOOTING_PANEL gadget copies them and
 * lbl_805F1370 into its score parts. */
extern UnkDebugColor_802E0E84 lbl_805F1360;
extern UnkDebugColor_802E0E84 lbl_805F137C;

/* A .sbss colour that the same startup code sets to the bytes FF FF 00 FF (purpose unknown); the
 * SET_SE_LOOP gadget draws its range with a copy whose first byte is 0x80. */
extern UnkDebugColor_802E0E84 lbl_805F1378;

#endif
