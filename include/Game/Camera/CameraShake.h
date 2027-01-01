#ifndef GAME_CAMERA_CAMERASHAKE_H
#define GAME_CAMERA_CAMERASHAKE_H

#include "Game/Camera/CameraShakeType.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

class CameraView;

/* SonicteamUSA::System::Camera::CameraShake (class name from RTTI: sp_counted_base_impl<
 * SonicteamUSA::System::Camera::CameraShake *, boost::checked_deleter<...> >). A shake moves a view
 * up and down in a triangle wave. Each camera unit has at most one. Member, method and enumerator
 * names are inferred from the function bodies. */
class CameraShake {
  public:
    CameraShake(float duration, float amplitude, float frequency);
    ~CameraShake();

    /* Creates a shake with explicit settings. An inline function: the image has one copy, at USA
     * (GUPE8P) 0x8000D728 behind the camera manager's StartShake. */
    static boost::shared_ptr<CameraShake> Create(float duration, float amplitude, float frequency) {
        return boost::shared_ptr<CameraShake>(new CameraShake(duration, amplitude, frequency));
    }

    /* Creates a shake with the amplitude and frequency of the type. The type indexes a table
     * without a check, so it must be one of the three. */
    static boost::shared_ptr<CameraShake> Create(float duration, CameraShakeType type);

    /* Ends the shake. An inline function as well: its copy is at 0x8000D578 behind the camera
     * manager's StopShake, and the camera unit calls it there. */
    static void Destroy(boost::shared_ptr<CameraShake> &shake) {
        shake.reset();
    }

    /* Advances the time by dt and moves both points of view along its up direction by the shake's
     * offset. Does nothing once the shake is finished. view must not be null. */
    void Apply(float dt, CameraView *view);
    /* The time is up, or the frequency is near 0. */
    bool IsFinished();

    /* These two are enums for the same reason as CameraShakeType: the PS2 release (SLUS-21261)
     * keeps each in one byte (0x10 and 0x11 of the object), and here each fills a word.
     *
     * How Apply samples the wave, chosen from dt against the period. */
    enum StepMode { STEP_SMOOTH, STEP_QUARTERS, STEP_EXTREMES };
    /* The quarters of the wave's period: it rises from 0 to its highest point in the first, falls
     * through 0 to its lowest in the next two and returns to 0 in the last. */
    enum Quarter { FIRST_QUARTER, SECOND_QUARTER, THIRD_QUARTER, FOURTH_QUARTER, QUARTER_COUNT };

    /* A negative duration disables the time limit. */
    /* 0x00 */ float m_duration;
    /* 0x04 */ float m_amplitude;
    /* Oscillations per second. Apply divides by it, but only after IsFinished has ruled out values
     * near 0. */
    /* 0x08 */ float m_frequency;
    /* 0x0C */ float m_time;
    /* 0x10 */ StepMode m_stepMode;
    /* The quarter that the last offset came from. */
    /* 0x14 */ Quarter m_quarter;
};
CHECK_OFFSETOF(CameraShake, m_frequency, 0x8);
CHECK_OFFSETOF(CameraShake, m_stepMode, 0x10);
CHECK_SIZEOF_GC(CameraShake, 0x18);
CHECK_SIZEOF_PS2(CameraShake, 0x14);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
