#ifndef GAME_CAMERASHAKE_H
#define GAME_CAMERASHAKE_H

#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct UnkCameraModePoints_8000AA70;

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraShake (class name from RTTI: the shared pointer that
 * fn_8000EDD0 creates counts it with sp_counted_base_impl<SonicteamUSA::System::Camera::CameraShake
 * *, boost::checked_deleter<SonicteamUSA::System::Camera::CameraShake>>). A shake that fn_8000EFC0
 * applies to a camera's points along their up direction; the camera manager keeps one in the member
 * at 0xEC of its entries (USA (GUPE8P) 0x802707D0-0x802707F4). Member and method names are inferred
 * from fn_8000EFC0. */
class CameraShake {
  public:
    /* 0x8000F2C4. */
    CameraShake(float duration, float amplitude, float frequency);
    /* 0x8000F288. */
    ~CameraShake();

    /* Creates a shake with explicit settings (USA 0x8000D728, static member inferred
     * from the two-argument factory). Matching workaround: the in-class body
     * puts the manager unit's dispose/get_deleter pair and deleter type name before
     * the shake's. A free function or out-of-class inline reverses both. Recheck
     * with an original factory declaration or different shared pointer headers. */
    static boost::shared_ptr<CameraShake> fn_8000D728(float duration, float amplitude,
                                                      float frequency) {
        return boost::shared_ptr<CameraShake>(new CameraShake(duration, amplitude, frequency));
    }

    /* Creates a shake of the given duration with the amplitude and frequency of type (0x8000EDD0;
     * placeholder name, static member inferred). type must be 0, 1 or 2: it indexes a three-entry
     * table without a check. */
    static boost::shared_ptr<CameraShake> fn_8000EDD0(float duration, int type);
    /* Moves both points of points along points's up direction by the shake's offset for this
     * frame, after advancing the time by dt (0x8000EFC0; placeholder name). Does nothing once the
     * shake is finished. points must not be null. */
    void fn_8000EFC0(UnkCameraModePoints_8000AA70 *points, float dt);
    /* Returns whether the shake is finished: its frequency is 0 as fn_8000A950 judges it, or its
     * duration is not negative and the time has passed it (0x8000EF58; placeholder name). */
    bool fn_8000EF58();

    /* A negative duration disables the time limit; the shake still finishes once its frequency is
     * 0 as fn_8000A950 judges it (fn_8000EF58 tests that first). */
    /* 0x00 */ float m_duration;
    /* 0x04 */ float m_amplitude;
    /* Oscillations per unit of time. fn_8000EFC0 divides 1 by it, which is safe because a frequency
     * that fn_8000A950 judges to be 0 finishes the shake first. */
    /* 0x08 */ float m_frequency;
    /* 0x0C */ float m_time;
    /* How fn_8000EFC0 samples the oscillation, chosen from dt against the period: 0 follows the
     * wave, 1 steps through its quarters, 2 alternates between its two extremes. */
    /* 0x10 */ int m_stepMode;
    /* The quarter of the period that the last offset came from, 0 to 3. */
    /* 0x14 */ int m_quarter;
};
CHECK_OFFSETOF(CameraShake, m_frequency, 0x8);
CHECK_OFFSETOF(CameraShake, m_stepMode, 0x10);
/* The size that fn_8000EDD0 allocates. */
CHECK_SIZEOF(CameraShake, 0x18);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
