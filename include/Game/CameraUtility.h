#ifndef GAME_CAMERAUTILITY_H
#define GAME_CAMERAUTILITY_H

#include "Game/ViewAngles.h"
#include "Game/Geometry.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraView;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

template <class T> struct UnkPoint_80272EDC;

extern "C" {
/* Returns the horizontal and the vertical view angle that belong to angle, the diagonal one, at the
 * aspect ratio lbl_805EA980 (behaviour from its body). All are in radians; more than 180 degrees
 * count as 179. */
SonicteamUSA::System::Camera::ViewAngles fn_8000F2E8(float angle);
/* Returns angle, the horizontal view angle, and the vertical one that belongs to it at the aspect
 * ratio lbl_805EA980 (0x8000F41C; behaviour from its body). Both are in radians; more than 180
 * degrees count as 179. */
SonicteamUSA::System::Camera::ViewAngles fn_8000F41C(float angle);
/* Stores the tangents of half of each of the two angles (behaviour from its body; its caller at
 * USA (GUPE8P) 0x80271CF4 passes the result on to RwCameraSetViewWindow). */
void fn_8000F860(Vector2 *tangents, const SonicteamUSA::System::Camera::ViewAngles *angles);
/* Returns position as projected for view, for example the manager's GetView (behaviour inferred: it
 * transforms position with the view's matrix, then divides x and y by z times the tangents of half
 * of each view angle, x negated, and by the two floats that fn_80272DB0 gives for arg2). arg2 is a
 * screen index from 0 to 4, or -1 for a scale of 1. The divisions are not checked: z, the tangents
 * and the scale must be nonzero. EnemyBaseAI's slot 0x1C tests whether a result lies within -1 to 1
 * in x and y and not above 0 in z. */
Vector3 fn_8000F57C(const SonicteamUSA::System::Camera::CameraView *view, const Vector3 *position,
                    int arg2);
/* Converts position, in coordinates from -1 to 1, to a point in the rectangle of the given
 * screen (behaviour from its body). screen must be from 0 to 4. Coordinates are not clipped and
 * can fall outside the rectangle (truncation can bring a point just outside back to the edge);
 * the scaled offsets are converted to int, so they and their sums with the rectangle's origin
 * must fit in an int. */
UnkPoint_80272EDC<int> fn_8000F4A0(const Vector2 &position, int screen);
}

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* Returns where position appears on the screen of a user (behaviour inferred from its body): it
 * transforms position by the view matrix of the user's camera unit, divides the result's x and y by
 * its z times the tangents of half the two view angles (x by the negated product) and by the two
 * floats that fn_80272DB0 gives, converts them to screen coordinates with fn_8000F4A0 and returns
 * those as x and y with the result's negated z as z. The camera unit must be live and the user must
 * have a screen: fn_80271D8C gives -1 for user 1 in split mode 0, which cannot index the rectangle
 * table. The divisions are not checked, and coordinates are not clipped and can fall outside the
 * rectangle.
 *
 * Original name: the North American Xbox release gives the function's full name in the message of
 * its check (0x2D5D0), "Can't Calc 2D Pos.", which a user without a screen fails. */
Vector3 Transform3DTo2D(const Vector3 &position, int userId);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
