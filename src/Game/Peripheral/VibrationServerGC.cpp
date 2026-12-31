/* Vibration::ServerGC, the GameCube pad motor (USA (GUPE8P) 0x8034EE74-0x8034F1D0). File named
 * after the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Peripheral/Vibration.h"
#include "Game/Peripheral/GamePeripheral.h"
#include <dolphin/pad.h>

using Sonicteam::System::Peripheral::PadEntry;
using Sonicteam::System::Peripheral::SAMPLE_STATUS_OK;

namespace Vibration {

ServerGC::ServerGC(int pad) : Server(pad), m_strength(0.0f), m_pulseAccum(0.0f) {
    m_flags.Clear();
}

ServerGC::~ServerGC() {}

void ServerGC::Start(float left, float right) {
    if (m_flags.Test(FLAG_STOP_PENDING)) {
        return;
    }

    m_strength = left + right;
    if (m_strength > 0.8f) {
        m_flags.Set(FLAG_RUN);
        m_flags.Reset(FLAG_PULSE);
        m_pulseAccum = 0.0f;
    } else if (m_strength < 0.2f) {
        m_flags.Reset(FLAG_RUN);
        m_flags.Reset(FLAG_PULSE);
        m_pulseAccum = 0.0f;
    } else {
        m_flags.Reset(FLAG_RUN);
        m_flags.Set(FLAG_PULSE);
        m_pulseAccum += m_strength;
    }
    m_flags.Set(FLAG_START_PENDING);
}

void ServerGC::Stop() {
    m_flags.Reset(FLAG_START_PENDING);
    m_flags.Set(FLAG_STOP_PENDING);
    m_flags.Reset(FLAG_RUN);
    m_flags.Reset(FLAG_PULSE);
    m_strength = 0.0f;
    m_pulseAccum = 0.0f;
}

void ServerGC::Update(float dt) {
    int pad = m_pad;
    GamePeripheral *input = GamePeripheralSingleton::Instance();
    PadEntry *entry = input->m_entries[pad];
    if (entry && entry->status == SAMPLE_STATUS_OK) {
        if (m_flags.Test(FLAG_STOP_PENDING)) {
            if (m_flags.Test(FLAG_MOTOR_DRIVEN)) {
                PADControlMotor(m_pad, PAD_MOTOR_STOP_HARD);
                m_flags.Reset(FLAG_MOTOR_DRIVEN);
                m_flags.Reset(FLAG_STOP_PENDING);
            } else {
                m_flags.Reset(FLAG_STOP_PENDING);
            }
        } else if (m_flags.Test(FLAG_START_PENDING)) {
            bool on = m_flags.Test(FLAG_RUN);
            if (m_flags.Test(FLAG_PULSE) && m_pulseAccum > 0.8f) {
                m_pulseAccum = 0.0f;
                on = true;
            }
            if (on) {
                PADControlMotor(m_pad, PAD_MOTOR_RUMBLE);
            } else {
                PADControlMotor(m_pad, PAD_MOTOR_STOP);
            }
            m_flags.Set(FLAG_MOTOR_DRIVEN);
            m_flags.Reset(FLAG_START_PENDING);
        }
    }
}

} // namespace Vibration
