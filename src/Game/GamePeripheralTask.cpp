#include "Game/GamePeripheralTask.h"
#include "Game/PeripheralManagerImp.h"
#include "Game/UnkObject_80051734.h"
#include "Game/fn_8040D608.h"
#include "Game/fn_8040D640.h"
#include "Game/fn_8040D8DC.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>

using Sonicteam::System::Peripheral::IKeyboardManagerImp;
using Sonicteam::System::Peripheral::IManagerImp;
using Sonicteam::System::Peripheral::IMouseManagerImp;
using Sonicteam::System::Peripheral::Pad2MouseImplementor;
using Sonicteam::System::Peripheral::Pad2Keyboard::Implementor;

/* The buttons whose hold time field_0x0 counts, in counter order: the four bits of the 0x3C0 group
 * and the four stick directions of the 0x3C0000 group (TestPadMaskRepeat tests both groups). */
static const unsigned int s_heldMasks[8] = {
    0x40, 0x80, 0x200, 0x100, 0x40000, 0x80000, 0x200000, 0x100000,
};

const char *GamePeripheralTask::s_name = "GamePeripheralTask";

UnkObject_80051734::UnkObject_80051734() {
    memset(field_0x0, 0, sizeof(field_0x0));
    field_0x118 = false;
    field_0x11C[0] = 0;
    field_0x11C[1] = 1;
}

UnkObject_80051734::~UnkObject_80051734() {
    memset(field_0x0, 0, sizeof(field_0x0));
    for (int pad = 0; pad < 2; pad++) {
        field_0x20[pad] = NULL;
    }
    field_0x118 = false;
}

void UnkObject_80051734::Initialize() {
    if (field_0x118 == true) {
        return;
    }
    field_0x118 = true;

    {
        std::auto_ptr<IManagerImp> manager(new PJSPeripheral::ManagerImpGc);
        fn_80009208()->fn_8040D8DC(manager);
        for (unsigned int pad = 0; pad < 2; pad++) {
            field_0x20[pad] = fn_80009208()->fn_8040DB6C(pad);
        }
    }
    {
        std::auto_ptr<IMouseManagerImp> mouse(new Pad2MouseImplementor(3));
        fn_8034A1D4()->fn_8040D640(mouse, 0);
        fn_8034A1D4()->fn_8040D708(0)->fn_8040D850(1.5f);
    }
    {
        Implementor *keyboard = new Implementor(3);
        keyboard->m_keys[4].SetKey(0x47);
        keyboard->m_keys[5].SetKey(0x48);
        keyboard->m_keys[13].SetKey(0x3B);
        std::auto_ptr<IKeyboardManagerImp> keyboardOwner(keyboard);
        fn_80177D1C()->fn_8040D3F0(keyboardOwner);
    }
}

void UnkObject_80051734::Finalize() {}

/* fabsf through a helper (name inferred). */
static float Abs(float value) {
    return fabsf(value);
}

/* field_0x11C must hold indices of states below 6; they are used unchecked. A counter that
 * reaches 32767 held frames wraps when it is stored back (about nine minutes at 60 Hz). */
void UnkObject_80051734::Update() {
    for (int pad = 0; pad < 2; pad++) {
        if (field_0x20[pad] == NULL) {
            continue;
        }
        unsigned int previousField4 = field_0x28[pad].field_0x4;
        unsigned int previousFlags = field_0x28[pad].flags;
        field_0x28[pad] = *fn_80333094(field_0x20[pad]);

        if (field_0x28[pad].flags & 0x20) {
            field_0x28[pad].flags |= 0x800;
        }
        if (field_0x28[pad].field_0x4 & 0x20) {
            field_0x28[pad].field_0x4 |= 0x800;
        }
        if (field_0x28[pad].field_0x8 & 0x20) {
            field_0x28[pad].field_0x8 |= 0x800;
        }
        if (field_0x28[pad].field_0xC & 0x20) {
            field_0x28[pad].field_0xC |= 0x800;
        }

        if (field_0x28[pad].field_0x10.x > 0.5f) {
            field_0x28[pad].flags |= 0x200000;
            field_0x28[pad].field_0x4 &= ~0x200000;
        } else if (field_0x28[pad].field_0x10.x < -0.5f) {
            field_0x28[pad].flags |= 0x100000;
            field_0x28[pad].field_0x4 &= ~0x100000;
        }
        if (field_0x28[pad].field_0x10.y > 0.5f) {
            field_0x28[pad].flags |= 0x80000;
            field_0x28[pad].field_0x4 &= ~0x80000;
        } else if (field_0x28[pad].field_0x10.y < -0.5f) {
            field_0x28[pad].flags |= 0x40000;
            field_0x28[pad].field_0x4 &= ~0x40000;
        }

        if ((previousField4 & 0x40000) && (field_0x28[pad].flags & 0x40000)) {
            field_0x28[pad].field_0x8 |= 0x40000;
        }
        if ((previousField4 & 0x80000) && (field_0x28[pad].flags & 0x80000)) {
            field_0x28[pad].field_0x8 |= 0x80000;
        }
        if ((previousField4 & 0x200000) && (field_0x28[pad].flags & 0x200000)) {
            field_0x28[pad].field_0x8 |= 0x200000;
        }
        if ((previousField4 & 0x100000) && (field_0x28[pad].flags & 0x100000)) {
            field_0x28[pad].field_0x8 |= 0x100000;
        }
        if ((previousFlags & 0x40000) && (field_0x28[pad].field_0x4 & 0x40000)) {
            field_0x28[pad].field_0xC |= 0x40000;
        }
        if ((previousFlags & 0x80000) && (field_0x28[pad].field_0x4 & 0x80000)) {
            field_0x28[pad].field_0xC |= 0x80000;
        }
        if ((previousFlags & 0x200000) && (field_0x28[pad].field_0x4 & 0x200000)) {
            field_0x28[pad].field_0xC |= 0x200000;
        }
        if ((previousFlags & 0x100000) && (field_0x28[pad].field_0x4 & 0x100000)) {
            field_0x28[pad].field_0xC |= 0x100000;
        }

        /* Matching workaround: count is declared outside the loop, before counters; declared
         * in the loop it swaps registers in five instructions. Revisit with the original
         * source of this update. */
        short count;
        short *counters = field_0x0[pad];
        for (int i = 0; i < 8; i++) {
            count = counters[i];
            if (field_0x28[pad].flags & s_heldMasks[i]) {
                ++count;
            } else {
                count = 0;
            }
            counters[i] = count;
        }
    }

    if (field_0x11C[0] >= 2 || field_0x11C[1] >= 2) {
        Fn8040DD24State *merged = &field_0x28[3];
        fn_8040DCE8(merged);
        for (int pad = 0; pad < 2; pad++) {
            if (pad == field_0x11C[0] || pad == field_0x11C[1]) {
                continue;
            }
            merged->flags |= field_0x28[pad].flags;
            merged->field_0x4 |= field_0x28[pad].field_0x4;
            merged->field_0x8 |= field_0x28[pad].field_0x8;
            merged->field_0xC |= field_0x28[pad].field_0xC;
            if (Abs(merged->field_0x10.x) < Abs(field_0x28[pad].field_0x10.x)) {
                merged->field_0x10.x = field_0x28[pad].field_0x10.x;
            }
            if (Abs(merged->field_0x10.y) < Abs(field_0x28[pad].field_0x10.y)) {
                merged->field_0x10.y = field_0x28[pad].field_0x10.y;
            }
            if (abs(merged->field_0x10.raw[0]) < abs(field_0x28[pad].field_0x10.raw[0])) {
                merged->field_0x10.raw[0] = field_0x28[pad].field_0x10.raw[0];
            }
            if (abs(merged->field_0x10.raw[1]) < abs(field_0x28[pad].field_0x10.raw[1])) {
                merged->field_0x10.raw[1] = field_0x28[pad].field_0x10.raw[1];
            }
            if (Abs(merged->field_0x1C.x) < Abs(field_0x28[pad].field_0x1C.x)) {
                merged->field_0x1C.x = field_0x28[pad].field_0x1C.x;
            }
            if (Abs(merged->field_0x1C.y) < Abs(field_0x28[pad].field_0x1C.y)) {
                merged->field_0x1C.y = field_0x28[pad].field_0x1C.y;
            }
            if (abs(merged->field_0x1C.raw[0]) < abs(field_0x28[pad].field_0x1C.raw[0])) {
                merged->field_0x1C.raw[0] = field_0x28[pad].field_0x1C.raw[0];
            }
            if (abs(merged->field_0x1C.raw[1]) < abs(field_0x28[pad].field_0x1C.raw[1])) {
                merged->field_0x1C.raw[1] = field_0x28[pad].field_0x1C.raw[1];
            }
        }
    }

    field_0x28[4] = field_0x28[field_0x11C[0]];
    field_0x28[5] = field_0x28[field_0x11C[1]];
}

/* interval must not be 0 (it is a divisor), and pads 4 and 5 rely on field_0x11C as Update
 * does. */
bool UnkObject_80051734::TestPadMaskRepeat(unsigned int pad, unsigned int mask, int delay,
                                           int interval) const {
    if (mask == 0) {
        return false;
    }
    if (pad == 4 && field_0x11C[0] < 2) {
        pad = field_0x11C[0];
    } else if (pad == 5) {
        pad = field_0x11C[1];
    }

    if (pad < 2) {
        if (TestPadMask(pad, mask)) {
            return true;
        }

        const short *counters = field_0x0[pad];
        for (int i = 0; i < 8; i++) {
            if (mask & s_heldMasks[i]) {
                int frames = counters[i] - (delay + 1);
                if (frames >= 0 && frames % interval == 0) {
                    return true;
                }
            }
        }
    } else {
        for (int i = 0; i < 2; i++) {
            if (TestPadMaskRepeat(i, mask, delay, interval)) {
                return true;
            }
        }
    }
    return false;
}

GamePeripheralTask::GamePeripheralTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

GamePeripheralTask::~GamePeripheralTask() {}

void GamePeripheralTask::Update(float dt) {
    fn_80009208()->fn_8040D9EC();
    UnkObjectSingleton_80051734::Instance()->Update();
}
