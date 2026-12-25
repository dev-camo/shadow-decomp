#ifndef GAME_UNKMODELATOMICSTATE_H
#define GAME_UNKMODELATOMICSTATE_H

#include "Game/ColorARGB.h"
#include "Game/GadgetData.h"
#include "Game/UnkBitFlags_80014E04.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The 0x10-byte object that a model part keeps at 0x1C of its data (placeholder name, as in
 * GadgetModelInfo.h). The model setup allocates it (0x80162C8C), constructs the flags and zeroes
 * the other members; fn_801640A4 stores the entry and copies its colour. The gadgets find it with
 * GadgetModelInfo::GetMaterialState and replace the colour. */
struct UnkModelAtomicState {
    /* Clears the entry, the colour, the flags and the last four bytes, in the order of the model
     * setup's allocation, where the original has this expanded (inline inferred from that). The
     * colour is no ColorARGB: with a member of that class this constructor would contain a call
     * that could be expanded as well (of the class's default constructor), and the compiler would
     * call it instead (USA (GUPE8P) 0x80162C9C to 0x80162CD4). */
    UnkModelAtomicState() {
        entry = 0;
        color[0] = 0;
        color[1] = 0;
        color[2] = 0;
        color[3] = 0;
        flags.Clear();
        field_0xC[0] = 0;
        field_0xC[1] = 0;
        field_0xC[2] = 0;
        field_0xC[3] = 0;
    }

    /* Set one byte of the colour each (names inferred). The PS2 release (SLUS-21261) has the four
     * as functions of their own, from 0x486E90 (byte 0) down to 0x486E60 (byte 3): the copies of
     * fn_80154C6C that it expands call them. */
    void SetColor0(u8 value) {
        color[0] = value;
    }
    void SetColor1(u8 value) {
        color[1] = value;
    }
    void SetColor2(u8 value) {
        color[2] = value;
    }
    void SetColor3(u8 value) {
        color[3] = value;
    }
    /* Sets the whole colour.
     *
     * Matching workaround: the function and its name are inferred, and no release has a copy. For a
     * meteor the PS2 release (SLUS-21261) converts blue, green and red in this order (0x4E3A7C,
     * 0x4E3AC4, 0x4E3B0C) and then stores all four bytes (0x4E3B58-0x4E3B68): the arguments of one
     * call, which the compiler reads from the last to the first. Where the four bytes are constants
     * or one and the same value, the code does not tell this from the four functions above. Revisit
     * if a copy turns up. */
    void SetColor(u8 alpha, u8 red, u8 green, u8 blue) {
        color[0] = alpha;
        color[1] = red;
        color[2] = green;
        color[3] = blue;
    }

    /* Copies a whole colour (name inferred). The North American Xbox release has this function at
     * 0x1C6CF0: SetRailSwitch::OnAttack calls it there for one of its two colours (at 0x218E54) and
     * expands it for the other, and the other callers expand it. The three GameCube images have no
     * copy: every caller expands it. */
    void SetColor(const ColorARGB &value) {
        color[0] = value.alpha;
        color[1] = value.red;
        color[2] = value.green;
        color[3] = value.blue;
    }

    /* The fade of a whole model (GadgetModelInfo's SetOpacity and ResetOpacity) sets the alpha and
     * turns its use on, then off again (bit 1 of the flags; fn_801641EC reads both).
     *
     * Matching workaround: the three functions, their names and this class as their place are
     * inferred. The original calls the list iterator's operator-> out of line for each of these
     * accesses, which happens when the result is an argument of an inline call; written directly in
     * the loop, it is expanded. SetClumpWorld and the Release functions of GadgetModelInfo's
     * records show the same call. Revisit if an out-of-line copy of one of them turns up. */
    void SetAlpha(u8 alpha) {
        field_0xC[0] = alpha;
    }
    void EnableAlpha() {
        flags.Set(1);
    }
    void DisableAlpha() {
        flags.Reset(1);
    }

    /* 0x0 */ const GadgetBuilder::MaterialSetting *entry;
    /* 0x4 */ UnkBitFlags_80014E04 flags; /* bit 0: the colour is used; bit 1: the alpha is */
    /* 0x8 */ u8 color[4]; /* alpha, red, green, blue (fn_801643C8 hands them to a material) */
    /* 0xC */ u8 field_0xC[0x10 - 0xC]; /* the first is an alpha; the setup zeroes all four */
};
CHECK_SIZEOF(UnkModelAtomicState, 0x10);

extern "C" {
/* Sets each of the four bytes at 0x8 of state to from + (to - from) * (t - t0) / (t1 - t0), byte by
 * byte (behaviour inferred from its body). An inline function: the PS2 release (SLUS-21261) expands
 * it in each of its callers, for example three times in the SpringPanel gadget's UpdateColor
 * (0x486600). The parameters are in the order in which they lie on the stack in the North American
 * Xbox release (its copy is 0x1F29E0). */
inline void fn_80154C6C(UnkModelAtomicState *state, float t, float t0, float t1,
                        const ColorARGB &from, const ColorARGB &to) {
    float ratio = (t - t0) / (t1 - t0);

    state->SetColor0(from.alpha + ratio * (to.alpha - from.alpha));
    state->SetColor1(from.red + ratio * (to.red - from.red));
    state->SetColor2(from.green + ratio * (to.green - from.green));
    state->SetColor3(from.blue + ratio * (to.blue - from.blue));
}
}

#endif
