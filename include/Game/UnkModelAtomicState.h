#ifndef GAME_UNKMODELATOMICSTATE_H
#define GAME_UNKMODELATOMICSTATE_H

#include "Game/DebugDisp.h"
#include "Game/UnkBitFlags_80014E04.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* An entry of the 0x14-byte array at 0x20 of the object at 0x30 of a GadgetModelInfo (placeholder
 * name). EnableMaterialSettingSub finds the model part whose name equals the name at 0x4 and either
 * converts the colour to floats or hands the entry to fn_801640A4, depending on the word at 0x8.
 * EnableMaterialSetting looks an entry up by the id at 0x10 or by the string at 0x0, and
 * GadgetModelInfo::fn_80162298 and fn_801621F0 find a part by the same two members of its state's
 * entry. The role of the string at 0x0 relative to the name at 0x4 is unknown. */
struct UnkModelAtomicEntry {
    /* 0x00 */ const char *field_0x0; /* the name that EnableMaterialSetting looks up */
    /* 0x04 */ const char *name;
    /* 0x08 */ int field_0x8; /* 0 or 1 selects how EnableMaterialSettingSub applies the entry */
    /* 0x0C */ UnkDebugColor_802E0E84 color;
    /* 0x10 */ int id;
};
CHECK_SIZEOF(UnkModelAtomicEntry, 0x14);

/* The 0x10-byte object that a model part keeps at 0x1C of its data (placeholder name, as in
 * GadgetModelInfoStorage.h). The model setup allocates it (0x80162C8C), constructs the flags and
 * zeroes the other members; fn_801640A4 stores the entry and copies its colour. The gadgets find
 * it with GadgetModelInfo::fn_80162298 and replace the colour. */
struct UnkModelAtomicState {
    /* Clears the entry, the colour, the flags and the last four bytes, in the order of the model
     * setup's allocation, where the original has this expanded (inline inferred from that). The
     * colour is no UnkDebugColor_802E0E84: with a member of that class this constructor would
     * contain a call that could be expanded as well (of the class's default constructor), and the
     * compiler would call it instead (USA (GUPE8P) 0x80162C9C to 0x80162CD4). */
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
    void SetColor(const UnkDebugColor_802E0E84 &value) {
        color[0] = value.field_0x0;
        color[1] = value.field_0x1;
        color[2] = value.field_0x2;
        color[3] = value.field_0x3;
    }

    /* The fade of a whole model (GadgetModelInfo.cpp's fn_8015FDD8 and fn_8015FD10) sets the alpha
     * and turns its use on, then off again (bit 1 of the flags; fn_801641EC reads both).
     *
     * Matching workaround: the three functions, their names and this class as their place are
     * inferred. The original calls the list iterator's operator* out of line for each of these
     * accesses, which happens when the result is an argument of an inline call; written directly
     * in the loop, the dereference is expanded. SetClumpWorld and releaseMotion show the same
     * call. Revisit if an out-of-line copy of one of them turns up. */
    void SetAlpha(u8 alpha) {
        field_0xC[0] = alpha;
    }
    void EnableAlpha() {
        flags.Set(1);
    }
    void DisableAlpha() {
        flags.Reset(1);
    }

    /* 0x0 */ const UnkModelAtomicEntry *entry;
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
                        const UnkDebugColor_802E0E84 &from, const UnkDebugColor_802E0E84 &to) {
    float ratio = (t - t0) / (t1 - t0);

    state->SetColor0(from.field_0x0 + ratio * (to.field_0x0 - from.field_0x0));
    state->SetColor1(from.field_0x1 + ratio * (to.field_0x1 - from.field_0x1));
    state->SetColor2(from.field_0x2 + ratio * (to.field_0x2 - from.field_0x2));
    state->SetColor3(from.field_0x3 + ratio * (to.field_0x3 - from.field_0x3));
}
}

#endif
