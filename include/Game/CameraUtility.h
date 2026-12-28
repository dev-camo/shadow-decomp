#ifndef GAME_CAMERAUTILITY_H
#define GAME_CAMERAUTILITY_H

#include "Game/ViewAngles.h"
#include "Game/Geometry.h"

template <class T> struct UnkPoint_80272EDC;

namespace SonicteamUSA {
namespace System {
namespace Camera {

class CameraView;

/* The horizontal and the vertical view angle that belong to angle, the diagonal one in the first
 * function and the horizontal one in the second, at the aspect ratio lbl_805EA980 (names inferred).
 * All angles are in radians; more than 180 degrees count as 179. */
ViewAngles DiagonalToViewAngles(float angle);
ViewAngles HorizontalToViewAngles(float angle);
/* Stores the view window of a camera with these view angles, as RwCameraSetViewWindow takes it: the
 * tangents of half of each angle (name inferred). */
void GetViewWindow(Vector2 *window, const ViewAngles &angles);
/* Returns position as projected for view, for example the manager's GetView (name inferred): it
 * transforms position with the view's matrix, then divides x and y by z times the tangents of half
 * of each view angle, x negated, and by the two floats that fn_80272DB0 gives for screenType. That
 * is a type from 0 to 4 (GetScreenType), or -1 for a scale of 1. The divisions are not checked: z,
 * the tangents and the scale must be nonzero. EnemyBaseAI's slot 0x1C tests whether a result lies
 * within -1 to 1 in x and y and not above 0 in z. */
Vector3 ProjectPosition(const CameraView &view, const Vector3 &position, int screenType);
/* Converts position, in coordinates from -1 to 1, to a point in the rectangle of the screen type
 * (name inferred), which must be from 0 to 4. Coordinates are not clipped and can fall outside the
 * rectangle (truncation can bring a point just outside back to the edge); the scaled offsets are
 * converted to int, so they and their sums with the rectangle's origin must fit in an int. */
UnkPoint_80272EDC<int> GetScreenPoint(const Vector2 &position, int screenType);
/* Returns where position appears on the screen of a user (behaviour inferred from its body): it
 * transforms position by the view matrix of the user's camera unit, divides the result's x and y by
 * its z times the tangents of half the two view angles (x by the negated product) and by the two
 * floats that fn_80272DB0 gives, converts them to screen coordinates with GetScreenPoint and
 * returns those as x and y with the result's negated z as z. The camera unit must be live and the
 * user must have a screen: fn_80271D8C gives -1 for user 1 in split mode 0, which cannot index the
 * rectangle table. The divisions are not checked, and coordinates are not clipped and can fall
 * outside the rectangle.
 *
 * Original name: the North American Xbox release gives the function's full name in the message of
 * its check (0x2D5D0), "Can't Calc 2D Pos.", which a user without a screen fails. */
Vector3 Transform3DTo2D(const Vector3 &position, int userId);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
