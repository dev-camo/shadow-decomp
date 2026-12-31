#ifndef GAME_PLAYER_PLAYERINPUT_H
#define GAME_PLAYER_PLAYERINPUT_H

#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Sonicteam {
namespace System {
namespace Peripheral {
struct PadEntry;
} // namespace Peripheral
} // namespace System
} // namespace Sonicteam

namespace Player {

/* The sticks and buttons of a user's pad, 0x88 bytes (the names of the class, its members and its
 * functions are inferred). PlayerBase's constructor creates one, and the controller updates it. The
 * NPCs have one too, because a second user can play the character that accompanies the player. */
class PlayerInput {
  public:
    /* The bits of m_buttons, m_pressed and m_released that the game tests, with the button of the
     * GameCube pad that sets each (names inferred from what PlayerControlUserInput.cpp does
     * for them). */
    enum Button {
        BUTTON_JUMP = 0x10,            /* A */
        BUTTON_ATTACK = 0x20,          /* B */
        BUTTON_ACTION = 0x40,          /* X */
        BUTTON_CHAOS_POWER = 0x80,     /* Y */
        BUTTON_PARALLEL_MOVE = 0x100,  /* R */
        BUTTON_DARK_MISSION = 0x200,   /* left on the control pad */
        BUTTON_NORMAL_MISSION = 0x400, /* down on the control pad */
        BUTTON_HERO_MISSION = 0x800    /* right on the control pad */
    };

    PlayerInput();
    ~PlayerInput();
    /* Takes the pad of a user. index must be 0 or 1 (unchecked). */
    void SetUser(int index);
    /* Reads the pad. A bit of m_buttons is set when one of the pad's buttons in its mask is down,
     * and a stick longer than 1 is shortened to that length. Without a pad nothing is down. */
    void Update(float dt);

    /* Matching workaround: inferred from the order of the loads in Executer::UpdateWaitTalking and
     * NpcSonicType::Update. Both load m_idleTime after the constant 0; reading the member directly
     * reverses that. Revisit if an out-of-line accessor of the input is identified. */
    float GetIdleTime() const {
        return m_idleTime;
    }

    /* The left stick and the C stick. */
    /* 0x00 */ Vector2 m_stick;
    /* 0x08 */ Vector2 m_subStick;
    /* The pad's state, or null when the user has no pad. */
    /* 0x10 */ Sonicteam::System::Peripheral::PadEntry *m_pad;
    /* 0x14 */ u32 m_padIndex;
    /* One bit for each mask: which buttons are down or up, and which of them went down or up in
     * this update. */
    /* 0x18 */ u32 m_buttons;
    /* 0x1C */ u32 m_buttonsUp;
    /* 0x20 */ u32 m_pressed;
    /* 0x24 */ u32 m_released;
    /* 0x28 */ u32 m_previousButtons;
    /* 0x2C */ u32 m_buttonMasks[22];
    /* The time in seconds since the user last pressed a button or moved the left stick, at most
     * 1000. */
    /* 0x84 */ float m_idleTime;
};
CHECK_SIZEOF(PlayerInput, 0x88);

} // namespace Player

#endif
