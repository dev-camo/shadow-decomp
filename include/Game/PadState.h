#ifndef GAME_PADSTATE_H
#define GAME_PADSTATE_H

#include "layout_check.h"

namespace Sonicteam {
namespace System {
namespace Peripheral {

/* One stick of PadState (type, roles, and namespace inferred). NormalizeStick reads the two signed
 * raw axes at +0x8 and +0xA and writes their normalized values at +0x0 and +0x4.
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

/* The first 0x28 bytes of each PadEntry returned by PadManager::GetEntry (names and namespace
 * inferred): PadState::PadState() sets it up and PadEntry's constructor calls it before storing
 * status. Recovered view: the constructor clears held, notHeld, pressed and released and sets the
 * stick floats; of the readers, CameraModeMtnViewer::OnUpdate (USA (GUPE8P) 0x80008E2C) tests bits
 * of held and reads the four stick floats as two pairs of signed amounts, and PalSel ORs pressed of
 * the elements whose status is 0. UnkObject_80051734 (Game/UnkObject_80051734.h) holds six of these
 * states, which the camera modes and vehicles read. stick.raw and substick.raw hold two signed
 * halfwords each: the constructor clears them with halfword stores, and the input update (USA
 * 0x80349D40) compares their absolute values. The poll updates the four button words with held,
 * inverted, newly pressed and newly released button masks. */
struct PadState {
    /* USA (GUPE8P) 0x8040DD24: clears the words and halfwords and stores 0.0f in the four floats,
     * in member order. UnkObject_80051734's constructor passes it to __construct_array, so it is
     * the default constructor. */
    PadState();
    /* Resets the state as its constructor does, storing each group in reverse order (name and
     * behaviour inferred; confirmed member function in the North American Xbox release at
     * 0x310C50). PadManager::Update calls it for every sample status other than 0, 2, and 3, and
     * UnkObject_80051734::Update calls it on the merged state when either selector is 2 or more. */
    void Reset();

    /* 0x00 */ unsigned int held;
    /* 0x04 */ unsigned int notHeld;
    /* PalSel ORs this word of every element whose status is 0 and tests bits 0x401, 0x200 and 0x100
     * of the result; ProgressiveSel tests the same bits of the first such element (meaning
     * inferred: confirm, next and previous). */
    /* 0x08 */ unsigned int pressed;
    /* 0x0C */ unsigned int released;
    /* 0x10 */ PadStick stick;
    /* 0x1C */ PadStick substick;
};
CHECK_SIZEOF(PadState, 0x28);
CHECK_OFFSETOF(PadState, substick, 0x1C);
CHECK_OFFSETOF(PadState, stick, 0x10);

/* One 44-byte element of PadManager::m_entries (names and namespace inferred): the state and a
 * status word that PadEntry's constructor (0x8040DCB0) sets to 1 after PadState's constructor has
 * run. This is the previous status used by the poll to suppress initial edges. */
struct PadEntry {
    PadEntry();
    ~PadEntry();

    /* 0x00 */ PadState state;
    /* 0x28 */ int status;
};
CHECK_SIZEOF(PadEntry, 0x2C);

/* Converts raw[0] and raw[1] into x and y using the supplied dead zone and range (name inferred;
 * inlined into PadManager::Update in the North American Xbox release at 0x310E77..0x310F24). The
 * GameCube implementation supplies a nonzero divisor for each stick. */
void NormalizeStick(PadStick *stick, short deadZone, short range);

} // namespace Peripheral
} // namespace System
} // namespace Sonicteam

/* Returns &entry->state (name and behaviour inferred from its body). Defined in
 * Game/ProgressiveSel.cpp; PAL (GUPP8P) keeps it for its other callers. */
const Sonicteam::System::Peripheral::PadState *
GetPadEntryState(const Sonicteam::System::Peripheral::PadEntry *entry);

#endif
