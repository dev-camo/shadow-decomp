#ifndef GAME_DEBUG_DEBUGDISP_H
#define GAME_DEBUG_DEBUGDISP_H

#include "Game/Math/ColorARGB.h"
#include "Game/Math/RotateOrder.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

class Render;

namespace SonicteamUSA {
namespace System {

/* DebugDisp (class name from RTTI): the task that draws the debug shapes. The functions below queue
 * each new shape in a static list; three draw layers draw their queued shapes and move them to a
 * list of drawn shapes, which Update deletes (behaviour inferred). GameSystem creates the only
 * instance; its constructor takes the System root as its own parent and loads the shapes'
 * models. */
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

    /* The layers that draw the shapes, in RenderLevel_Opeq, RenderLevel_Trans and
     * RenderLevel_Sprite (names inferred). The first draws the shapes with an opaque colour, the
     * second the others. */
    /* 0x28 */ Render *m_opaqueLayer;
    /* 0x2C */ Render *m_translucentLayer;
    /* 0x30 */ Render *m_spriteLayer;
    /* 0x34 */ u8 field_0x34[0x38 - 0x34];
};
CHECK_SIZEOF(DebugDisp, 0x38);

} // namespace System
} // namespace SonicteamUSA

/* The colour of the debug shapes whose caller gives none: a translucent white (name inferred). */
extern const ColorARGB g_defaultDebugColor;

/* Each of these functions creates a debug shape and queues it. Their names are inferred from the
 * classes of the shapes, which are known from RTTI. Rotations are in radians and turn the shape in
 * the given order. The place of the floats among the parameters is from the North American Xbox
 * release, which passes all of them on the stack (0x4C370 to 0x4C940); the GameCube passes floats
 * in registers of their own.
 *
 * The functions for a cylinder and a capsule in the default colour take references: the code of
 * ElecFan and of ElecCircuitEntrance has the rotation as a temporary of the call. That the others
 * take references too is inferred. */

/* A line (DebugDispLine) with the given width. */
void DrawDebugLine(const Sonicteam::System::Geometry::Line &segment, float width,
                   const ColorARGB &color);
/* A thin line. */
void DrawDebugLine(const Sonicteam::System::Geometry::Line &segment, const ColorARGB &color);
/* A sphere (DebugDispSphere). */
void DrawDebugSphere(const Vector3 &center, float radius, const ColorARGB &color);
void DrawDebugSphere(const Sonicteam::System::Geometry::Sphere &sphere, const ColorARGB &color);
/* A cylinder (DebugDispCylinder), the second in the default colour. */
void DrawDebugCylinder(const Vector3 &center, float halfLength, float radius,
                       const Angle3 &rotation, const ColorARGB &color, RotateOrder order);
void DrawDebugCylinder(const Vector3 &center, float halfLength, float radius,
                       const Angle3 &rotation, RotateOrder order);
/* A capsule (DebugDispCapsule), the second in the default colour. */
void DrawDebugCapsule(const Vector3 &center, float halfLength, float radius, const Angle3 &rotation,
                      const ColorARGB &color, RotateOrder order);
void DrawDebugCapsule(const Vector3 &center, float halfLength, float radius, const Angle3 &rotation,
                      RotateOrder order);
/* A box (DebugDispBox), the second in the default colour. */
void DrawDebugBox(const Vector3 &center, const Vector3 &halfSize, const Angle3 &rotation,
                  const ColorARGB &color, RotateOrder order);
void DrawDebugBox(const Vector3 &center, const Vector3 &halfSize, const Angle3 &rotation,
                  RotateOrder order);
/* Three thin lines in the default colour that cross in center, one along each axis, each from
 * halfLength before it to halfLength behind it. */
void DrawDebugCross(const Vector3 &center, float halfLength);

#endif
