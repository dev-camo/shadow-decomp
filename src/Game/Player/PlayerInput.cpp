/* Player::PlayerInput: the sticks and buttons of a user's pad (class and file name inferred). */
#include "Game/Player/PlayerInput.h"
#include "Game/Math/MinMax.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Peripheral/PadManager.h"

using Sonicteam::System::Peripheral::PadEntry;
using Sonicteam::System::Peripheral::PadState;

namespace Player {

/* The pad's button for each bit of m_buttons. */
static const u32 s_buttonMasks[22] = {
    PadState::BUTTON_START, PadState::BUTTON_START, PadState::BUTTON_B,    PadState::BUTTON_A,
    PadState::BUTTON_A,     PadState::BUTTON_B,     PadState::BUTTON_X,    PadState::BUTTON_Y,
    PadState::BUTTON_R,     PadState::BUTTON_LEFT,  PadState::BUTTON_DOWN, PadState::BUTTON_RIGHT,
    PadState::BUTTON_UP,    PadState::BUTTON_DOWN,  PadState::BUTTON_LEFT, PadState::BUTTON_RIGHT,
    PadState::BUTTON_Z,     PadState::BUTTON_C,     PadState::BUTTON_L,    PadState::BUTTON_R,
    PadState::BUTTON_L2,    PadState::BUTTON_R2,
};

PlayerInput::PlayerInput()
    : m_pad(0), m_padIndex(-1), m_buttons(0), m_buttonsUp(0), m_pressed(0), m_released(0),
      m_idleTime(0.0f) {
    for (int i = 0; i < 22; ++i) {
        m_buttonMasks[i] = s_buttonMasks[i];
    }
}

PlayerInput::~PlayerInput() {}

void PlayerInput::SetUser(int index) {
    const GamePeripheral *mapping = GamePeripheralSingleton::Instance();
    m_padIndex = mapping->m_userPads[index];

    if (m_padIndex < 2) {
        m_pad = GetPadManager()->GetEntry(m_padIndex);
    } else {
        m_pad = 0;
    }
}

void PlayerInput::Update(float dt) {
    m_idleTime += dt;
    m_idleTime = Min(m_idleTime, 1000.0f);
    m_previousButtons = m_buttons;
    m_buttons = 0;
    PadEntry *entry = m_pad;
    if (entry) {
        u32 flags = entry->state.held;
        const u32 *mask = m_buttonMasks;
        u32 bit = 1;
        for (int i = 0; i < 22; ++i) {
            if (flags & *mask) {
                m_buttons |= bit;
            }
            bit <<= 1;
            ++mask;
        }
        m_stick.x = entry->state.stick.x;
        m_stick.y = entry->state.stick.y;
        m_subStick.x = entry->state.substick.x;
        m_subStick.y = entry->state.substick.y;
        if (m_stick.LengthSquared() > 1.0f) {
            m_stick.Normalize();
        }
        if (m_subStick.LengthSquared() > 1.0f) {
            m_subStick.Normalize();
        }
        /* The stick counts as moved unless its squared length is below 0.0001f. The original
         * branches on the result of that comparison alone; >= would add a cror. */
        if (m_buttons != 0 || !(m_stick.x * m_stick.x + m_stick.y * m_stick.y < 0.0001f)) {
            m_idleTime = 0.0f;
        }
    } else {
        m_buttons = 0;
        m_stick.Clear();
        m_subStick.Clear();
    }
    m_buttonsUp = ~m_buttons;
    m_pressed = m_buttons & ~m_previousButtons;
    m_released = m_previousButtons & ~m_buttons;
}

} // namespace Player
