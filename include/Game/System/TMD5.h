#ifndef GAME_SYSTEM_TMD5_H
#define GAME_SYSTEM_TMD5_H

#include "layout_check.h"
#include <cstdint>
#include <dolphin/types.h>

/* TMD5: an MD5 digest calculation (Begin loads MD5's four initial words 0x67452301, 0xEFCDAB89,
 * 0x98BADCFE and 0x10325476). The class name and the method names Begin, Update, End and Transform
 * come from an unstripped PS2 binary of Sonic Heroes, where nMemoryCardUtil::MakeMD5 and CheckMD5
 * construct TMD5 on the stack and call Begin, Update and End in the same order. Member names are
 * inferred from the MD5 algorithm. */
class TMD5 {
  public:
    TMD5();
    /* Clears the three parts below. */
    ~TMD5();

    /* Starts a digest. */
    void Begin();
    /* Adds size bytes of data. */
    void Update(const void *data, std::uint32_t size);
    /* Writes the 16-byte digest to digest. */
    void End(void *digest);
    /* Runs the 64 MD5 steps on one 16-word block and adds the result to state. */
    void Transform(std::uint32_t *state, std::uint32_t *block);

    /* The destructor clears the three parts. */
    /* 0x00 */ std::uint32_t m_bitCount[2]; // number of bits added, low word first
    /* 0x08 */ std::uint32_t m_state[4];
    /* 0x18 */ u8 m_buffer[64]; // bytes of the current block not yet transformed
};
CHECK_SIZEOF(TMD5, 0x58);

#endif
