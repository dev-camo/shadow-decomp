#ifndef GAME_FN_80027D5C_H
#define GAME_FN_80027D5C_H

#include "rw/rwcore.h"
#include "layout_check.h"

/* Original type name unknown; values are consumed by the material callbacks. */
struct Unk801A35ACParameters {
    Unk801A35ACParameters(); // Original constructor at 0x80027D5C.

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

    /* 0x00 */ RwRGBAReal field_0x0;
    /* 0x10 */ float field_0x10[5]; /* Inferred grouping: two alpha factors, then RGB factors. */
    /* 0x24 */ signed char field_0x24;
    /* 0x28 */ float field_0x28;
};
CHECK_SIZEOF(Unk801A35ACParameters, 0x2C);

#endif
