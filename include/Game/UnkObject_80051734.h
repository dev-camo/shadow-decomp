#ifndef GAME_UNKOBJECT_80051734_H
#define GAME_UNKOBJECT_80051734_H

#include "Game/Singleton.h"
#include "Game/PadState.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* fn_80051734's singleton (placeholder name): the pad input of the game. Initialize installs the
 * peripheral managers once, and GamePeripheralTask updates the states every frame via Update.
 * The constructor (USA (GUPE8P) 0x8034A3AC) constructs the six states, clears the 0x20 bytes of
 * counters and m_initialized and selects states 0 and 1. It leaves the two entry pointers unset;
 * the destructor clears them and Initialize sets them. Member names are inferred from the
 * update. */
class UnkObject_80051734 {
  public:
    typedef Sonicteam::System::Peripheral::PadState PadState;

    UnkObject_80051734();
    ~UnkObject_80051734();

    /* Whether a pad's buttons are all down, are all up, or all went down in this update (names
     * inferred). buttons are bits of PadState::Button. For IsHeld and IsPressed it is also enough
     * when all the directions of the control pad among them are, or all those of the stick, so
     * DIRECTION_UP asks for either. pad must be 0 to 5 (unchecked).
     *
     * The North American Xbox release has IsPressed as a function of its own (0x59F70), which that
     * of SaveMessageState::UpdateInput (0x2A5EC9 and 0x2A5F15) and that of TestPadMaskRepeat
     * (0x2A75A8) call. The GameCube releases expand it in every use.
     *
     * Matching workaround: IsHeld and IsNotHeld are inferred inline members, of which no copy is
     * known. IsButtonSetHeld shows IsHeld: it makes the bool result of the same three tests (USA
     * (GUPE8P) 0x803560FC to 0x80356158) and then branches on it. IsNotHeld is inferred by analogy
     * from the two camera modes that read notHeld; writing the test out there gives the same code.
     * In all three words a test of a single button compares the masked word with the button instead
     * of with zero, as a function for any buttons does. Revisit when a release with copies turns
     * up. */
    bool IsHeld(unsigned int pad, unsigned int buttons) const {
        if ((m_states[pad].held & buttons) == buttons) {
            return true;
        }
        unsigned int directionButtons = buttons & PadState::BUTTON_DIRECTIONS;
        if (directionButtons != 0 && (m_states[pad].held & directionButtons) == directionButtons) {
            return true;
        }
        unsigned int stickDirections = buttons & PadState::STICK_DIRECTIONS;
        if (stickDirections != 0 && (m_states[pad].held & stickDirections) == stickDirections) {
            return true;
        }
        return false;
    }
    bool IsNotHeld(unsigned int pad, unsigned int buttons) const {
        return (m_states[pad].notHeld & buttons) == buttons;
    }
    bool IsPressed(unsigned int pad, unsigned int buttons) const {
        if ((m_states[pad].pressed & buttons) == buttons) {
            return true;
        }
        unsigned int directionButtons = buttons & PadState::BUTTON_DIRECTIONS;
        if (directionButtons != 0 &&
            (m_states[pad].pressed & directionButtons) == directionButtons) {
            return true;
        }
        unsigned int stickDirections = buttons & PadState::STICK_DIRECTIONS;
        if (stickDirections != 0 && (m_states[pad].pressed & stickDirections) == stickDirections) {
            return true;
        }
        return false;
    }

    /* The two sticks of a pad, x to the right and y down (names inferred). pad must be 0 to 5
     * (unchecked).
     * Matching workaround: inferred inline members, of which no copy is known. The car's reads of
     * the first stick show them (Vehicle::TVehicleCarMove::fn_801BD800, USA (GUPE8P) 0x801BD82C):
     * they add the state's offset to the object and load at a fixed offset, as for the result of a
     * function for this one value. Read from m_states itself the values are loaded with an index in
     * a register, and 22 words of the car's two functions differ; with a reference to the state or
     * to the stick 14 do. The camera modes of the two editors load the factor before the value
     * (0x801C5B00, 0x801C5EE4), again as with these functions. Those of the second stick are
     * inferred by analogy. Revisit when a release with copies turns up. */
    float GetStickX(unsigned int pad) const {
        return m_states[pad].stick.x;
    }
    float GetStickY(unsigned int pad) const {
        return m_states[pad].stick.y;
    }
    float GetSubstickX(unsigned int pad) const {
        return m_states[pad].substick.x;
    }
    float GetSubstickY(unsigned int pad) const {
        return m_states[pad].substick.y;
    }

    /* Selects the pad copied to state 4 (m_userPads[0]; name inferred). Only the USA release
     * (GUPE8P) stores it: Japan (GUPJ8P) and PAL (GUPP8P) still evaluate the object and the
     * argument at each call (AdvRealStoryLibrary.cpp, USA 0x802BC048) but store nothing, so the
     * body is empty there. */
    void SetUserPad(unsigned int index) {
#if defined(VERSION_GUPE8P)
        m_userPads[0] = index;
#endif
    }

    /* Installs the pad, mouse and keyboard managers on the first call (Game/GamePeripheralTask.cpp;
     * name inferred; member form confirmed by the North American Xbox release at 0x2A7B00). */
    void Initialize();
    /* Empty shutdown counterpart of Initialize, called from GameSystem after
     * AudioManager::Finalize (Game/GamePeripheralTask.cpp; name and member form inferred). */
    void Finalize();
    /* Updates the states from the pads every frame (Game/GamePeripheralTask.cpp; name inferred;
     * member form confirmed by the North American Xbox release at 0x2A7700). */
    void Update();
    /* Returns false when mask is 0; otherwise whether IsPressed(pad, mask), or whether one of
     * mask's buttons in s_heldMasks has been held for delay + 1 frames plus a multiple of interval.
     * Pads 4 and 5 read the state that m_userPads selects (pad 4 only when that index is below 2);
     * other pads above 1 test both pads (Game/GamePeripheralTask.cpp; name inferred; member form
     * confirmed by the North American Xbox release at 0x2A7560). */
    bool TestPadMaskRepeat(unsigned int pad, unsigned int mask, int delay, int interval) const;

    /* For each of the two pads, the number of frames each button of s_heldMasks has been held
     * (0 when it is not held). */
    /* 0x000 */ short m_holdFrames[2][8];
    /* The input entries of fn_80009208's array that the two pads read (Initialize). */
    /* 0x020 */ Sonicteam::System::Peripheral::PadEntry *m_entries[2];
    /* States 0 and 1 are the two pads, 3 their merge (Update), and 4 and 5 copies of the states
     * that m_userPads selects. State 2 is not written here. */
    /* 0x028 */ PadState m_states[6];
    /* Set once Initialize has installed the managers. */
    /* 0x118 */ bool m_initialized;
    /* The pad indices copied to states 4 and 5: the pads of the two users (see
     * Player::PlayerInput::SetUser). */
    /* 0x11C */ unsigned int m_userPads[2];

  private:
    /* Reconstruction safeguards: copy and assignment are not recovered. */
    UnkObject_80051734(const UnkObject_80051734 &);
    UnkObject_80051734 &operator=(const UnkObject_80051734 &);
};
CHECK_OFFSETOF(UnkObject_80051734, m_entries, 0x20);
CHECK_OFFSETOF(UnkObject_80051734, m_states, 0x28);
CHECK_OFFSETOF(UnkObject_80051734, m_initialized, 0x118);
CHECK_OFFSETOF(UnkObject_80051734, m_userPads, 0x11C);
/* The 0x124 bytes of its .bss object (0x80575D34 in the USA release). */
CHECK_SIZEOF(UnkObject_80051734, 0x124);

/* Singleton accessor kept in Game/RsFramework.cpp (USA (GUPE8P) 0x80051734; placeholder
 * typedef). */
typedef Sonicteam::System::Singleton<UnkObject_80051734,
                                     Sonicteam::System::CreateStatic<UnkObject_80051734> >
    UnkObjectSingleton_80051734;

#endif
