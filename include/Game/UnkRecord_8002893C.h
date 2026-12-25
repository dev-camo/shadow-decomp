#ifndef GAME_UNKRECORD_8002893C_H
#define GAME_UNKRECORD_8002893C_H

#include "rw/rwcore.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* 0xC-byte parameter record that EffectManagerUSA reads and applies through its volume-shadow
 * manager and EffectGlobalParamUSA keeps two of (placeholder name; original type name unknown).
 * The constructor clears both bytes, sets field_0x4 to 8 and field_0x8 to opaque white. It is
 * inline: its white constant precedes EffectManagerUSA::DrawVolumeShadow's in .sdata2 (USA (GUPE8P)
 * 0x805F19B0), so it was compiled before that file's first function, and its out-of-line copy
 * (0x8002893C) follows fn_800288D8, its first caller. In the volume-shadow drawing that the RC1
 * prototype (disc ID GUPP8P) keeps, field_0x0 enables the drawing, field_0x4 is the overlap cap
 * that sets the grey level of the shadows (0x100 / count when above 1) and field_0x1, field_0x4 and
 * field_0x8 are passed on to the final composition step. */
struct UnkRecord_8002893C {
    UnkRecord_8002893C() : field_0x0(0), field_0x1(0), field_0x4(8) {
        RwRGBA white = {0xFF, 0xFF, 0xFF, 0xFF};
        field_0x8 = white;
    }

    /* 0x00 */ unsigned char field_0x0;
    /* 0x01 */ unsigned char field_0x1;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ RwRGBA field_0x8;
};
CHECK_SIZEOF(UnkRecord_8002893C, 0xC);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
