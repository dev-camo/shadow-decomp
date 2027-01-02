/* The functions that swap the bytes of the game's files. The file name is inferred from the
 * contents and the link order: most files of this folder are linked in alphabetical order, and this
 * one stands between DestroyManager.cpp and ExpandBG.cpp. The functions are defined in reverse
 * address order because the compiler emits them in reverse definition order. The compiler turns the
 * shifts and masks into byte-reversed stores (sthbrx, stwbrx). */
#include "Game/System/Endian.h"
#include <dolphin/types.h>
#include <cstdint>

#ifndef PLATFORM_PS2

/* Rounds address up to a multiple of alignment, which is a power of two.
 * Matching workaround: an inferred inline function (name inferred). Only the GameCube releases
 * swap bytes, so no other release can have a copy. SwapRecords (USA (GUPE8P) 0x80043C58) gets
 * other registers when the rounding is written in place, with the position as a pointer or as an
 * integer and with or without a call of the swap functions. Revisit if a form without the function
 * gives the original's registers. */
static inline unsigned char *AlignUp(unsigned char *address, std::uintptr_t alignment) {
    std::uintptr_t value = reinterpret_cast<std::uintptr_t>(address);
    return reinterpret_cast<unsigned char *>((value + alignment - 1) & ~(alignment - 1));
}

void SwapWords(void *data, int size) {
    u32 *value = static_cast<u32 *>(data);

    for (int offset = 0; offset < size; offset += 4) {
        *value = ((*value >> 24) & 0xFF) | ((*value >> 8) & 0xFF00) | ((*value << 8) & 0xFF0000) |
                 ((*value << 24) & 0xFF000000);
        value++;
    }
}

void SwapHalfwords(void *data, int size) {
    u16 *value = static_cast<u16 *>(data);

    for (int offset = 0; offset < size; offset += 2) {
        *value = ((*value >> 8) & 0xFF) | ((*value << 8) & 0xFF00);
        value++;
    }
}

void SwapRecords(void *data, const char *format, int count) {
    unsigned char *position = static_cast<unsigned char *>(data);

    for (int i = 0; i < count; i++) {
        for (const char *type = format; *type != '\0'; type++) {
            switch (*type) {
            case 'C':
            case 'c':
                position += 1;
                break;
            case 'S':
            case 's':
                position = AlignUp(position, sizeof(u16));
                SwapHalfwords(position, sizeof(u16));
                position += sizeof(u16);
                break;
            case 'I':
            case 'i':
            case 'F':
            case 'f':
            case 'X':
            case 'x':
                position = AlignUp(position, sizeof(u32));
                SwapWords(position, sizeof(u32));
                position += sizeof(u32);
                break;
            }
        }
    }
}

#endif
