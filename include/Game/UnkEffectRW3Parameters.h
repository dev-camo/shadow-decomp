#ifndef GAME_UNKEFFECTRW3PARAMETERS_H
#define GAME_UNKEFFECTRW3PARAMETERS_H

#include "rw/rwcore.h"
#include "layout_check.h"

namespace Effect {
namespace RW3 {

/* Original type names are unknown; these records are returned by the manager's getters. */
struct UnkEffectRW3Param0 {
    UnkEffectRW3Param0(unsigned char field0 = 0, unsigned char field1 = 0, unsigned char field2 = 0,
                       unsigned char field3 = 0, unsigned char field4 = 0, unsigned char field5 = 0,
                       unsigned char field6 = 0, float field8 = 0.0f, float fieldC = 0.0f,
                       int field10 = 0, int field14 = 0, int field18 = 0, int field1C = 0)
        : field_0x0(field0), field_0x1(field1), field_0x2(field2), field_0x3(field3),
          field_0x4(field4), field_0x5(field5), field_0x6(field6), field_0x8(field8),
          field_0xC(fieldC), field_0x10(field10), field_0x14(field14), field_0x18(field18),
          field_0x1C(field1C) {}

    /* 0x00 */ unsigned char field_0x0;
    /* 0x01 */ unsigned char field_0x1;
    /* 0x02 */ unsigned char field_0x2;
    /* 0x03 */ unsigned char field_0x3;
    /* 0x04 */ unsigned char field_0x4;
    /* 0x05 */ unsigned char field_0x5;
    /* 0x06 */ unsigned char field_0x6;
    /* 0x08 */ float field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ int field_0x10;
    /* 0x14 */ int field_0x14;
    /* 0x18 */ int field_0x18;
    /* 0x1C */ int field_0x1C;
};
CHECK_SIZEOF(UnkEffectRW3Param0, 0x20);

struct UnkEffectRW3Param1 {
    // The constructor leaves the last two floats uninitialized, as in the original.
    UnkEffectRW3Param1(unsigned char field0 = 0, unsigned char field1 = 0, float field4 = 1.0f)
        : field_0x0(field0), field_0x1(field1), field_0x4(field4) {}

    /* 0x00 */ unsigned char field_0x0;
    /* 0x01 */ unsigned char field_0x1;
    /* 0x04 */ float field_0x4;
    /* 0x08 */ float field_0x8[2];
};
CHECK_SIZEOF(UnkEffectRW3Param1, 0x10);

struct UnkEffectRW3Param2 {
    UnkEffectRW3Param2(unsigned char field0 = 0, unsigned char field1 = 0, unsigned char field2 = 0)
        : field_0x0(field0), field_0x1(field1), field_0x2(field2) {
        RwRGBA white = {0xFF, 0xFF, 0xFF, 0xFF};
        field_0x3 = white;
        RwRGBA black = {0, 0, 0, 0};
        field_0x7 = black;
    }

    /* 0x00 */ unsigned char field_0x0;
    /* 0x01 */ unsigned char field_0x1;
    /* 0x02 */ unsigned char field_0x2;
    /* 0x03 */ RwRGBA field_0x3;
    /* 0x07 */ RwRGBA field_0x7;
};
CHECK_SIZEOF(UnkEffectRW3Param2, 0xB);

/* The original copy operations preserve two equal groups of six words. */
struct UnkEffectRW3Param3Part {
    UnkEffectRW3Param3Part(int field0, float field4, float field8, float fieldC, float field10,
                           float field14)
        : field_0x0(field0), field_0x4(field4), field_0x8(field8), field_0xC(fieldC),
          field_0x10(field10), field_0x14(field14) {}

    /* 0x00 */ int field_0x0;
    /* 0x04 */ float field_0x4;
    /* 0x08 */ float field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF(UnkEffectRW3Param3Part, 0x18);

struct UnkEffectRW3Param3 {
    UnkEffectRW3Param3(unsigned char field0 = 0, unsigned char field1 = 0xFF, int field8 = 0,
                       float fieldC = 0.0f, float field10 = 0.0f, float field14 = 0.0f,
                       float field18 = 0.0f, float field1C = 1.0f, int field20 = 0,
                       float field24 = 0.0f, float field28 = 0.0f, float field2C = 0.0f,
                       float field30 = 0.0f, float field34 = 1.0f)
        : field_0x0(field0), field_0x1(field1),
          field_0x8(field8, fieldC, field10, field14, field18, field1C),
          field_0x20(field20, field24, field28, field2C, field30, field34) {}

    /* 0x00 */ unsigned char field_0x0;
    /* 0x01 */ unsigned char field_0x1;
    /* 0x02 */ unsigned char field_0x2[3];
    /* 0x08 */ UnkEffectRW3Param3Part field_0x8;
    /* 0x20 */ UnkEffectRW3Param3Part field_0x20;
};
CHECK_SIZEOF(UnkEffectRW3Param3, 0x38);

struct UnkEffectRW3Param4 {
    UnkEffectRW3Param4(unsigned char field0 = 0, unsigned char field1 = 0, unsigned char field2 = 0)
        : field_0x0(field0), field_0x1(field1), field_0x2(field2) {
        RwV3d position = {0.0f, 0.0f, 0.0f};
        m_position = position;
    }

    /* 0x00 */ unsigned char field_0x0;
    /* 0x01 */ unsigned char field_0x1;
    /* 0x02 */ unsigned char field_0x2;
    /* 0x04 */ RwV3d m_position;
};
CHECK_SIZEOF(UnkEffectRW3Param4, 0x10);

} // namespace RW3
} // namespace Effect

#endif
