#ifndef GAME_UNKCIPHER_80297FBC_H
#define GAME_UNKCIPHER_80297FBC_H

#include "layout_check.h"
#include <dolphin/types.h>

/* A DES-style cipher on 8-byte blocks (placeholder name after its constructor at USA (GUPE8P)
 * 0x80297FBC): fn_80297E18 selects 56 key bits through a table and fills 16 round keys of 48
 * one-byte bits, the 0x300 bytes of the object. Its file has no source yet; only what the
 * memory-card task calls is declared. */
class UnkCipher_80297FBC {
  public:
    UnkCipher_80297FBC();
    /* Clears the object. */
    ~UnkCipher_80297FBC();

    /* Sets the 8-byte key (read as signed chars). */
    void fn_80297E18(const char *key);
    /* Transforms the 8-byte block in into out; the memory-card task passes 1 to encrypt and 0 to
     * decrypt. */
    void fn_80297AB0(const u8 *in, u8 *out, int encrypt);

    /* The constructor and the destructor clear all 0x300 bytes. */
    /* 0x000 */ u8 field_0x0[0x300];
};
CHECK_SIZEOF(UnkCipher_80297FBC, 0x300);

#endif
