#ifndef GAME_UNKDIGEST_80298D84_H
#define GAME_UNKDIGEST_80298D84_H

#include "layout_check.h"
#include <dolphin/types.h>

/* An MD5 digest calculation (placeholder name after its constructor at USA (GUPE8P) 0x80298D84;
 * fn_802982B8 loads MD5's four initial words 0x67452301, 0xEFCDAB89, 0x98BADCFE and 0x10325476).
 * Its file has no source yet; only what the memory-card task calls is declared. */
class UnkDigest_80298D84 {
  public:
    UnkDigest_80298D84();
    /* Clears the three parts below. */
    ~UnkDigest_80298D84();

    /* Starts a digest. */
    void fn_802982B8();
    /* Adds size bytes of data. */
    void fn_802981C0(const void *data, u32 size);
    /* Writes the 16-byte digest to digest. */
    void fn_80297FF4(u8 *digest);

    /* Layout from the destructor, which clears 8, 16 and 64 bytes at these offsets. */
    /* 0x00 */ u8 field_0x0[0x8];
    /* 0x08 */ u8 field_0x8[0x10];
    /* 0x18 */ u8 field_0x18[0x40];
};
CHECK_SIZEOF(UnkDigest_80298D84, 0x58);

#endif
