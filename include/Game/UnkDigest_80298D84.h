#ifndef GAME_UNKDIGEST_80298D84_H
#define GAME_UNKDIGEST_80298D84_H

#include "layout_check.h"
#include <cstdint>
#include <dolphin/types.h>

/* An MD5 digest calculation (placeholder name after its constructor at USA (GUPE8P) 0x80298D84;
 * fn_802982B8 loads MD5's four initial words 0x67452301, 0xEFCDAB89, 0x98BADCFE and 0x10325476).
 * Defined in Game/fn_80297FF4.cpp. Member names are inferred from the MD5 algorithm. */
class UnkDigest_80298D84 {
  public:
    UnkDigest_80298D84();
    /* Clears the three parts below. */
    ~UnkDigest_80298D84();

    /* Starts a digest. */
    void fn_802982B8();
    /* Adds size bytes of data. */
    void fn_802981C0(const void *data, std::uint32_t size);
    /* Writes the 16-byte digest to digest. */
    void fn_80297FF4(u8 *digest);
    /* Runs the 64 MD5 steps on one 16-word block and adds the result to state. */
    void fn_802982F8(std::uint32_t *state, const std::uint32_t *block);

    /* The destructor clears the three parts. */
    /* 0x00 */ std::uint32_t m_bitCount[2]; // number of bits added, low word first
    /* 0x08 */ std::uint32_t m_state[4];
    /* 0x18 */ u8 m_buffer[64]; // bytes of the current block not yet transformed
};
CHECK_SIZEOF(UnkDigest_80298D84, 0x58);

#endif
