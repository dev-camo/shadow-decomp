#ifndef GAME_SYSTEM_TDES_H
#define GAME_SYSTEM_TDES_H

#include "layout_check.h"
#include <dolphin/types.h>

/* TDes: a DES cipher on 8-byte blocks that stores each bit of the 16 48-bit round keys in its own
 * byte. The class name and the method names MakeKey and Crypt come from an unstripped PS2 binary
 * of Sonic Heroes, where nMemoryCardUtil::Crypt constructs TDes on the stack and calls MakeKey and
 * Crypt in the same order with the same 0x300-byte layout. The member name m_roundKeys is inferred
 * from the DES algorithm. */
class TDes {
  public:
    TDes();
    /* Clears the round keys. */
    ~TDes();

    /* Sets the 8-byte key (read as signed chars). */
    void MakeKey(const char *key);
    /* Transforms the 8-byte block in into out; the memory-card task passes 1 to encrypt and 0 to
     * decrypt. */
    void Crypt(const char *in, char *out, int encrypt);

    /* The 16 round keys of 48 bits, one bit per byte. The constructor and the destructor clear
     * them. */
    /* 0x000 */ char m_roundKeys[16][48];
};
CHECK_SIZEOF(TDes, 0x300);

#endif
