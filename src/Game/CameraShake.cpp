/* SonicteamUSA::System::Camera::CameraShake (described in Game/CameraShake.h). USA (GUPE8P)
 * 0x8000EDD0-0x8000F2E8. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraShake.h"

#include "Game/CameraModeUser.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"

#include <cmath>

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* The amplitude and frequency of each shake type (names inferred from fn_8000EFC0). */
static const float s_typeParams[3][2] = {
    {0.6f, 7.0f},
    {1.5f, 7.0f},
    {3.0f, 7.0f},
};

/* Matching workaround: auto_inline around this constructor. The original expands it inline in
 * fn_8000EDD0 and also keeps it out of line for the camera manager, which calls it at USA (GUPE8P)
 * 0x8000D76C. Under -inline noauto only this makes the definition inlinable without inlining it in
 * the manager as well: without the pragma, fn_8000EDD0 calls it (0x7C bytes against the
 * original's 0x90). Revisit if the manager turns out to be built with the definition visible. */
#pragma auto_inline on
CameraShake::CameraShake(float duration, float amplitude, float frequency)
    : m_duration(duration), m_amplitude(amplitude), m_frequency(frequency), m_time(0.0f),
      m_stepMode(0), m_quarter(0) {}
#pragma auto_inline reset

CameraShake::~CameraShake() {}

void CameraShake::fn_8000EFC0(UnkCameraModePoints_8000AA70 *points, float dt) {
    if (fn_8000EF58()) {
        return;
    }

    m_time += dt;
    float quarterPeriod = 0.25f * (1.0f / m_frequency);
    float halfPeriod = 0.5f * (1.0f / m_frequency);
    if (dt > halfPeriod) {
        m_stepMode = 2;
    } else if (dt > quarterPeriod) {
        m_stepMode = 1;
    } else {
        m_stepMode = 0;
    }

    const Fn8040Vector3 &up = points->field_0x24;
    Fn8040Vector3 offset(lbl_805E07A0);
    switch (m_stepMode) {
    case 2:
        /* More than half a period per frame: alternate between the two extremes. */
        if (m_quarter == 1) {
            m_quarter = 3;
            offset = up * m_amplitude * -1.0f;
        } else {
            m_quarter = 1;
            offset = up * m_amplitude;
        }
        break;
    case 1:
        /* More than a quarter of a period per frame: step through the quarters. */
        m_quarter++;
        if (m_quarter >= 4) {
            m_quarter = 0;
        }
        if (m_quarter == 1) {
            offset = up * m_amplitude;
        } else if (m_quarter == 3) {
            offset = up * m_amplitude * -1.0f;
        }
        break;
    case 0: {
        /* Position within the current period, 0 to 1. */
        float wholeTime = floor(m_time);
        float timeFraction = m_time - wholeTime;
        float phase = timeFraction * m_frequency;
        float wholePhase = floor(phase);
        phase -= wholePhase;
        offset = up * m_amplitude;

        /* A triangle wave: 0 to 1 to 0 to -1 to 0 over the period. */
        if (phase < 0.25f) {
            m_quarter = 0;
            phase *= 4.0f;
        } else if (phase < 0.5f) {
            phase -= 0.25f;
            m_quarter = 1;
            phase *= 4.0f;
            phase = 1.0f - phase;
        } else if (phase < 0.75f) {
            phase -= 0.5f;
            m_quarter = 2;
            phase *= 4.0f;
            phase = -phase;
        } else {
            /* Original form: a double literal, unlike the float ones above (the subtraction is
             * done in double and rounded back). */
            phase -= 0.75;
            m_quarter = 3;
            phase *= 4.0f;
            phase = -(1.0f - phase);
        }
        fn_8040CE38(&offset, phase);
        break;
    }
    }
    fn_8000A508(points, &offset);
}

bool CameraShake::fn_8000EF58() {
    if (fn_8000A950(m_frequency)) {
        return true;
    }
    if (m_duration < 0.0f) {
        return false;
    }
    return m_time > m_duration;
}

boost::shared_ptr<CameraShake> CameraShake::fn_8000EDD0(float duration, int type) {
    return boost::shared_ptr<CameraShake>(
        new CameraShake(duration, s_typeParams[type][0], s_typeParams[type][1]));
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
