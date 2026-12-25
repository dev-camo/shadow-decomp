/* SonicteamUSA::System::BitTable (USA (GUPE8P) 0x80039CA0..0x80039ED4; Japan (GUPJ8P) and PAL
 * (GUPP8P) 0x28 higher). Definitions are in reverse address order (deferred inlining emits the
 * last-defined function first). */
#include "Game/BitTable.h"
#include "Game/AllocateMemory.h"
#include <cstring>

namespace SonicteamUSA {
namespace System {

/* The bits come from AllocateMemory and are set to 1 when value is true, or from the zero-filling
 * AllocateClearedMemory otherwise. An allocation failure is not checked. */
BitTable::BitTable(u32 width, u32 height, bool value)
    : m_width(width), m_height(height), m_rowWords((width + 31) / 32) {
    const u32 size = m_height * (m_rowWords * sizeof(u32));
    if (value) {
        m_bits = static_cast<u32 *>(AllocateMemory(size, HEAP_ETC));
        memset(m_bits, 0xFF, size);
    } else {
        m_bits = static_cast<u32 *>(AllocateClearedMemory(1, size, HEAP_ETC));
    }
}

/* Frees m_bits without a null test, where operator= tests first (unchecked contract). */
BitTable::~BitTable() {
    FreeMemory(m_bits);
    m_bits = NULL;
}

/* The new size comes from other's width, not from its row words (the two agree for every table
 * the constructor builds). */
BitTable &BitTable::operator=(const BitTable &other) {
    if (this == &other) {
        return *this;
    }
    m_width = other.m_width;
    m_height = other.m_height;
    m_rowWords = other.m_rowWords;
    if (m_bits != NULL) {
        FreeMemory(m_bits);
    }
    const u32 size = m_height * ((m_width + 31) / 32 * sizeof(u32));
    m_bits = static_cast<u32 *>(AllocateMemory(size, HEAP_ETC));
    memcpy(m_bits, other.m_bits, size);
    return *this;
}

/* The bit functions do not check x and y against the table's size. */
void BitTable::fn_80039D0C(u32 x, u32 y) {
    m_bits[x / 32 + y * m_rowWords] |= 1u << (x % 32);
}

void BitTable::fn_80039CD8(u32 x, u32 y) {
    m_bits[x / 32 + y * m_rowWords] &= ~(1u << (x % 32));
}

bool BitTable::fn_80039CA0(u32 x, u32 y) const {
    return (m_bits[x / 32 + y * m_rowWords] & (1u << (x % 32))) != 0;
}

} // namespace System
} // namespace SonicteamUSA
