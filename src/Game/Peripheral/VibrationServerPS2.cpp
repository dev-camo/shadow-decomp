/* Vibration::ServerPS2 drives the two pad motors in the USA PS2 release (SLUS_212.61,
 * 0x65B240 to 0x65B6A0). The file name follows the class name. */
#include "Game/Peripheral/Vibration.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Math/MinMax.h"
#include <cstring>

/* Names and signatures inferred. At 0x65D9D0 the pad index selects a handle. At 0x62D500
 * the driver copies the two buffers into one request and returns the result of the call
 * at 0x62D5C4. Both call sites in Update test for 1. */
extern "C" int GetPadHandlePS2(int pad);
extern "C" int SendPadCommandPS2(int handle, int commandSize, const u8 *command, int dataSize,
                                 const u8 *data);

using Sonicteam::System::Peripheral::PadEntry;
using Sonicteam::System::Peripheral::SAMPLE_STATUS_OK;

namespace Vibration {

ServerPS2::ServerPS2(int pad) : Server(pad), m_flags(0), m_strength(0.0f), m_pulseAccum(0.0f) {}

ServerPS2::~ServerPS2() {}

void ServerPS2::Start(float left, float right) {
    if (m_flags.Test(FLAG_STOP_PENDING)) {
        return;
    }

    m_strength = left;
    if (right > 0.8f) {
        m_flags.Set(FLAG_RUN);
        m_flags.Reset(FLAG_PULSE);
        m_pulseAccum = 0.0f;
    } else if (right < 0.1f) {
        m_flags.Reset(FLAG_RUN);
        m_flags.Reset(FLAG_PULSE);
        m_pulseAccum = 0.0f;
    } else {
        m_flags.Reset(FLAG_RUN);
        m_flags.Set(FLAG_PULSE);
        m_pulseAccum += right;
    }
    m_flags.Set(FLAG_START_PENDING);
}

void ServerPS2::Stop() {
    m_flags.Reset(FLAG_START_PENDING);
    m_flags.Set(FLAG_STOP_PENDING);
    m_flags.Reset(FLAG_RUN);
    m_flags.Reset(FLAG_PULSE);
    m_pulseAccum = 0.0f;
}

void ServerPS2::Update(float dt) {
    const u8 kSetMotors = 3;

    int pad = m_pad;
    GamePeripheral *input = GamePeripheralSingleton::Instance();
    PadEntry *entry = input->m_entries[pad];
    if (!entry || entry->status != SAMPLE_STATUS_OK) {
        return;
    }

    if (m_flags.Test(FLAG_STOP_PENDING)) {
        if (m_flags.Test(FLAG_MOTOR_DRIVEN)) {
            u8 command[1];
            u8 values[2];
            command[0] = kSetMotors;
            /* Both paths clear the buffer before writing the bytes (0x65B2C8, 0x65B3D4). */
            std::memset(values, 0, sizeof(values));
            values[0] = 0;
            values[1] = 0;

            int handle = GetPadHandlePS2(m_pad);
            if (handle >= 0 &&
                SendPadCommandPS2(handle, sizeof(command), command, sizeof(values), values) == 1) {
                m_flags.Reset(FLAG_MOTOR_DRIVEN);
                m_flags.Reset(FLAG_STOP_PENDING);
            }
        } else {
            m_flags.Reset(FLAG_STOP_PENDING);
        }
    } else if (m_flags.Test(FLAG_START_PENDING)) {
        u8 command[1];
        u8 values[2];
        const int maxStrength = 255;
        int strength = static_cast<int>(maxStrength * m_strength);
        strength = Clamp(strength, 0, maxStrength);
        u8 left = static_cast<u8>(strength);
        bool right = m_flags.Test(FLAG_RUN);
        if (m_flags.Test(FLAG_PULSE) && m_pulseAccum > 0.8f) {
            m_pulseAccum = 0.0f;
            right = true;
        }

        command[0] = kSetMotors;
        std::memset(values, 0, sizeof(values));
        /* Bit 0 runs the right motor. Bits 1 to 8 give the left motor's strength. */
        values[0] = left << 1;
        values[1] = left >> 7;
        values[0] |= right ? 1 : 0;

        int handle = GetPadHandlePS2(m_pad);
        if (handle >= 0 &&
            SendPadCommandPS2(handle, sizeof(command), command, sizeof(values), values) == 1) {
            m_flags.Set(FLAG_MOTOR_DRIVEN);
            m_flags.Reset(FLAG_START_PENDING);
        }
    }
}

} // namespace Vibration
