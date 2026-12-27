#include "Game/GamePeripheralTask.h"
#include "Game/PeripheralManagerImp.h"
#include "Game/UnkObject_80051734.h"
#include "Game/KeyboardManager.h"
#include "Game/MouseManager.h"
#include "Game/PadManager.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>

using Sonicteam::System::Peripheral::IKeyboardManagerImp;
using Sonicteam::System::Peripheral::IManagerImp;
using Sonicteam::System::Peripheral::IMouseManagerImp;
using Sonicteam::System::Peripheral::Pad2MouseImplementor;
using Sonicteam::System::Peripheral::PadState;
using Sonicteam::System::Peripheral::Pad2Keyboard::Implementor;

/* The buttons whose hold time m_holdFrames counts, in counter order: the four bits of the 0x3C0
 * group and the four stick directions of the 0x3C0000 group (TestPadMaskRepeat tests both
 * groups). */
static const unsigned int s_heldMasks[8] = {
    0x40, 0x80, 0x200, 0x100, 0x40000, 0x80000, 0x200000, 0x100000,
};

const char *GamePeripheralTask::s_name = "GamePeripheralTask";

UnkObject_80051734::UnkObject_80051734() {
    memset(m_holdFrames, 0, sizeof(m_holdFrames));
    m_initialized = false;
    m_userPads[0] = 0;
    m_userPads[1] = 1;
}

UnkObject_80051734::~UnkObject_80051734() {
    memset(m_holdFrames, 0, sizeof(m_holdFrames));
    for (int pad = 0; pad < 2; pad++) {
        m_entries[pad] = NULL;
    }
    m_initialized = false;
}

void UnkObject_80051734::Initialize() {
    if (m_initialized == true) {
        return;
    }
    m_initialized = true;

    {
        std::auto_ptr<IManagerImp> manager(new PJSPeripheral::ManagerImpGc);
        fn_80009208()->SetManager(manager);
        for (unsigned int pad = 0; pad < 2; pad++) {
            m_entries[pad] = fn_80009208()->GetEntry(pad);
        }
    }
    {
        std::auto_ptr<IMouseManagerImp> mouse(new Pad2MouseImplementor(3));
        fn_8034A1D4()->SetManager(mouse, 0);
        fn_8034A1D4()->GetEntry(0)->SetMoveScale(1.5f);
    }
    {
        Implementor *keyboard = new Implementor(3);
        keyboard->m_keys[4].SetKey(0x47);
        keyboard->m_keys[5].SetKey(0x48);
        keyboard->m_keys[13].SetKey(0x3B);
        std::auto_ptr<IKeyboardManagerImp> keyboardOwner(keyboard);
        fn_80177D1C()->SetManager(keyboardOwner);
    }
}

void UnkObject_80051734::Finalize() {}

/* m_userPads must hold indices of states below 6; they are used unchecked. A counter that
 * reaches 32767 held frames wraps when it is stored back (about nine minutes at 60 Hz). */
void UnkObject_80051734::Update() {
    for (int pad = 0; pad < 2; pad++) {
        if (m_entries[pad] == NULL) {
            continue;
        }
        unsigned int previousNotHeld = m_states[pad].notHeld;
        unsigned int previousHeld = m_states[pad].held;
        m_states[pad] = *GetPadEntryState(m_entries[pad]);

        if (m_states[pad].held & 0x20) {
            m_states[pad].held |= 0x800;
        }
        if (m_states[pad].notHeld & 0x20) {
            m_states[pad].notHeld |= 0x800;
        }
        if (m_states[pad].pressed & 0x20) {
            m_states[pad].pressed |= 0x800;
        }
        if (m_states[pad].released & 0x20) {
            m_states[pad].released |= 0x800;
        }

        if (m_states[pad].stick.x > 0.5f) {
            m_states[pad].held |= 0x200000;
            m_states[pad].notHeld &= ~0x200000;
        } else if (m_states[pad].stick.x < -0.5f) {
            m_states[pad].held |= 0x100000;
            m_states[pad].notHeld &= ~0x100000;
        }
        if (m_states[pad].stick.y > 0.5f) {
            m_states[pad].held |= 0x80000;
            m_states[pad].notHeld &= ~0x80000;
        } else if (m_states[pad].stick.y < -0.5f) {
            m_states[pad].held |= 0x40000;
            m_states[pad].notHeld &= ~0x40000;
        }

        if ((previousNotHeld & 0x40000) && (m_states[pad].held & 0x40000)) {
            m_states[pad].pressed |= 0x40000;
        }
        if ((previousNotHeld & 0x80000) && (m_states[pad].held & 0x80000)) {
            m_states[pad].pressed |= 0x80000;
        }
        if ((previousNotHeld & 0x200000) && (m_states[pad].held & 0x200000)) {
            m_states[pad].pressed |= 0x200000;
        }
        if ((previousNotHeld & 0x100000) && (m_states[pad].held & 0x100000)) {
            m_states[pad].pressed |= 0x100000;
        }
        if ((previousHeld & 0x40000) && (m_states[pad].notHeld & 0x40000)) {
            m_states[pad].released |= 0x40000;
        }
        if ((previousHeld & 0x80000) && (m_states[pad].notHeld & 0x80000)) {
            m_states[pad].released |= 0x80000;
        }
        if ((previousHeld & 0x200000) && (m_states[pad].notHeld & 0x200000)) {
            m_states[pad].released |= 0x200000;
        }
        if ((previousHeld & 0x100000) && (m_states[pad].notHeld & 0x100000)) {
            m_states[pad].released |= 0x100000;
        }

        /* Matching workaround: count is declared outside the loop, before counters; declared
         * in the loop it swaps registers in five instructions. Revisit with the original
         * source of this update. */
        short count;
        short *counters = m_holdFrames[pad];
        for (int i = 0; i < 8; i++) {
            count = counters[i];
            if (m_states[pad].held & s_heldMasks[i]) {
                ++count;
            } else {
                count = 0;
            }
            counters[i] = count;
        }
    }

    if (m_userPads[0] >= 2 || m_userPads[1] >= 2) {
        PadState *merged = &m_states[3];
        merged->Reset();
        for (int pad = 0; pad < 2; pad++) {
            if (pad == m_userPads[0] || pad == m_userPads[1]) {
                continue;
            }
            merged->held |= m_states[pad].held;
            merged->notHeld |= m_states[pad].notHeld;
            merged->pressed |= m_states[pad].pressed;
            merged->released |= m_states[pad].released;
            if (std::abs(merged->stick.x) < std::abs(m_states[pad].stick.x)) {
                merged->stick.x = m_states[pad].stick.x;
            }
            if (std::abs(merged->stick.y) < std::abs(m_states[pad].stick.y)) {
                merged->stick.y = m_states[pad].stick.y;
            }
            if (abs(merged->stick.raw[0]) < abs(m_states[pad].stick.raw[0])) {
                merged->stick.raw[0] = m_states[pad].stick.raw[0];
            }
            if (abs(merged->stick.raw[1]) < abs(m_states[pad].stick.raw[1])) {
                merged->stick.raw[1] = m_states[pad].stick.raw[1];
            }
            if (std::abs(merged->substick.x) < std::abs(m_states[pad].substick.x)) {
                merged->substick.x = m_states[pad].substick.x;
            }
            if (std::abs(merged->substick.y) < std::abs(m_states[pad].substick.y)) {
                merged->substick.y = m_states[pad].substick.y;
            }
            if (abs(merged->substick.raw[0]) < abs(m_states[pad].substick.raw[0])) {
                merged->substick.raw[0] = m_states[pad].substick.raw[0];
            }
            if (abs(merged->substick.raw[1]) < abs(m_states[pad].substick.raw[1])) {
                merged->substick.raw[1] = m_states[pad].substick.raw[1];
            }
        }
    }

    m_states[4] = m_states[m_userPads[0]];
    m_states[5] = m_states[m_userPads[1]];
}

/* interval must not be 0 (it is a divisor), and pads 4 and 5 rely on m_userPads as Update
 * does. */
bool UnkObject_80051734::TestPadMaskRepeat(unsigned int pad, unsigned int mask, int delay,
                                           int interval) const {
    if (mask == 0) {
        return false;
    }
    if (pad == 4 && m_userPads[0] < 2) {
        pad = m_userPads[0];
    } else if (pad == 5) {
        pad = m_userPads[1];
    }

    if (pad < 2) {
        if (TestPadMask(pad, mask)) {
            return true;
        }

        const short *counters = m_holdFrames[pad];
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
    fn_80009208()->Update();
    UnkObjectSingleton_80051734::Instance()->Update();
}
