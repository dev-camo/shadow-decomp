#ifndef GAME_SYSTEM_MATERIALSTATE_H
#define GAME_SYSTEM_MATERIALSTATE_H

#include "Game/Math/ColorARGB.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/System/BitSet.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The material setting of one part of a model and the colour that the part's materials are drawn
 * with (class, member and enumerator names inferred). GadgetModelInfo makes one for each part, and
 * EnableMaterialSetting stores a setting and its colour in it. The gadgets change the colour from
 * then on: they get the object from GadgetModelInfo::GetMaterialState. */
struct MaterialState {
    /* The bits of flags, by number. */
    enum Flag {
        FLAG_COLOR = 0,   /* the materials get the colour */
        FLAG_ALPHA = 1,   /* they get only the alpha of fadeColor; FLAG_COLOR goes first */
        FLAG_CAN_FADE = 2 /* without it FLAG_ALPHA has no effect */
    };

    /* Clears the setting, the colour, the flags and the fade colour, in the order of
     * GadgetModelInfo::CreateModelSub, where the original has this expanded (inline inferred from
     * that). The colour is no ColorARGB: with a member of that class this constructor would contain
     * a call that could be expanded as well (of the class's default constructor), and the compiler
     * would call it instead (USA (GUPE8P) 0x80162C9C to 0x80162CD4). */
    MaterialState() {
        setting = 0;
        color[0] = 0;
        color[1] = 0;
        color[2] = 0;
        color[3] = 0;
        flags.Clear();
        fadeColor[0] = 0;
        fadeColor[1] = 0;
        fadeColor[2] = 0;
        fadeColor[3] = 0;
    }

    /* Set one channel of the colour each (names inferred). The PS2 release (SLUS-21261) has the
     * four as functions of their own, from 0x486E90 (alpha) down to 0x486E60 (blue): the copies of
     * InterpolateMaterialColor that it expands call them. */
    void SetColorAlpha(u8 value) {
        color[0] = value;
    }
    void SetColorRed(u8 value) {
        color[1] = value;
    }
    void SetColorGreen(u8 value) {
        color[2] = value;
    }
    void SetColorBlue(u8 value) {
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
     * 0x1C6CF0: SetRailSwitch::OnDamage calls it there for one of its two colours (at 0x218E54) and
     * expands it for the other, and the other callers expand it. The three GameCube images have no
     * copy: every caller expands it. */
    void SetColor(const ColorARGB &value) {
        color[0] = value.alpha;
        color[1] = value.red;
        color[2] = value.green;
        color[3] = value.blue;
    }

    /* GadgetModelInfo::SetOpacity sets the alpha that a whole model fades with and turns its use
     * on, and ResetOpacity turns it off again.
     *
     * Matching workaround: the three functions, their names and this class as their place are
     * inferred. The original calls the list iterator's operator-> out of line for each of these
     * accesses, which happens when the result is an argument of an inline call; written directly in
     * the loop, it is expanded. SetClumpWorld and the Release functions of GadgetModelInfo's
     * records show the same call. Revisit if an out-of-line copy of one of them turns up. */
    void SetAlpha(u8 alpha) {
        fadeColor[0] = alpha;
    }
    void EnableAlpha() {
        flags.Set(FLAG_ALPHA);
    }
    void DisableAlpha() {
        flags.Reset(FLAG_ALPHA);
    }

    /* 0x0 */ const GadgetBuilder::MaterialSetting *setting; /* or null */
    /* 0x4 */ BitSet32 flags;                                /* see Flag */
    /* 0x8 */ u8 color[4];                                   /* alpha, red, green, blue */
    /* 0xC */ u8 fadeColor[4]; /* in the same order; only the alpha is used */
};
CHECK_SIZEOF(MaterialState, 0x10);

/* Sets each channel of the state's colour to from + (to - from) * (t - t0) / (t1 - t0) (name
 * inferred). An inline function: the PS2 release (SLUS-21261) expands it in each of its callers,
 * for example three times in SpringPanel::UpdateColor (0x486600). The parameters are in the order
 * in which they lie on the stack in the North American Xbox release (its copy is 0x1F29E0). */
inline void InterpolateMaterialColor(MaterialState *state, float t, float t0, float t1,
                                     const ColorARGB &from, const ColorARGB &to) {
    float ratio = (t - t0) / (t1 - t0);

    state->SetColorAlpha(from.alpha + ratio * (to.alpha - from.alpha));
    state->SetColorRed(from.red + ratio * (to.red - from.red));
    state->SetColorGreen(from.green + ratio * (to.green - from.green));
    state->SetColorBlue(from.blue + ratio * (to.blue - from.blue));
}

#endif
