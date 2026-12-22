#ifndef GAME_CSD_BYTEORDER_H
#define GAME_CSD_BYTEORDER_H

#include <dolphin/types.h>

/* Byte order conversion for the library's file data. Names are inferred. */
namespace Chao {
namespace CSD {

inline u32 SwapU32(u32 value) {
    return (value >> 24) | ((value >> 8) & 0xFF00) | ((value << 8) & 0xFF0000) | (value << 24);
}

inline u16 SwapU16(u16 value) {
    return ((value >> 8) & 0xFF) | ((value << 8) & 0xFF00);
}

/* Reverses the bytes of the value at data, whose size is 2 or 4 bytes (other sizes are left as they
 * are). Defined in fn_8035E528.cpp. */
void SwapBytes(void *data, int size);

} // namespace CSD
} // namespace Chao

#endif
