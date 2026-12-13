#ifndef GAME_BITTABLE_H
#define GAME_BITTABLE_H

#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

/* A table of width by height bits (class name from RTTI; the vtable is at USA 0x8051CE78). Each
 * row takes (width + 31) / 32 words. Member and parameter names are inferred from the
 * constructor (USA 0x80039E38) and the bit functions; the unsigned types follow their shifts. */
class BitTable {
  public:
    /* Allocates the bits and sets them all when value is true, clears them otherwise. */
    BitTable(u32 width, u32 height, bool value);
    virtual ~BitTable();
    /* Copies other's size and bits, replacing this table's bits (returns this). */
    BitTable &operator=(const BitTable &other);
    /* Sets the bit of column x in row y. */
    void fn_80039D0C(u32 x, u32 y);
    /* Clears the bit of column x in row y. */
    void fn_80039CD8(u32 x, u32 y);
    /* Returns whether the bit of column x in row y is set (const inferred: it only reads). */
    bool fn_80039CA0(u32 x, u32 y) const;

    /* 0x04 */ u32 m_width;
    /* 0x08 */ u32 m_height;
    /* 0x0C */ u32 m_rowWords;
    /* 0x10 */ u32 *m_bits;
};
CHECK_SIZEOF(SonicteamUSA::System::BitTable, 0x14);

} // namespace System
} // namespace SonicteamUSA

#endif
