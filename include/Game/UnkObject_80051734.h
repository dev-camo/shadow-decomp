#ifndef GAME_UNKOBJECT_80051734_H
#define GAME_UNKOBJECT_80051734_H

#include "Game/Singleton.h"
#include "Game/fn_8040DB6C.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* fn_80051734's singleton (placeholder name): the pad input of the game. Initialize installs the
 * peripheral managers once, and GamePeripheralTask updates the states every frame via Update.
 * The constructor (USA (GUPE8P) 0x8034A3AC) constructs the six states, clears the 0x20 bytes of
 * counters and the flag at 0x118 and selects states 0 and 1. It leaves the two entry pointers
 * unset; the destructor clears them and Initialize sets them. Member names are placeholders; the
 * meanings in the comments are inferred from the update. */
class UnkObject_80051734 {
  public:
    UnkObject_80051734();
    ~UnkObject_80051734();

    /* Returns element index of field_0x28 (name inferred; TStageKeyNoInput::Update queries
     * element 4 through an inline accessor that evaluates UnkObjectSingleton_80051734::Instance()
     * before loading 0.0f). */
    const Fn8040DD24State &GetElement(int index) const {
        return field_0x28[index];
    }

    /* The held and the newly pressed buttons of a state and the two values of its first stick. pad
     * must be 0 to 5 (unchecked).
     * Matching workaround: four inferred inline members (names inferred), of which no copy is
     * known. Where the original reads only one of the values, it adds the state's offset to the
     * object and loads at a fixed offset (USA (GUPE8P) 0x801BD82C and 0x801BD858 in
     * Vehicle::TVehicleCarMove::fn_801BD800, 0x802E5498 and 0x802E54E0 in
     * SaveMessageState::UpdateInput), as for the result of a function for this one value. The plain
     * forms load with an index in a register instead. In the car's two functions that read the pad,
     * 45 words differ when they read field_0x28 themselves, and 26 with a reference to the state,
     * as GetElement returns it, or a pointer. Revisit when a release with copies turns up. */
    unsigned int GetHeldButtons(unsigned int pad) const {
        return field_0x28[pad].flags;
    }
    unsigned int GetPressedButtons(unsigned int pad) const {
        return field_0x28[pad].field_0x8;
    }
    float GetStickX(unsigned int pad) const {
        return field_0x28[pad].field_0x10.x;
    }
    float GetStickY(unsigned int pad) const {
        return field_0x28[pad].field_0x10.y;
    }

    /* Whether all buttons of mask are newly pressed on the pad (field_0x28[pad].field_0x8), or all
     * of its bits in 0x3C0 or in 0x3C0000 (name inferred). In the North American Xbox release it
     * is a function of its own (0x59F70), which that of SaveMessageState::UpdateInput calls
     * (0x2A5EC9 and 0x2A5F15). Here every use has it expanded: the bool result shows at USA
     * (GUPE8P) 0x802E5384 and 0x802E5438 in SaveMessageState::UpdateInput, and in
     * IsButtonSetTriggered (0x80356298, 0x80356318) and TestPadMaskRepeat (0x8034985C to
     * 0x803498B8; the Xbox release calls 0x59F70 out of line from 0x2A75A8). IsButtonSetHeld
     * (0x803560FC to 0x80356158) applies the same mask logic in place against the held word
     * field_0x28[pad].flags at offset 0x0 instead of field_0x8. */
    bool TestPadMask(u32 pad, u32 mask) const {
        u32 padState = field_0x28[pad].field_0x8;
        if ((mask & padState) == mask) {
            return true;
        }
        u32 low = mask & 0x3C0;
        if (low != 0 && (low & padState) == low) {
            return true;
        }
        u32 high = mask & 0x3C0000;
        if (high != 0 && (high & padState) == high) {
            return true;
        }
        return false;
    }

    /* Selects the state copied to state 4 (field_0x11C[0]; name inferred). Only the USA release
     * (GUPE8P) stores it: Japan (GUPJ8P) and PAL (GUPP8P) still evaluate the object and the
     * argument at each call (AdvRealStoryLibrary.cpp, USA 0x802BC048) but store nothing, so the
     * body is empty there. */
    void SetCopiedState(unsigned int index) {
#if defined(VERSION_GUPE8P)
        field_0x11C[0] = index;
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
    /* Returns false when mask is 0; otherwise whether TestPadMask(pad, mask) passes, or whether
     * one of mask's buttons in s_heldMasks has been held for delay + 1 frames plus a multiple of
     * interval. Pads 4 and 5 read the state that field_0x11C selects (pad 4 only when that index
     * is below 2); other pads above 1 test both pads (Game/GamePeripheralTask.cpp; name inferred;
     * member form confirmed by the North American Xbox release at 0x2A7560). */
    bool TestPadMaskRepeat(unsigned int pad, unsigned int mask, int delay, int interval) const;

    /* For each of the two pads, the number of frames each button of s_heldMasks has been held
     * (0 when it is not held). */
    /* 0x000 */ short field_0x0[2][8];
    /* The input entries of fn_80009208's array that the two pads read (Initialize). */
    /* 0x020 */ Fn8040DB6CEntry *field_0x20[2];
    /* States 0 and 1 are the two pads, 3 their merge (Update), and 4 and 5 copies of the states
     * that field_0x11C selects. State 2 is not written here. */
    /* 0x028 */ Fn8040DD24State field_0x28[6];
    /* Set once Initialize has installed the managers. */
    /* 0x118 */ bool field_0x118;
    /* The indices of the states copied to states 4 and 5: the pads of the two users (see
     * Player::PlayerInput::SetUser). */
    /* 0x11C */ unsigned int field_0x11C[2];

  private:
    /* Reconstruction safeguards: copy and assignment are not recovered. */
    UnkObject_80051734(const UnkObject_80051734 &);
    UnkObject_80051734 &operator=(const UnkObject_80051734 &);
};
CHECK_OFFSETOF(UnkObject_80051734, field_0x20, 0x20);
CHECK_OFFSETOF(UnkObject_80051734, field_0x28, 0x28);
CHECK_OFFSETOF(UnkObject_80051734, field_0x118, 0x118);
CHECK_OFFSETOF(UnkObject_80051734, field_0x11C, 0x11C);
/* The 0x124 bytes of its .bss object (0x80575D34 in the USA release). */
CHECK_SIZEOF(UnkObject_80051734, 0x124);

/* Singleton accessor kept in Game/RsFramework.cpp (USA (GUPE8P) 0x80051734; placeholder
 * typedef). */
typedef Sonicteam::System::Singleton<UnkObject_80051734,
                                     Sonicteam::System::CreateStatic<UnkObject_80051734> >
    UnkObjectSingleton_80051734;

#endif
