#ifndef GAME_CAMERA_PJSCAMERAIDS_H
#define GAME_CAMERA_PJSCAMERAIDS_H

namespace PJSCamera {

/* The ids under which PJSCameraFactory registers the game's camera modes and adjusters. The
 * enumerators are the names that it registers with them; the names of the types are inferred. Ids
 * are passed as int, because those of the engine's own modes are in the same map
 * (SonicteamUSA::System::Camera::Mode::Id). No mode has the ids 4 and 9. */
namespace Mode {
enum Id {
    Null = -1,
    /* A set camera with this mode has a command instead of a camera. */
    Command,
    Free,
    TestPlayer,
    TestPlayerNoRot,
    SetEditor = 5,
    SetCamEdit,
    FixEye,
    FixLook,
    General = 10,
    LookFront,
    FixEye2,
    FixLook2,
    FixLookChar
};
} // namespace Mode

namespace Adjust {
enum Id { Void = -1, None, LinerWorld, LinerLocal, OnlyAov, CosRot };
} // namespace Adjust

} // namespace PJSCamera

#endif
