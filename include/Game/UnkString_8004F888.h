#ifndef GAME_UNKSTRING_8004F888_H
#define GAME_UNKSTRING_8004F888_H

#include <dolphin/types.h>
#include <string>
#include "layout_check.h"

/* The game's strings are std::string (see <string>). These are game functions on them that are
 * not recovered yet. */
CHECK_SIZEOF(std::string, 0xC);

extern "C" {
/* A comparison of the string with text that returns 0 when they are equal (behaviour inferred). */
int fn_8003C864(const std::string *string, const char *text);
/* Returns a copy of string with text appended (behaviour from its body: it copies string, appends
 * text with fn_8004F634 and copy-constructs the result from the copy). */
std::string fn_8004F5DC(const std::string &string, const char *text);
/* Compares the characters of left with those of right; a negative result orders left first
 * (behaviour inferred from its callers). */
int fn_801AC364(const std::string *left, const std::string *right);
}

/* Matching workaround: inline is inferred and chosen so that value_compare calls std::less out of
 * line (revisit when the string's comparison is recovered). The bool return type is inferred too.
 * Orders two strings by their characters (inferred). The USA release has a function with this
 * behaviour at 0x801AC340, which the copy of std::less for these strings (0x801AC308) calls.
 * Declaring it inline is inferred: declared but not inline, value_compare expands std::less,
 * where the original calls it out of line (0x801EBB40). The copy of std::less that this unit then
 * emits expands the call and differs from 0x801AC308, which converts the result of 0x801AC340
 * from a byte to bool; the original return type is probably not bool and is not recovered. */
namespace std {
/* In std, the namespace of both operands, so that std::less finds it by argument-dependent
 * lookup. */
inline bool operator<(const string &left, const string &right) {
    return fn_801AC364(&left, &right) < 0;
}
} // namespace std

#endif
