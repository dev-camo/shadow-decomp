/* The vibration pattern table and its getter (USA (GUPE8P) 0x8034DAF0-0x8034DB60). File named
 * after Vibration::Params. Its static initializer follows the getter, so the table and getter are
 * a translation unit of their own, before the request code. */
#include "Game/Peripheral/Vibration.h"

namespace Vibration {

/* The pattern durations are given in frames at 60 frames per second (name inferred). Calling it
 * in the table's initializers makes the compiler store those words at startup. */
inline float FramesToSeconds(float frames) {
    return frames / 60.0f;
}

/* The vibration patterns, by preset type (name inferred). */
static Params s_presets[13] = {
    {0.4f, 0.04f, 0.0f, 0.0f, FramesToSeconds(10.0f)},
    {0.5f, 0.08f, 0.0f, 0.0f, FramesToSeconds(5.0f)},
    {0.6f, 0.04f, 0.0f, 0.0f, FramesToSeconds(10.0f)},
    {0.7f, 0.04f, 0.0f, 0.0f, FramesToSeconds(10.0f)},
    {0.7f, 0.01f, 0.0f, 0.0f, FramesToSeconds(60.0f)},
    {0.4f, 0.08f, 0.0f, 0.0f, FramesToSeconds(5.0f)},
    {0.2f, 0.04f, 0.0f, 0.0f, FramesToSeconds(5.0f)},
    {0.5f, 0.005f, 0.0f, 0.0f, FramesToSeconds(100.0f)},
    {0.4f, 0.005f, 0.0f, 0.0f, FramesToSeconds(80.0f)},
    {0.3f, 0.002f, 0.0f, 0.0f, FramesToSeconds(50.0f)},
    {0.1f, 0.08f, 0.0f, 0.0f, FramesToSeconds(2.0f)},
    {0.2f, 0.005f, 0.0f, 0.0f, FramesToSeconds(10.0f)},
    {0.3f, 0.005f, 0.0f, 0.0f, FramesToSeconds(60.0f)},
};

const Params &GetPreset(int presetType) {
    return s_presets[presetType];
}

} // namespace Vibration
