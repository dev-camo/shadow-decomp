#ifndef GAME_CAMERA_CAMERAUTILITY_H
#define GAME_CAMERA_CAMERAUTILITY_H

#include "Game/Math/ViewAngles.h"
#include "Game/Math/Geometry.h"

template <class T> struct Point;

namespace SonicteamUSA {
namespace System {
namespace Camera {

class CameraView;

/* The horizontal and the vertical view angle that belong to angle, the diagonal one in the first
 * function and the horizontal one in the second, at the aspect ratio g_aspectRatio (names
 * inferred). All angles are in radians; more than 180 degrees count as 179. */
ViewAngles DiagonalToViewAngles(float angle);
ViewAngles HorizontalToViewAngles(float angle);
/* Stores the view window of a camera with these view angles, as RwCameraSetViewWindow takes it: the
 * tangents of half of each angle (name inferred). */
void GetViewWindow(Vector2 *window, const ViewAngles &angles);
/* Returns position as projected for view, for example the manager's GetView (name inferred): it
 * transforms position with the view's matrix, then divides x and y by z times the tangents of half
 * of each view angle, x negated, and by the two factors that GetViewAngleScale gives for
 * screenType, which can be ScreenType::None for factors of 1. CameraScreenManager::SetView
 * multiplies the angles by these factors, not their tangents, so where a factor is not 1 the two
 * can disagree about a position near the edge of the view. The divisions are not checked: z and the
 * tangents must be nonzero. EnemyBaseAI::GetAimPosition tests whether x and y lie in
 * [-1, 1] and z is at most zero. */
Vector3 ProjectPosition(const CameraView &view, const Vector3 &position, int screenType);
/* Converts position, in coordinates from -1 to 1, to a point in the rectangle of the screen type
 * (name inferred), which must not be ScreenType::None. Coordinates are not clipped and can fall
 * outside the rectangle (truncation can bring a point just outside back to the edge); the scaled
 * offsets are converted to int, so they and their sums with the rectangle's origin must fit in an
 * int. */
Point<int> GetScreenPoint(const Vector2 &position, int screenType);
/* Returns where position appears on the screen of a user (behaviour inferred from its body): it
 * transforms position by the view matrix of the user's camera unit, divides the result's x and y by
 * its z times the tangents of half the two view angles (x by the negated product) and by the two
 * factors that GetViewAngleScale gives, converts them to screen coordinates with GetScreenPoint and
 * returns those as x and y with the result's negated z as z. Near the edge of the view they can
 * differ from the place in the picture, as ProjectPosition explains. The camera unit must be live
 * and the user must have a screen: the second user has none in ScreenMode::Single, and
 * ScreenType::None cannot index the table of the rectangles. The divisions are not checked, and
 * coordinates are not clipped and can fall outside the rectangle.
 *
 * Original name: the North American Xbox release gives the function's full name in the message of
 * its check (0x2D5D0), "Can't Calc 2D Pos.", which a user without a screen fails. */
Vector3 Transform3DTo2D(const Vector3 &position, int userId);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
