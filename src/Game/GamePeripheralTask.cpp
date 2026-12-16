#include "Game/GamePeripheralTask.h"
#include "Game/PeripheralManagerImp.h"
#include "Game/UnkObject_80051734.h"
#include "Game/fn_8040D608.h"
#include "Game/fn_8040D640.h"
#include "Game/fn_8040DB6C.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>

using Sonicteam::System::Peripheral::IKeyboardManagerImp;
using Sonicteam::System::Peripheral::IManagerImp;
using Sonicteam::System::Peripheral::Pad2MouseImplementor;
using Sonicteam::System::Peripheral::Pad2Keyboard::Implementor;

extern "C" {
/* Installs manager as the pad manager of array (placeholder name; behaviour inferred from the
 * array's destructor, which deletes the object at 0xB4). */
void fn_8040D8DC(UnkEntryArray_8040DC5C *array, std::auto_ptr<IManagerImp> manager);
/* Installs manager as the keyboard manager of owner (placeholder name; inferred from the owner's
 * destructor, which deletes field_0x60). */
void fn_8040D3F0(Fn8040D594Object *owner, std::auto_ptr<IKeyboardManagerImp> manager);
}

/* The buttons whose hold time field_0x0 counts, in counter order: the four bits of the 0x3C0 group
 * and the four stick directions of the 0x3C0000 group (fn_80349800 tests both groups). */
static const unsigned int s_heldMasks[8] = {
    0x40, 0x80, 0x200, 0x100, 0x40000, 0x80000, 0x200000, 0x100000,
};

const char *GamePeripheralTask::s_name = "GamePeripheralTask";

UnkObject_80051734::UnkObject_80051734() {
    memset(field_0x0, 0, sizeof(field_0x0));
    field_0x118 = false;
    field_0x11C[0] = 0;
    field_0x11C[1] = 1;
    //! @bug The entry pointers are left unset, but fn_8034997C reads them before fn_80349F28
    //! installs the managers; the original relies on the object's zero-filled static storage.
#ifndef SHADOW_MATCHING
    for (int pad = 0; pad < 2; pad++) {
        field_0x20[pad] = NULL;
    }
#endif
}

UnkObject_80051734::~UnkObject_80051734() {
    memset(field_0x0, 0, sizeof(field_0x0));
    for (int pad = 0; pad < 2; pad++) {
        field_0x20[pad] = NULL;
    }
    field_0x118 = false;
}

extern "C" void fn_80349F28(UnkObject_80051734 *object) {
    if (object->field_0x118 == true) {
        return;
    }
    object->field_0x118 = true;

    {
        std::auto_ptr<PJSPeripheral::ManagerImpGc> manager(new PJSPeripheral::ManagerImpGc);
        fn_8040D8DC(fn_80009208(), manager);
        for (unsigned int pad = 0; pad < 2; pad++) {
            object->field_0x20[pad] = fn_8040DB6C(fn_80009208()->m_entries, pad);
        }
    }
    {
        std::auto_ptr<Pad2MouseImplementor> mouse(new Pad2MouseImplementor(3));
        fn_8034A1D4()->fn_8040D640(mouse, 0);
        fn_8034A1D4()->fn_8040D708(0)->fn_8040D850(1.5f);
    }
    {
        Implementor *keyboard = new Implementor(3);
        fn_8040E330(&keyboard->m_keys[4], 0x47);
        fn_8040E330(&keyboard->m_keys[5], 0x48);
        fn_8040E330(&keyboard->m_keys[13], 0x3B);
        std::auto_ptr<Implementor> keyboardOwner(keyboard);
        fn_8040D3F0(fn_80177D1C(), keyboardOwner);
    }
}

extern "C" void fn_80349F24(UnkObject_80051734 *object) {}

/* fabsf through a helper (name inferred). */
static float Abs(float value) {
    return fabsf(value);
}

/* field_0x11C must hold indices of states below 6; they are used unchecked. A counter that
 * reaches 32767 held frames wraps when it is stored back (about nine minutes at 60 Hz). */
extern "C" void fn_8034997C(UnkObject_80051734 *object) {
    for (int pad = 0; pad < 2; pad++) {
        if (object->field_0x20[pad] == NULL) {
            continue;
        }
        unsigned int previousField4 = object->field_0x28[pad].field_0x4;
        unsigned int previousFlags = object->field_0x28[pad].flags;
        object->field_0x28[pad] = *fn_80333094(object->field_0x20[pad]);

        if (object->field_0x28[pad].flags & 0x20) {
            object->field_0x28[pad].flags |= 0x800;
        }
        if (object->field_0x28[pad].field_0x4 & 0x20) {
            object->field_0x28[pad].field_0x4 |= 0x800;
        }
        if (object->field_0x28[pad].field_0x8 & 0x20) {
            object->field_0x28[pad].field_0x8 |= 0x800;
        }
        if (object->field_0x28[pad].field_0xC & 0x20) {
            object->field_0x28[pad].field_0xC |= 0x800;
        }

        if (object->field_0x28[pad].field_0x10.x > 0.5f) {
            object->field_0x28[pad].flags |= 0x200000;
            object->field_0x28[pad].field_0x4 &= ~0x200000;
        } else if (object->field_0x28[pad].field_0x10.x < -0.5f) {
            object->field_0x28[pad].flags |= 0x100000;
            object->field_0x28[pad].field_0x4 &= ~0x100000;
        }
        if (object->field_0x28[pad].field_0x10.y > 0.5f) {
            object->field_0x28[pad].flags |= 0x80000;
            object->field_0x28[pad].field_0x4 &= ~0x80000;
        } else if (object->field_0x28[pad].field_0x10.y < -0.5f) {
            object->field_0x28[pad].flags |= 0x40000;
            object->field_0x28[pad].field_0x4 &= ~0x40000;
        }

        if ((previousField4 & 0x40000) && (object->field_0x28[pad].flags & 0x40000)) {
            object->field_0x28[pad].field_0x8 |= 0x40000;
        }
        if ((previousField4 & 0x80000) && (object->field_0x28[pad].flags & 0x80000)) {
            object->field_0x28[pad].field_0x8 |= 0x80000;
        }
        if ((previousField4 & 0x200000) && (object->field_0x28[pad].flags & 0x200000)) {
            object->field_0x28[pad].field_0x8 |= 0x200000;
        }
        if ((previousField4 & 0x100000) && (object->field_0x28[pad].flags & 0x100000)) {
            object->field_0x28[pad].field_0x8 |= 0x100000;
        }
        if ((previousFlags & 0x40000) && (object->field_0x28[pad].field_0x4 & 0x40000)) {
            object->field_0x28[pad].field_0xC |= 0x40000;
        }
        if ((previousFlags & 0x80000) && (object->field_0x28[pad].field_0x4 & 0x80000)) {
            object->field_0x28[pad].field_0xC |= 0x80000;
        }
        if ((previousFlags & 0x200000) && (object->field_0x28[pad].field_0x4 & 0x200000)) {
            object->field_0x28[pad].field_0xC |= 0x200000;
        }
        if ((previousFlags & 0x100000) && (object->field_0x28[pad].field_0x4 & 0x100000)) {
            object->field_0x28[pad].field_0xC |= 0x100000;
        }

        /* Matching workaround: count is declared outside the loop, before counters; declared
         * in the loop it swaps two registers in five instructions. Revisit with the original
         * source of this update. */
        short count;
        short *counters = object->field_0x0[pad];
        for (int i = 0; i < 8; i++) {
            count = counters[i];
            ++count;
            counters[i] = (object->field_0x28[pad].flags & s_heldMasks[i]) ? count : 0;
        }
    }

    if (object->field_0x11C[0] >= 2 || object->field_0x11C[1] >= 2) {
        Fn8040DD24State *merged = &object->field_0x28[3];
        fn_8040DCE8(merged);
        for (int pad = 0; pad < 2; pad++) {
            if (pad == object->field_0x11C[0] || pad == object->field_0x11C[1]) {
                continue;
            }
            merged->flags |= object->field_0x28[pad].flags;
            merged->field_0x4 |= object->field_0x28[pad].field_0x4;
            merged->field_0x8 |= object->field_0x28[pad].field_0x8;
            merged->field_0xC |= object->field_0x28[pad].field_0xC;
            if (Abs(merged->field_0x10.x) < Abs(object->field_0x28[pad].field_0x10.x)) {
                merged->field_0x10.x = object->field_0x28[pad].field_0x10.x;
            }
            if (Abs(merged->field_0x10.y) < Abs(object->field_0x28[pad].field_0x10.y)) {
                merged->field_0x10.y = object->field_0x28[pad].field_0x10.y;
            }
            if (abs(merged->field_0x18[0]) < abs(object->field_0x28[pad].field_0x18[0])) {
                merged->field_0x18[0] = object->field_0x28[pad].field_0x18[0];
            }
            if (abs(merged->field_0x18[1]) < abs(object->field_0x28[pad].field_0x18[1])) {
                merged->field_0x18[1] = object->field_0x28[pad].field_0x18[1];
            }
            if (Abs(merged->field_0x1C.x) < Abs(object->field_0x28[pad].field_0x1C.x)) {
                merged->field_0x1C.x = object->field_0x28[pad].field_0x1C.x;
            }
            if (Abs(merged->field_0x1C.y) < Abs(object->field_0x28[pad].field_0x1C.y)) {
                merged->field_0x1C.y = object->field_0x28[pad].field_0x1C.y;
            }
            if (abs(merged->field_0x24[0]) < abs(object->field_0x28[pad].field_0x24[0])) {
                merged->field_0x24[0] = object->field_0x28[pad].field_0x24[0];
            }
            if (abs(merged->field_0x24[1]) < abs(object->field_0x28[pad].field_0x24[1])) {
                merged->field_0x24[1] = object->field_0x28[pad].field_0x24[1];
            }
        }
    }

    object->field_0x28[4] = object->field_0x28[object->field_0x11C[0]];
    object->field_0x28[5] = object->field_0x28[object->field_0x11C[1]];
}

/* interval must not be 0 (it is a divisor), and pads 4 and 5 rely on field_0x11C as
 * fn_8034997C does. */
extern "C" bool fn_80349800(UnkObject_80051734 *object, unsigned int pad, unsigned int mask,
                            int delay, int interval) {
    if (mask == 0) {
        return false;
    }
    if (pad == 4 && object->field_0x11C[0] < 2) {
        pad = object->field_0x11C[0];
    } else if (pad == 5) {
        pad = object->field_0x11C[1];
    }

    if (pad < 2) {
        unsigned int pressed = object->field_0x28[pad].field_0x8;
        bool fired;
        if ((mask & pressed) == mask) {
            fired = true;
        } else if ((mask & 0x3C0) != 0 && ((mask & 0x3C0) & pressed) == (mask & 0x3C0)) {
            fired = true;
        } else if ((mask & 0x3C0000) != 0 && ((mask & 0x3C0000) & pressed) == (mask & 0x3C0000)) {
            fired = true;
        } else {
            fired = false;
        }
        if (fired) {
            return true;
        }

        const short *counters = object->field_0x0[pad];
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
            if (fn_80349800(object, i, mask, delay, interval)) {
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
    fn_8040D9EC(fn_80009208());
    fn_8034997C(UnkObjectSingleton_80051734::Instance());
}
