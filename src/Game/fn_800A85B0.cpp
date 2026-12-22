/* Player input-state mapping and vector updates. The original filename and the input-state
 * class name are unknown. */
#include "Game/MinMax.h"
#include "Game/PlayerBase.h"
#include "Game/UnkObject_80051734.h"
#include "Game/fn_8040D8DC.h"

/* The masks that the constructor copies to 0x2C. The update sets bit n of the word at 0x18 when
 * the entry's flags share a bit with mask n. */
static const u32 lbl_804B2B30[22] = {
    0x400, 0x400, 0x2,  0x1,   0x1,   0x2,  0x8, 0x10,   0x2000, 0x100,  0x80,
    0x200, 0x40,  0x80, 0x100, 0x200, 0x20, 0x4, 0x1000, 0x2000, 0x4000, 0x8000,
};

UnkObject_80079F8C::UnkObject_80079F8C()
    : field_0x10(0), field_0x14(-1), field_0x18(0), field_0x1C(0), field_0x20(0), field_0x24(0),
      field_0x84(0.0f) {
    for (int i = 0; i < 22; ++i) {
        field_0x2C[i] = lbl_804B2B30[i];
    }
}

UnkObject_80079F8C::~UnkObject_80079F8C() {}

/* index must be 0 or 1. Only the resulting entry number is range-checked. */
void UnkObject_80079F8C::fn_800A871C(int index) {
    const UnkObject_80051734 *mapping = UnkObjectSingleton_80051734::Instance();
    field_0x14 = mapping->field_0x11C[index];

    if (field_0x14 < 2) {
        field_0x10 = fn_80009208()->fn_8040DB6C(field_0x14);
    } else {
        field_0x10 = 0;
    }
}

void UnkObject_80079F8C::fn_800A85B0(float dt) {
    field_0x84 += dt;
    field_0x84 = Min(field_0x84, 1000.0f);
    field_0x28 = field_0x18;
    field_0x18 = 0;
    Fn8040DB6CEntry *entry = field_0x10;
    if (entry != 0) {
        u32 flags = entry->state.flags;
        const u32 *mask = field_0x2C;
        u32 bit = 1;
        for (int i = 0; i < 22; ++i) {
            if (flags & *mask) {
                field_0x18 |= bit;
            }
            bit <<= 1;
            ++mask;
        }
        field_0x0.x = entry->state.field_0x10.x;
        field_0x0.y = entry->state.field_0x10.y;
        field_0x8.x = entry->state.field_0x1C.x;
        field_0x8.y = entry->state.field_0x1C.y;
        if (fn_8040CCD4(&field_0x0) > 1.0f) {
            fn_8040CC6C(&field_0x0);
        }
        if (fn_8040CCD4(&field_0x8) > 1.0f) {
            fn_8040CC6C(&field_0x8);
        }
        /* Any mapped flag, or a first vector whose squared length is not below 0.0001f, resets
         * the float at 0x84. The original branches on the less-than result alone; >= would add
         * a cror. */
        if (field_0x18 != 0 || !(field_0x0.x * field_0x0.x + field_0x0.y * field_0x0.y < 0.0001f)) {
            field_0x84 = 0.0f;
        }
    } else {
        field_0x18 = 0;
        fn_8040CC5C(&field_0x0);
        fn_8040CC5C(&field_0x8);
    }
    field_0x1C = ~field_0x18;
    field_0x20 = field_0x18 & ~field_0x28;
    field_0x24 = field_0x28 & ~field_0x18;
}
