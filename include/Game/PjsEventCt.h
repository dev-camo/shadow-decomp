#ifndef GAME_PJSEVENTCT_H
#define GAME_PJSEVENTCT_H

#include <cstring>
#include "Game/AllocateMemory.h"

/* "_CT", the tag in a file name that a two-digit cut number follows (name inferred; in the North
 * American Xbox release at .data 0x51B0D0). fn_801720D8 and fn_801726A0 search names for it too. */
extern const char *g_eventCutTag;

/* Searches name for "_CT" up to its first '.' (a '.' in the first character does not count). With
 * the tag it returns (c1 - '0') * 10 + (c2 - '0') for the two characters c1 and c2 after it, or 0
 * without the tag. The two characters are read without checking the length or that they are
 * digits ("_CTXY" gives 441). The first "_CT" found is used: when it ends the name, the second
 * character read lies one byte past the copy's allocation; with one character after it, the
 * second character read is the copy's terminator. name must not be null or empty: the function
 * passes a null pointer on to strstr, and its loop over the characters assumes at least one
 * (name and behaviour inferred from its body and callers; confirmed free function in the North
 * American Xbox release at 0x22D000; the parameter's const qualifier is inferred). */
int ParseEventCutNumber(const char *name);

/* Returns a copy of name that ends at its first '.' (a '.' in the first character does not count),
 * or null for a null name (name inferred). The caller frees the copy with FreeMemory. The loop
 * assumes at least one character. ParseEventCutNumber, fn_801720D8, fn_801726A0 and fn_80172868
 * expand it (they call strlen at USA (GUPE8P) 0x80329540, 0x80172108, 0x801726D0 and 0x80172888).
 * In the North American Xbox release it is a function of its own (0x22C4A0), and the same four
 * call it. */
inline char *CopyNameWithoutExtension(const char *name) {
    if (name != NULL) {
        size_t length = strlen(name);
        char *copy = static_cast<char *>(AllocateMemory(length + 1, HEAP_ETC));
        strcpy(copy, name);
        for (length--; length != 0; length--) {
            if (copy[length] == '.') {
                copy[length] = '\0';
            }
        }
        return copy;
    }
    return NULL;
}

#endif
