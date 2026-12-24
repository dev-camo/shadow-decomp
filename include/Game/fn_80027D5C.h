#ifndef GAME_FN_80027D5C_H
#define GAME_FN_80027D5C_H

#include "rw/rwcore.h"
#include "layout_check.h"

/* Default colour {-1.0f, -1.0f, -1.0f, -1.0f} (name inferred). The material colour callbacks of
 * Game/fn_80038120.cpp leave a component unchanged when its value is negative, so this colour
 * changes none. Its read-only data (0x804AB220 in the USA release) lies between the data of
 * Game/CharaColliBase.cpp and Game/BitTable.cpp; that file is taken to define it (inferred from
 * those callbacks), and the constructor below reaches it by an external reference. */
extern const RwRGBAReal g_defaultColor;

/* Original type name unknown; values are consumed by the material callbacks. */
struct Unk801A35ACParameters {
    /* The out-of-line copy at 0x80027D5C follows the EffectObjectUSA constructor. */
    Unk801A35ACParameters() : field_0x0(g_defaultColor) {
        field_0x10[2] = 1.0f;
        field_0x10[3] = 1.0f;
        field_0x10[4] = 1.0f;
        ResetAlphaFactors();
        field_0x24 = 0;
        field_0x28 = -1.0f;
    }

    /* Sets the two factors at 0x10 back to 1.0 (name inferred from the field grouping).
     * Matching workaround: an inline member. The original loops in the functions at 0x8022FB20,
     * 0x802B4E84 and 0x80347770 (USA) schedule the counter's `li 0` before the 1.0f load; the
     * written-out loops tried there load 1.0f first, and with the counter in this inline the
     * order matches. The constructor (0x80027D5C) matches only with it too (written out, its
     * counter takes r4 instead of r7). 0x802B4E84 sets all five factors to 1.0 and sits right
     * after its only caller, the way an inline function's out-of-line copy does when its body
     * calls another inline. Revisit when the original helper or those callers' source is
     * identified. */
    void ResetAlphaFactors() {
        for (int i = 0; i < 2; ++i) {
            field_0x10[i] = 1.0f;
        }
    }

    /* Sets all five factors at 0x10 back to 1.0 (name inferred from the field grouping).
     * Matching workaround: an inline member that calls ResetAlphaFactors. Its out-of-line copy at
     * USA (GUPE8P) 0x802B4E84 follows its only caller, GiMissionTarget's implementation
     * constructor, the way an inline function's copy does when its body calls another inline.
     * Revisit with ResetAlphaFactors. */
    void ResetFactors() {
        ResetAlphaFactors();
        field_0x10[2] = 1.0f;
        field_0x10[3] = 1.0f;
        field_0x10[4] = 1.0f;
    }

    /* Sets the alpha channel of field_0x0 (name inferred; counterpart of SetColor below).
     * Matching workaround: an inline member. Passing the alpha value through an inline evaluates
     * the value before loading the parameter pointer, matching four constructors across all three
     * regions: BlackDoomCtrlUnit_DispEye::__ct (USA (GUPE8P) 0x8027F770),
     * BlackDoomCtrlUnit_DispAura::__ct (0x8027F3C4), EggMecaCtrlUnit_DispAura::__ct (0x8029FBE4),
     * and DevilDoomCtrlUnit_PsychoObject::__ct (0x80323BDC). Written as a direct field_0x0.alpha
     * assignment, the first three swap r3 and r4 at the alpha store (4 words each) and the fourth
     * schedules the alpha load before the parameter-pointer load (2 words). All ten other
     * field_0x0.alpha writers are byte-identical in .text either way. Revisit when the original
     * helper's name is identified. */
    void SetAlpha(float alpha) {
        field_0x0.alpha = alpha;
    }

    /* Sets the red, green and blue of field_0x0 (name inferred).
     * Matching workaround: an inline member. EffectParticle3DUSA::Update (USA (GUPE8P) 0x80027DC4),
     * EffectObjectUSA::Update (0x80027AB4) and the EffectObjectUSA constructor (0x80027B9C) all
     * convert the three channels first, then store them through one base address taken before the
     * conversions, and store alpha in a separate statement. Only passing the three products to an
     * inline gives that order: written out as three member stores, the conversions and stores
     * interleave and the registers differ. With this member all three match. Revisit when the
     * original helper's name is identified. */
    void SetColor(float red, float green, float blue) {
        field_0x0.red = red;
        field_0x0.green = green;
        field_0x0.blue = blue;
    }

    /* 0x00 */ RwRGBAReal field_0x0;
    /* 0x10 */ float field_0x10[5]; /* Inferred grouping: two alpha factors, then RGB factors. */
    /* The entry of the light table that the colour render callbacks of Game/fn_80038120.cpp select.
     * Unsigned: they load it with lbz and sign-extend it for SetCurrentNum's s8 argument. */
    /* 0x24 */ unsigned char field_0x24;
    /* 0x28 */ float field_0x28;
};
CHECK_SIZEOF(Unk801A35ACParameters, 0x2C);

#endif
