#ifndef GAME_GAMESTATE_SCREENMODE_H
#define GAME_GAMESTATE_SCREENMODE_H

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* How the picture is divided between the users (names inferred). The variables and parameters for
 * the modes and for the screen types below are int: the PS2 release (SLUS-21261) keeps both in
 * words (0x9C7E14 and 0x9C7E20 in g_gameState), while its enumerations of this size are bytes. */
namespace ScreenMode {
enum Id { Single, LeftRight, UpperLower };
} // namespace ScreenMode

/* The parts of the picture that a user can have, and the whole picture. The checks in the North
 * American Xbox release call such a number ScreenType (0x2CC50); the names of the enumerators are
 * inferred. */
namespace ScreenType {
enum Id {
    /* The second user has no screen in ScreenMode::Single. */
    None = -1,
    Full,
    Left,
    Right,
    Upper,
    Lower
};
} // namespace ScreenType

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
