#ifndef GAME_UNKSTRING_8004F888_H
#define GAME_UNKSTRING_8004F888_H

#include <dolphin/types.h>
#include <memory>
#include "layout_check.h"

/* Native "basic_string::length error" and "string constructor: n > max_size" diagnostics
 * identify this as basic_string. Keep the placeholder until its template arguments and complete
 * type are recovered. The length and capacity words are inferred from string resizing. */
class UnkString_8004F888 {
  public:
    explicit UnkString_8004F888(const std::allocator<char> &allocator = std::allocator<char>());
    UnkString_8004F888(const char *chars,
                       const std::allocator<char> &allocator = std::allocator<char>());
    UnkString_8004F888(const UnkString_8004F888 &other);
    ~UnkString_8004F888();
    UnkString_8004F888 &operator=(const UnkString_8004F888 &other);

    /* 0x0 */ u32 field_0x0; // Length (inferred).
    /* 0x4 */ u32 field_0x4; // Capacity (inferred).
    /* 0x8 */ char *m_chars;
};
CHECK_SIZEOF(UnkString_8004F888, 0xC);

extern "C" {
/* Placeholder for the observed helper ABI: both callers ignore its return, and the native
 * helper does not read the allocator argument. */
void fn_80014DA0(u32 *capacity, const std::allocator<char> &allocator);
/* Accessors of the string: its characters (a null pointer reads as the empty string), a comparison
 * with text that returns 0 when they are equal (behaviour inferred), and assigning the characters
 * of text to the string. */
const char *fn_80014E50(const UnkString_8004F888 *string);
int fn_8003C864(const UnkString_8004F888 *string, const char *text);
void fn_80014CF4(UnkString_8004F888 *string, const char *text);
/* Returns a copy of string with text appended (behaviour from its body: it copies string, appends
 * text with fn_8004F634 and copy-constructs the result from the copy). */
UnkString_8004F888 fn_8004F5DC(const UnkString_8004F888 &string, const char *text);
/* Compares the characters of left with those of right; a negative result orders left first
 * (behaviour inferred from its callers). */
int fn_801AC364(const UnkString_8004F888 *left, const UnkString_8004F888 *right);
}

/* Matching workaround: inline is inferred and chosen so that value_compare calls std::less out of
 * line (revisit when the string's comparison is recovered). The bool return type is inferred too.
 * Orders two strings by their characters (inferred). The USA release has a function with this
 * behaviour at 0x801AC340, which the copy of std::less for these strings (0x801AC308) calls.
 * Declaring it inline is inferred: declared but not inline, value_compare expands std::less,
 * where the original calls it out of line (0x801EBB40). The copy of std::less that this unit then
 * emits expands the call and differs from 0x801AC308, which converts the result of 0x801AC340
 * from a byte to bool; the original return type is probably not bool and is not recovered. */
inline bool operator<(const UnkString_8004F888 &left, const UnkString_8004F888 &right) {
    return fn_801AC364(&left, &right) < 0;
}

#endif
