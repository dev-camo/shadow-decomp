#ifndef GAME_UNKSINGLETON_8000DCC0_H
#define GAME_UNKSINGLETON_8000DCC0_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The record that the object returned by fn_8000DCC0 points to (placeholder name; only the floats
 * at 0x68 and 0x6C, which RainEffect reads, and at 0x80 and 0x84 are mapped; the size is not
 * known). */
struct UnkRecord_8000DCC0 {
    /* 0x00 */ u8 field_0x0[0x68];
    /* 0x68 */ float field_0x68;
    /* 0x6C */ float field_0x6C;
    /* 0x70 */ u8 field_0x70[0x80 - 0x70];
    /* GiHPGaugeEnemyImpl does not draw its gauge when the gauge's depth is below field_0x80 or
     * above field_0x84 (meanings unknown). */
    /* 0x80 */ float field_0x80;
    /* 0x84 */ float field_0x84;
};
CHECK_OFFSETOF(UnkRecord_8000DCC0, field_0x6C, 0x6C);
CHECK_OFFSETOF(UnkRecord_8000DCC0, field_0x84, 0x84);

/* The object that fn_8000DCC0 returns: a static object (at 0x8056EE5C in the USA release) that the
 * function constructs and registers for destruction on first use (behaviour inferred, as for
 * fn_80009548). Its first member points to the record above. The original class is unknown. */
class UnkSingleton_8000DCC0 {
  public:
    /* Returns the int at 0x805F0174 in the USA release without reading the object: the index that
     * fn_80271D28 stores there together with the first word of that record of the table at
     * 0x80584104 (lbl_805F0170). GiHPGaugeEnemyImpl passes it as the index of that table's record
     * (the current screen's, meaning inferred). Its three call sites call it through the object
     * that fn_8000DCC0 returns, so it is declared as a member (inferred). */
    int fn_800623A0();

    /* 0x00 */ UnkRecord_8000DCC0 *field_0x0;
};

extern "C" {
UnkSingleton_8000DCC0 *fn_8000DCC0(void);
}

#endif
