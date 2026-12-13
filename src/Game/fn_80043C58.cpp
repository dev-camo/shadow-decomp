/* The game's byte-order helpers (placeholder names; the file's name is not known). The functions
 * are defined in reverse address order because the compiler emits them in reverse definition
 * order. The swaps are written as shifts and masks, which the compiler turns into byte-reversed
 * stores (sthbrx/stwbrx). */
#include "Game/fn_80043C58.h"
#include <dolphin/types.h>
#include <cstdint>

/* Rounds address up to a multiple of alignment, a power of two (name inferred). It is the
 * pointer form of the integer AlignUp at USA 0x80045FA0, which does the same rounding. It is an
 * inline function rather than an expression in place: written in place, the same expression
 * allocates the registers of fn_80043C58 differently from the game. */
static inline unsigned char *AlignUp(unsigned char *address, std::uintptr_t alignment) {
    std::uintptr_t value = reinterpret_cast<std::uintptr_t>(address);
    return reinterpret_cast<unsigned char *>((value + alignment - 1) & ~(alignment - 1));
}

void fn_80043D0C(void *data, int size) {
    u32 *value = static_cast<u32 *>(data);

    for (int offset = 0; offset < size; offset += 4) {
        *value = ((*value >> 24) & 0xFF) | ((*value >> 8) & 0xFF00) | ((*value << 8) & 0xFF0000) |
                 ((*value << 24) & 0xFF000000);
        value++;
    }
}

void fn_80043CE4(void *data, int size) {
    u16 *value = static_cast<u16 *>(data);

    for (int offset = 0; offset < size; offset += 2) {
        *value = ((*value >> 8) & 0xFF) | ((*value << 8) & 0xFF00);
        value++;
    }
}

void fn_80043C58(void *data, const char *format, int count) {
    unsigned char *position = static_cast<unsigned char *>(data);

    for (int i = 0; i < count; i++) {
        for (const char *type = format; *type != '\0'; type++) {
            switch (*type) {
            case 'C':
            case 'c':
                position += 1;
                break;
            case 'S':
            case 's': {
                position = AlignUp(position, sizeof(u16));
                u16 *value = reinterpret_cast<u16 *>(position);
                *value = ((*value >> 8) & 0xFF) | ((*value << 8) & 0xFF00);
                position += sizeof(u16);
                break;
            }
            case 'I':
            case 'i':
            case 'F':
            case 'f':
            case 'X':
            case 'x': {
                position = AlignUp(position, sizeof(u32));
                u32 *value = reinterpret_cast<u32 *>(position);
                *value = ((*value >> 24) & 0xFF) | ((*value >> 8) & 0xFF00) |
                         ((*value << 8) & 0xFF0000) | ((*value << 24) & 0xFF000000);
                position += sizeof(u32);
                break;
            }
            }
        }
    }
}
