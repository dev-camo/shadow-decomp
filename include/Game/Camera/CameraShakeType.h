#ifndef GAME_CAMERA_CAMERASHAKETYPE_H
#define GAME_CAMERA_CAMERASHAKETYPE_H

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* The strengths that CameraShake::Create has settings for. The names are inferred from the
 * amplitudes 0.6, 1.5 and 3.0. The type is an enum because the PS2 release (SLUS-21261) keeps it
 * in one byte (0x2B6B68), the size that its compiler gives a small enum, while here it fills a
 * word. */
enum CameraShakeType { CAMERA_SHAKE_WEAK, CAMERA_SHAKE_MEDIUM, CAMERA_SHAKE_STRONG };

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
