#ifndef GAME_SYSTEM_MATERIALPARAM_H
#define GAME_SYSTEM_MATERIALPARAM_H

#include "rw/rwcore.h"
#include "layout_check.h"

/* Default colour {-1.0f, -1.0f, -1.0f, -1.0f} (name inferred): a material keeps the components of
 * its own colour that are negative here, so this colour changes none. Its read-only data
 * (USA (GUPE8P) 0x804AB220) lies between the data of CharaColliBase.cpp and
 * BitTable.cpp; ClumpUtility.cpp is taken to define it (inferred from the material
 * callbacks there), and the constructor below reaches it by an external reference. */
extern const RwRGBAReal g_defaultColor;

/* The factors of a MaterialParam (name inferred). */
struct MaterialFactor {
    MaterialFactor() : red(1.0f), green(1.0f), blue(1.0f) {
        for (int i = 0; i < 2; ++i) {
            alpha[i] = 1.0f;
        }
    }

    /* 0x00 */ float alpha[2]; /* one for the screen of each user */
    /* 0x08 */ float red;
    /* 0x0C */ float green;
    /* 0x10 */ float blue;
};
CHECK_SIZEOF(MaterialFactor, 0x14);

/* What SetClumpMaterialParam makes a clump draw its materials with (names inferred): a colour in
 * place of the material's, factors for the result, a light and the time of the UV animations.
 *
 * The PS2 release (SLUS-21261) shows the parts of the class: the constructor of MaterialFactor
 * (0x30CBE0), SetAlphaFactor (0x595B30) and SetColorFactor (0x595B20) are functions of their own
 * there. The GameCube releases have a copy of MaterialParam's constructor (USA (GUPE8P)
 * 0x80027D5C, behind the constructor of EffectObjectUSA) and one of ResetFactors (0x802B4E84,
 * behind its only caller, the constructor of GiMissionTarget's implementation). */
struct MaterialParam {
    enum { ALL_USERS = -2 };

    MaterialParam() : color(g_defaultColor), lightNum(0), uvAnimTime(-1.0f) {}

    /* Sets the red, green and blue of color.
     * Matching workaround: an inline member. EffectParticle3DUSA::Update (USA (GUPE8P) 0x80027DC4),
     * EffectObjectUSA::Update (0x80027AB4) and the EffectObjectUSA constructor (0x80027B9C) all
     * convert the three channels first, then store them through one base address taken before the
     * conversions, and store alpha in a separate statement. Only passing the three products to an
     * inline gives that order: written out as three member stores, the conversions and stores
     * interleave and the registers differ. With this member all three match. The PS2 release has it
     * expanded. Revisit when the original helper's name is identified. */
    void SetColor(float red, float green, float blue) {
        color.red = red;
        color.green = green;
        color.blue = blue;
    }

    /* Sets the alpha of color.
     * Matching workaround: an inline member. Passing the alpha value through an inline evaluates
     * the value before loading the parameter pointer, matching four constructors across all three
     * regions: BlackDoomCtrlUnit_DispEye::__ct (USA (GUPE8P) 0x8027F770),
     * BlackDoomCtrlUnit_DispAura::__ct (0x8027F3C4), EggMecaCtrlUnit_DispAura::__ct (0x8029FBE4),
     * and DevilDoomCtrlUnit_PsychoObject::__ct (0x80323BDC). Written as a direct assignment to
     * color.alpha, the first three swap r3 and r4 at the alpha store (4 words each) and the fourth
     * schedules the alpha load before the parameter-pointer load (2 words). All ten other writers
     * of color.alpha are byte-identical in .text either way. The PS2 release has it expanded.
     * Revisit when the original helper's name is identified. */
    void SetAlpha(float alpha) {
        color.alpha = alpha;
    }

    void SetColorFactor(float red, float green, float blue) {
        factor.red = red;
        factor.green = green;
        factor.blue = blue;
    }

    /* Sets the alpha factor for the screen of one user, or for all with ALL_USERS. userID is not
     * checked otherwise. */
    void SetAlphaFactor(float alpha, int userID = ALL_USERS) {
        if (userID != ALL_USERS) {
            factor.alpha[userID] = alpha;
            return;
        }
        for (int i = 0; i < 2; ++i) {
            factor.alpha[i] = alpha;
        }
    }

    void ResetFactors() {
        SetAlphaFactor(1.0f);
        SetColorFactor(1.0f, 1.0f, 1.0f);
    }

    /* 0x00 */ RwRGBAReal color; /* a negative component keeps the material's */
    /* 0x10 */ MaterialFactor factor;
    /* The number of the light that the render callbacks select (CLIGHT). Plain char: GameCube
     * sign-extends it for SetCurrentNum's s8 argument (s8 skips extsb), and the PS2 release
     * (SLUS-21261) loads it as a signed byte (lb at 0x4F8484 in VehicleModel::Impl::Update and
     * 0x650858 in WalkerCannonModel::Impl::Update). */
    /* 0x24 */ char lightNum;
    /* 0x28 */ float uvAnimTime; /* negative: the UV animations keep their own time */
};
CHECK_SIZEOF(MaterialParam, 0x2C);

#endif
