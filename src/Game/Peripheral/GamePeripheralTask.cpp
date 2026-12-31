#include "Game/Peripheral/GamePeripheralTask.h"
#include "Game/Peripheral/PeripheralManagerImp.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Peripheral/KeyboardManager.h"
#include "Game/Peripheral/MouseManager.h"
#include "Game/Peripheral/PadManager.h"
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

/* The buttons whose hold time m_holdFrames counts, in counter order: the directions of the control
 * pad and those of the stick. */
static const unsigned int s_heldMasks[8] = {
    PadState::BUTTON_UP, PadState::BUTTON_DOWN, PadState::BUTTON_RIGHT, PadState::BUTTON_LEFT,
    PadState::STICK_UP,  PadState::STICK_DOWN,  PadState::STICK_RIGHT,  PadState::STICK_LEFT,
};

const char *GamePeripheralTask::s_name = "GamePeripheralTask";

GamePeripheral::GamePeripheral() {
    memset(m_holdFrames, 0, sizeof(m_holdFrames));
    m_initialized = false;
    m_userPads[0] = 0;
    m_userPads[1] = 1;
}

GamePeripheral::~GamePeripheral() {
    memset(m_holdFrames, 0, sizeof(m_holdFrames));
    for (int pad = 0; pad < sizeof(m_entries) / sizeof(m_entries[0]); pad++) {
        m_entries[pad] = NULL;
    }
    m_initialized = false;
}

void GamePeripheral::Initialize() {
    if (m_initialized == true) {
        return;
    }
    m_initialized = true;

    {
        std::auto_ptr<IManagerImp> manager(new PJSPeripheral::ManagerImpGc);
        GetPadManager()->SetManager(manager);
        for (unsigned int pad = 0; pad < 2; pad++) {
            m_entries[pad] = GetPadManager()->GetEntry(pad);
        }
    }
    {
        std::auto_ptr<IMouseManagerImp> mouse(new Pad2MouseImplementor(3));
        GetMouseManager()->SetManager(mouse, 0);
        GetMouseManager()->GetEntry(0)->SetMoveScale(1.5f);
    }
    {
        /* Scroll Lock for Y, Pause for Z and F2 for R. */
        Implementor *keyboard = new Implementor(3);
        keyboard->m_keys[4].SetKey(0x47);
        keyboard->m_keys[5].SetKey(0x48);
        keyboard->m_keys[13].SetKey(0x3B);
        std::auto_ptr<IKeyboardManagerImp> keyboardOwner(keyboard);
        GetKeyboardManager()->SetManager(keyboardOwner);
    }
}

void GamePeripheral::Finalize() {}

/* m_userPads must hold indices of states below 6; they are used unchecked. A counter that
 * reaches 32767 held frames wraps when it is stored back (about nine minutes at 60 Hz). */
void GamePeripheral::Update() {
    for (int pad = 0; pad < 2; pad++) {
        if (!m_entries[pad]) {
            continue;
        }
        unsigned int previousNotHeld = m_states[pad].notHeld;
        unsigned int previousHeld = m_states[pad].held;
        m_states[pad] = m_entries[pad]->GetState();

        if (m_states[pad].held & PadState::BUTTON_Z) {
            m_states[pad].held |= PadState::BUTTON_SELECT;
        }
        if (m_states[pad].notHeld & PadState::BUTTON_Z) {
            m_states[pad].notHeld |= PadState::BUTTON_SELECT;
        }
        if (m_states[pad].pressed & PadState::BUTTON_Z) {
            m_states[pad].pressed |= PadState::BUTTON_SELECT;
        }
        if (m_states[pad].released & PadState::BUTTON_Z) {
            m_states[pad].released |= PadState::BUTTON_SELECT;
        }

        if (m_states[pad].stick.x > 0.5f) {
            m_states[pad].held |= PadState::STICK_RIGHT;
            m_states[pad].notHeld &= ~PadState::STICK_RIGHT;
        } else if (m_states[pad].stick.x < -0.5f) {
            m_states[pad].held |= PadState::STICK_LEFT;
            m_states[pad].notHeld &= ~PadState::STICK_LEFT;
        }
        if (m_states[pad].stick.y > 0.5f) {
            m_states[pad].held |= PadState::STICK_DOWN;
            m_states[pad].notHeld &= ~PadState::STICK_DOWN;
        } else if (m_states[pad].stick.y < -0.5f) {
            m_states[pad].held |= PadState::STICK_UP;
            m_states[pad].notHeld &= ~PadState::STICK_UP;
        }

        if ((previousNotHeld & PadState::STICK_UP) && (m_states[pad].held & PadState::STICK_UP)) {
            m_states[pad].pressed |= PadState::STICK_UP;
        }
        if ((previousNotHeld & PadState::STICK_DOWN) &&
            (m_states[pad].held & PadState::STICK_DOWN)) {
            m_states[pad].pressed |= PadState::STICK_DOWN;
        }
        if ((previousNotHeld & PadState::STICK_RIGHT) &&
            (m_states[pad].held & PadState::STICK_RIGHT)) {
            m_states[pad].pressed |= PadState::STICK_RIGHT;
        }
        if ((previousNotHeld & PadState::STICK_LEFT) &&
            (m_states[pad].held & PadState::STICK_LEFT)) {
            m_states[pad].pressed |= PadState::STICK_LEFT;
        }
        if ((previousHeld & PadState::STICK_UP) && (m_states[pad].notHeld & PadState::STICK_UP)) {
            m_states[pad].released |= PadState::STICK_UP;
        }
        if ((previousHeld & PadState::STICK_DOWN) &&
            (m_states[pad].notHeld & PadState::STICK_DOWN)) {
            m_states[pad].released |= PadState::STICK_DOWN;
        }
        if ((previousHeld & PadState::STICK_RIGHT) &&
            (m_states[pad].notHeld & PadState::STICK_RIGHT)) {
            m_states[pad].released |= PadState::STICK_RIGHT;
        }
        if ((previousHeld & PadState::STICK_LEFT) &&
            (m_states[pad].notHeld & PadState::STICK_LEFT)) {
            m_states[pad].released |= PadState::STICK_LEFT;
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
bool GamePeripheral::IsPressedOrRepeated(unsigned int pad, unsigned int buttons, int delay,
                                         int interval) const {
    if (buttons == 0) {
        return false;
    }
    if (pad == 4 && m_userPads[0] < 2) {
        pad = m_userPads[0];
    } else if (pad == 5) {
        pad = m_userPads[1];
    }

    if (pad < 2) {
        if (IsPressed(pad, buttons)) {
            return true;
        }

        const short *counters = m_holdFrames[pad];
        for (int i = 0; i < 8; i++) {
            if (buttons & s_heldMasks[i]) {
                int frames = counters[i] - (delay + 1);
                if (frames >= 0 && frames % interval == 0) {
                    return true;
                }
            }
        }
    } else {
        for (int i = 0; i < 2; i++) {
            if (IsPressedOrRepeated(i, buttons, delay, interval)) {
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
    GetPadManager()->Update();
    GamePeripheralSingleton::Instance()->Update();
}
