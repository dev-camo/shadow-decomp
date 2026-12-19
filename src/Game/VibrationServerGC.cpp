/* Vibration::ServerGC, the GameCube pad motor (USA (GUPE8P) 0x8034EE74-0x8034F1D0). File named
 * after the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Vibration.h"
#include "Game/UnkObject_80051734.h"
#include <dolphin/pad.h>

namespace Vibration {

ServerGC::ServerGC(int pad) : Server(pad), field_0xC(0.0f), field_0x10(0.0f) {
    field_0x8.Clear();
}

ServerGC::~ServerGC() {}

void ServerGC::Start(float left, float right) {
    if (field_0x8.Test(1)) {
        return;
    }

    field_0xC = left + right;
    if (field_0xC > 0.8f) {
        field_0x8.Set(3);
        field_0x8.Reset(4);
        field_0x10 = 0.0f;
    } else if (field_0xC < 0.2f) {
        field_0x8.Reset(3);
        field_0x8.Reset(4);
        field_0x10 = 0.0f;
    } else {
        field_0x8.Reset(3);
        field_0x8.Set(4);
        field_0x10 += field_0xC;
    }
    field_0x8.Set(0);
}

void ServerGC::Stop() {
    field_0x8.Reset(0);
    field_0x8.Set(1);
    field_0x8.Reset(3);
    field_0x8.Reset(4);
    field_0xC = 0.0f;
    field_0x10 = 0.0f;
}

void ServerGC::Update(float dt) {
    int pad = m_pad;
    UnkObject_80051734 *input = UnkObjectSingleton_80051734::Instance();
    Fn8040DB6CEntry *entry = input->field_0x20[pad];
    if (entry != 0 && entry->field_0x28 == 0) {
        if (field_0x8.Test(1)) {
            if (field_0x8.Test(2)) {
                PADControlMotor(m_pad, PAD_MOTOR_STOP_HARD);
                field_0x8.Reset(2);
                field_0x8.Reset(1);
            } else {
                field_0x8.Reset(1);
            }
        } else if (field_0x8.Test(0)) {
            bool on = field_0x8.Test(3);
            if (field_0x8.Test(4) && field_0x10 > 0.8f) {
                field_0x10 = 0.0f;
                on = true;
            }
            if (on) {
                PADControlMotor(m_pad, PAD_MOTOR_RUMBLE);
            } else {
                PADControlMotor(m_pad, PAD_MOTOR_STOP);
            }
            field_0x8.Set(2);
            field_0x8.Reset(0);
        }
    }
}

} // namespace Vibration
