/* SonicteamUSA::System::Camera::CameraShake (described in CameraShake.h). USA (GUPE8P)
 * 0x8000EDD0-0x8000F2E8. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraShake.h"

#include "Game/Camera/CameraView.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/Geometry.h"

#include <cmath>

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* The amplitude and frequency of each CameraShakeType. */
static const float s_typeParams[3][2] = {
    {0.6f, 7.0f},
    {1.5f, 7.0f},
    {3.0f, 7.0f},
};

CameraShake::CameraShake(float duration, float amplitude, float frequency)
    : m_duration(duration), m_amplitude(amplitude), m_frequency(frequency), m_time(0.0f),
      m_stepMode(STEP_SMOOTH), m_quarter(FIRST_QUARTER) {}

CameraShake::~CameraShake() {}

void CameraShake::Apply(float dt, CameraView *view) {
    if (IsFinished()) {
        return;
    }

    m_time += dt;
    float quarterPeriod = 0.25f * (1.0f / m_frequency);
    float halfPeriod = 0.5f * (1.0f / m_frequency);
    if (dt > halfPeriod) {
        m_stepMode = STEP_EXTREMES;
    } else if (dt > quarterPeriod) {
        m_stepMode = STEP_QUARTERS;
    } else {
        m_stepMode = STEP_SMOOTH;
    }

    const Vector3 &up = view->m_up;
    Vector3 offset(g_zeroVector);
    switch (m_stepMode) {
    case STEP_EXTREMES:
        /* More than half a period per frame: alternate between the two extremes. */
        if (m_quarter == SECOND_QUARTER) {
            m_quarter = FOURTH_QUARTER;
            offset = up * m_amplitude * -1.0f;
        } else {
            m_quarter = SECOND_QUARTER;
            offset = up * m_amplitude;
        }
        break;
    case STEP_QUARTERS:
        /* More than a quarter of a period per frame: step through the quarters. */
        m_quarter = static_cast<Quarter>(m_quarter + 1);
        if (m_quarter >= QUARTER_COUNT) {
            m_quarter = FIRST_QUARTER;
        }
        if (m_quarter == SECOND_QUARTER) {
            offset = up * m_amplitude;
        } else if (m_quarter == FOURTH_QUARTER) {
            offset = up * m_amplitude * -1.0f;
        }
        break;
    case STEP_SMOOTH: {
        /* Position within the current period, 0 to 1. */
        float wholeTime = floorf(m_time);
        float timeFraction = m_time - wholeTime;
        float phase = timeFraction * m_frequency;
        float wholePhase = floorf(phase);
        phase -= wholePhase;
        offset = up * m_amplitude;

        /* A triangle wave: 0 to 1 to 0 to -1 to 0 over the period. */
        if (phase < 0.25f) {
            m_quarter = FIRST_QUARTER;
            phase *= 4.0f;
        } else if (phase < 0.5f) {
            phase -= 0.25f;
            phase *= 4.0f;
            phase = 1.0f - phase;
            m_quarter = SECOND_QUARTER;
        } else if (phase < 0.75f) {
            phase -= 0.5f;
            phase *= 4.0f;
            m_quarter = THIRD_QUARTER;
            phase = -phase;
        } else {
            /* Original form: a double literal, unlike the float ones above (the subtraction is
             * done in double and rounded back). */
            phase -= 0.75;
            phase *= 4.0f;
            phase = -(1.0f - phase);
            m_quarter = FOURTH_QUARTER;
        }
        offset *= phase;
        break;
    }
    }
    view->Move(offset);
}

bool CameraShake::IsFinished() {
    if (IsNearZero(m_frequency)) {
        return true;
    }
    if (m_duration < 0.0f) {
        return false;
    }
    if (m_time > m_duration) {
        return true;
    }
    return false;
}

boost::shared_ptr<CameraShake> CameraShake::Create(float duration, CameraShakeType type) {
    return boost::shared_ptr<CameraShake>(
        new CameraShake(duration, s_typeParams[type][0], s_typeParams[type][1]));
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
