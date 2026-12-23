/* The members of EggLastMech::Unk803142C0, the boss's part at 0xEC, and of its record
 * Unk803141C4. The original file name is unknown; the unit is named after its first function. The
 * file starts at USA (GUPE8P) 0x80313C10: the function before it, 0x80313B34, is the static
 * initializer of the file before (it is listed in .ctors), which MWCC places at the end of that
 * file's code. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * NonMatching: fn_80313CC0 differs in 21 words across USA (GUPE8P), Japan (GUPJ8P), and PAL
 * (GUPP8P). In the original the 20-byte candidates[5] array of case 1's choice loop is at r1+0x8,
 * below case 2's 28-byte UnkSoundHandle temporary at r1+0x1C; here it follows the temporary
 * (r1+0x24) and the temporary moves to r1+0x8. Because MWCC prepends parsed locals and assigns
 * stack slots by power-of-two size bucket (both 20 B and 28 B share the 32-byte bucket), and case
 * 1 falls directly into case 2, candidates[5] lands below case 2's temporary only when created
 * after case 2 is parsed (during deferred inline expansion). Extracting case 1's candidate-selection
 * loop into an inline helper reproduces all 21 differing words (stack layout, the r27/r28 swaps in
 * both outer loops, and the inner loop counter setup) in all three regions, but no out-of-line copy
 * or second expansion has been found in any region, so the loop stays inline here and the unit
 * remains NonMatching. */
#include "Game/EggLastMech.h"
#include "Game/fn_8040_random.h"

namespace EggLastMech {

/* The reaction (0 to 7) that each choice of a kind stands for. */
static const int s_kind0Reactions[5] = {7, 5, 1, 6, 3};
static const int s_kind1Reactions[5] = {4, 7, 0, 7, 2};
static const int *s_reactionTables[2] = {s_kind0Reactions, s_kind1Reactions};

/* The choices that each kind may pick at first. */
static const u32 s_initialMasks[2] = {0x1E, 0x15};

Unk803142C0::Unk803142C0(EggLastMech *mech) : m_mech(mech) {
    field_0x4 = -2;
    field_0x20 = 0;
    field_0x1C = 0.0f;
    field_0x54 = 7;
    field_0x58 = 0x1F;
    for (int i = 0; i < 2; i++) {
        field_0x5C[i] = s_initialMasks[i];
        field_0x64[i] = UNK_CHOICE_2;
    }
    for (int i = 0; i < 3; i++) {
        field_0x24[i] = new SlotSwitch(mech, i);
    }
    field_0x30 = fn_8032D744();
}

Unk803142C0::~Unk803142C0() {
    for (int i = 2; i >= 0; i--) {
        delete field_0x24[i];
    }
    field_0x38.fn_801D455C();
}

Unk803141C4::Unk803141C4() {
    Reset();
}

bool Unk803141C4::fn_80314190() const {
    if (field_0x4[0] != field_0x4[1] && field_0x4[1] != field_0x4[2] &&
        field_0x4[2] != field_0x4[0]) {
        return true;
    }
    return false;
}

void Unk803142C0::fn_80314004(int arg0, int arg1, UnkChoice_803142C0 arg2) {
    m_mech->field_0x105 = true;
    if (arg2 != UNK_CHOICE_NONE) {
        field_0x64[arg1] = arg2;
    }
    if (field_0x54 == 7) {
        /* The first object of the round: choice 4 or 2 is given to the other kind too. */
        if (field_0x64[arg1] == UNK_CHOICE_4 || field_0x64[arg1] == UNK_CHOICE_2) {
            field_0x64[arg1 == 0 ? 1 : 0] = field_0x64[arg1];
        }
    }
    field_0x54 &= ~(1 << arg0);
    field_0x8.field_0x4[arg0] = field_0x64[arg1];
    field_0x8.field_0x10 = arg1;
    field_0x24[arg0]->fn_8032EEB8(field_0x64[arg1]);
    if (field_0x54 == 0 && field_0x8.IsComplete()) {
        field_0x58 &= ~(1 << field_0x64[arg1]);
        for (int i = 0; i < 2; i++) {
            field_0x5C[i] &= ~(1 << field_0x64[arg1]);
            if (field_0x5C[i] == 0) {
                field_0x5C[i] = ~(1 << field_0x64[arg1]) & s_initialMasks[i];
            }
        }
    }
}

void Unk803142C0::fn_80313F80() {
    field_0x54 = 7;
    for (int i = 0; i < 3; i++) {
        field_0x24[i]->fn_8032ED90();
    }
    field_0x8.Reset();
}

int Unk803142C0::fn_80313F48() {
    for (int i = 0; i < 3; i++) {
        if (field_0x54 & (1 << i)) {
            return i;
        }
    }
    return 0;
}

void Unk803142C0::fn_80313CC0() {
    switch (field_0x20) {
    case 0:
        field_0x4 = -2;
        field_0x20 = 1;
        break;
    case 1: {
        field_0x38.fn_801D455C();
        fn_80313F80();
        for (int i = 0; i < 2; i++) {
            /* Picks one of the kind's choices that is still unused, or any of the kind's
             * choices when all of them were used. bits is never 0: when fn_80314004 empties a
             * kind's mask it refills it from s_initialMasks without the choice just used, which
             * leaves at least two bits. */
            int bit;
            u32 bits = field_0x58 & field_0x5C[i];
            if (bits == 0) {
                bits = field_0x5C[i];
            }
            int candidates[5];
            int count = 0;
            for (bit = 0; bit < 5; bit++) {
                if (bits & (1 << bit)) {
                    candidates[count] = bit;
                    count++;
                }
            }
            u32 index = fn_8040EA90(count);
            //! @bug fn_8040EA90 can return count itself (its float rounds up to 1), and the
            //! original then reads candidates[count], a slot this loop never set (USA (GUPE8P)
            //! 0x80313D90, Japan (GUPJ8P) 0x80314338, PAL (GUPP8P) 0x803153E0). The value can
            //! later become a shift count or a table index. Portable builds take the last
            //! candidate instead; count is at least 1 because bits is never 0.
#ifndef SHADOW_MATCHING
            if (index >= static_cast<u32>(count)) {
                index = count - 1;
            }
#endif
            field_0x64[i] = static_cast<UnkChoice_803142C0>(candidates[index]);
        }
        fn_80313C34();
        field_0x4 = -1;
        field_0x20 = 2;
    }
        /* Falls through to case 2 in the same call (the original has no break here). */
    case 2:
        if (field_0x38.field_0x0 == 0) {
            field_0x38 = m_mech->GetField0xFC()->fn_80336AE4(0x7F31);
        }
        if (field_0x54 == 0) {
            field_0x38.fn_801D455C();
            field_0x1C = 1.0f;
            field_0x20 = 3;
        }
        break;
    case 3:
        if (!m_mech->fn_802FCE60()) {
            if ((field_0x1C -= m_mech->fn_8019FFE0()) < 0.0f) {
                if (field_0x8.IsComplete()) {
                    /* All three objects have the same choice. */
                    UnkChoice_803142C0 choice = field_0x8.field_0x4[0];
                    field_0x4 = s_reactionTables[field_0x8.field_0x10][choice];
                    field_0x30->fn_8032DA3C(field_0x8.field_0x4[0], field_0x8.field_0x10);
                    m_mech->GetField0xFC()->fn_80336B1C(0x7F34);
                } else {
                    field_0x4 = 7;
                    m_mech->GetField0xFC()->fn_80336B1C(0x7F35);
                }
                m_mech->fn_802FD384();
                field_0x20 = 4;
            }
        }
        break;
    case 4:
        break;
    }
    for (int i = 0; i < 3; i++) {
        field_0x24[i]->fn_8032EFE4();
        fn_80313C60(i, field_0x24[i]->field_0x38);
    }
}

void Unk803142C0::fn_80313C98(int part) {
    fn_80314004(part, 0, UNK_CHOICE_NONE);
}

void Unk803142C0::fn_80313C8C() {
    field_0x20 = 1;
}

void Unk803142C0::fn_80313C60(int part, float value) {
    if (field_0x30) {
        field_0x30->fn_8032DA18(part, value);
    }
}

void Unk803142C0::fn_80313C34() {
    if (field_0x30) {
        field_0x30->fn_8032D9E8();
    }
}

void Unk803142C0::fn_80313C10() {
    field_0x30->fn_8032D9D8();
}

} // namespace EggLastMech
