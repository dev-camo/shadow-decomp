#ifndef GAME_CSD_CSDBYTEORDER_H
#define GAME_CSD_CSDBYTEORDER_H

#include <cstdint>

/* Byte order conversion for the library's file data, whose words are four bytes even where the
 * SDK's u32 is wider. Names are inferred. */
namespace Chao {
namespace CSD {

inline std::uint32_t SwapU32(std::uint32_t value) {
    return (value >> 24) | ((value >> 8) & 0xFF00) | ((value << 8) & 0xFF0000) | (value << 24);
}

inline std::uint16_t SwapU16(std::uint16_t value) {
    return ((value >> 8) & 0xFF) | ((value << 8) & 0xFF00);
}

/* Reverses the bytes of the value at data, whose size is 2 or 4 bytes (other sizes are left as they
 * are). The value must be aligned for its size. Defined in csdByteOrder.cpp. */
void SwapBytes(void *data, int size);

} // namespace CSD
} // namespace Chao

#endif
