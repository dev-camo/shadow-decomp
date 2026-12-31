#ifndef GAME_PERIPHERAL_PADSTATE_H
#define GAME_PERIPHERAL_PADSTATE_H

#include "layout_check.h"

namespace Sonicteam {
namespace System {
namespace Peripheral {

/* One stick of PadState (type, roles, and namespace inferred), with x to the right and y down.
 * NormalizeStick reads the two signed raw axes at +0x8 and +0xA and writes their normalized values
 * at +0x0 and +0x4.
 *
 * Matching workaround: the constructor and Reset are inferred inline functions (the name Reset is
 * inferred after PadState::Reset). PadEntry() calls PadState() (USA (GUPE8P) 0x8040DCC4) and
 * PadManager::Update calls PadState::Reset (0x8040DB3C) in their own source file, although the
 * compiler expands functions of that size unless they contain a call that could be expanded as
 * well. Revisit when a release with a copy turns up. */
struct PadStick {
    PadStick() : x(0.0f), y(0.0f) {
        raw[0] = 0;
        raw[1] = 0;
    }

    void Reset() {
        x = y = 0.0f;
        raw[0] = raw[1] = 0;
    }

    /* 0x0 */ float x;
    /* 0x4 */ float y;
    /* 0x8 */ short raw[2];
};
CHECK_SIZEOF(PadStick, 0xC);
CHECK_OFFSETOF(PadStick, raw, 0x8);

/* The buttons and sticks of a pad (names and namespace inferred). PadManager::Update fills one in
 * each PadEntry, and GamePeripheral (GamePeripheral.h) keeps six for the game, which adds the
 * bits of the stick. */
struct PadState {
    /* The bits of the four button words (names inferred). All releases have the buttons of their
     * pads in one order: the GameCube ones take it from s_buttons in ManagerImpGc.cpp, the PS2
     * release (SLUS-21261) from the table at 0x8620F0, and the North American Xbox release sets the
     * bits in the code from 0x2AAD9A on. A pad sets only the bits of the buttons that it has. The
     * name C follows from the place between B and X. Pad2Keyboard::Implementor has a key for each
     * of the 18 buttons. */
    enum Button {
        BUTTON_A = 0x1,  /* PS2: the cross */
        BUTTON_B = 0x2,  /* PS2: the circle */
        BUTTON_C = 0x4,  /* Xbox: the white button; not on the other pads */
        BUTTON_X = 0x8,  /* PS2: the square */
        BUTTON_Y = 0x10, /* PS2: the triangle */
        BUTTON_Z = 0x20, /* Xbox: the black button; not on the PS2's pad */
        /* The four directions of the control pad */
        BUTTON_UP = 0x40,
        BUTTON_DOWN = 0x80,
        BUTTON_LEFT = 0x100,
        BUTTON_RIGHT = 0x200,
        BUTTON_START = 0x400,
        BUTTON_SELECT = 0x800, /* Xbox: BACK; GameCube: Z sets it as well */
        BUTTON_L = 0x1000,     /* PS2: L1 */
        BUTTON_R = 0x2000,     /* PS2: R1 */
        /* Only the PS2 release sets these four */
        BUTTON_L2 = 0x4000,
        BUTTON_R2 = 0x8000,
        BUTTON_L3 = 0x10000,
        BUTTON_R3 = 0x20000,
        /* The first stick, pushed more than half way (GamePeripheral::Update) */
        STICK_UP = 0x40000,
        STICK_DOWN = 0x80000,
        STICK_LEFT = 0x100000,
        STICK_RIGHT = 0x200000,

        BUTTON_DIRECTIONS = BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT,
        STICK_DIRECTIONS = STICK_UP | STICK_DOWN | STICK_LEFT | STICK_RIGHT,

        /* A direction of either, for GamePeripheral's IsHeld and IsPressed */
        DIRECTION_UP = BUTTON_UP | STICK_UP,
        DIRECTION_DOWN = BUTTON_DOWN | STICK_DOWN,
        DIRECTION_LEFT = BUTTON_LEFT | STICK_LEFT,
        DIRECTION_RIGHT = BUTTON_RIGHT | STICK_RIGHT
    };

    /* USA (GUPE8P) 0x8040DD24: clears the words and halfwords and stores 0.0f in the four floats,
     * in member order. GamePeripheral's constructor passes it to __construct_array, so it is the
     * default constructor. */
    PadState();
    /* Resets the state as its constructor does, storing each group in reverse order (name and
     * behaviour inferred; confirmed member function in the North American Xbox release at
     * 0x310C50). PadManager::Update calls it for every sample status other than SAMPLE_STATUS_OK,
     * SAMPLE_STATUS_REUSE, and SAMPLE_STATUS_ERROR, and GamePeripheral::Update calls it on the
     * merged state when either selector is 2 or more. */
    void Reset();

    /* The buttons that are down, the others, and those that went down and up in the last update. */
    /* 0x00 */ unsigned int held;
    /* 0x04 */ unsigned int notHeld;
    /* 0x08 */ unsigned int pressed;
    /* 0x0C */ unsigned int released;
    /* The control stick and the C stick. */
    /* 0x10 */ PadStick stick;
    /* 0x1C */ PadStick substick;
};
CHECK_SIZEOF(PadState, 0x28);
CHECK_OFFSETOF(PadState, substick, 0x1C);
CHECK_OFFSETOF(PadState, stick, 0x10);

/* Poll status of a peripheral sample or pad entry (type and enumerator names inferred from
 * PadManager::Update, ManagerImpGc::Read, and Pad2Keyboard::Implementor::Read). The GameCube
 * builds access four bytes, the PS2 release (SLUS-21261) one (PadManager::Update: lbu at 0x66D180,
 * lb at 0x66D18C, 0x66D1B8, 0x66D310 and 0x66D328, sb at 0x66D1C0, 0x66D30C, 0x66D314 and
 * 0x66D32C; PadEntry::PadEntry: sb at 0x66D53C; PJSPeripheral::ManagerImpScePad2::Read: sb at
 * 0x65DAAC, 0x65DBC0 and 0x65DBC8; KeyboardManager::Update: lbu at 0x66C770). */
enum SampleStatus {
    /* Fresh sample read from a connected (or zeroed not-ready) device. */
    SAMPLE_STATUS_OK = 0,
    /* Device disconnected (initial status; PadManager::Update and, in the PS2 release,
     * KeyboardManager::Update reset the entry). */
    SAMPLE_STATUS_DISCONNECTED = 1,
    /* Reuse the previous PadState including edge masks and set entry.status to SAMPLE_STATUS_OK
     * (handled by PadManager::Update; not produced by ManagerImpGc::Read or the PS2 reader at
     * 0x65DA20). */
    SAMPLE_STATUS_REUSE = 2,
    /* The pad's state could not be read: keep button levels and clear both edge masks. */
    SAMPLE_STATUS_ERROR = 3
};

/* One 44-byte element of PadManager::m_entries (names and namespace inferred): the state and a
 * status word that PadEntry's constructor (0x8040DCB0) sets to SAMPLE_STATUS_DISCONNECTED after
 * PadState's constructor has run. This is the previous status used by the poll to suppress initial
 * edges. */
struct PadEntry {
    PadEntry();
    ~PadEntry();
    /* Returns the state (name, and that it is a member, inferred). Its copy follows the first
     * function that calls it: ProgressiveSel::ReadInput here (0x80333094 in USA (GUPE8P)),
     * GamePeripheral::Update in the PS2 release (SLUS-21261, 0x65C070). */
    const PadState &GetState() const {
        return state;
    }

    /* 0x00 */ PadState state;
    /* 0x28 */ SampleStatus status;
};
CHECK_SIZEOF(PadEntry, 0x2C);

/* Converts raw[0] and raw[1] into x and y using the supplied dead zone and range (name inferred;
 * inlined into PadManager::Update in the North American Xbox release at 0x310E77..0x310F24). The
 * GameCube implementation supplies a nonzero divisor for each stick. */
void NormalizeStick(PadStick *stick, short deadZone, short range);

} // namespace Peripheral
} // namespace System
} // namespace Sonicteam

#endif
