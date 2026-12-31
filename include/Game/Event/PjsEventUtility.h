#ifndef GAME_EVENT_PJSEVENTUTILITY_H
#define GAME_EVENT_PJSEVENTUTILITY_H

#include <cstring>
#include "Game/System/AllocateMemory.h"

/* What the lists of an event scene's players and objects need to read file names (names inferred).
 *
 * "_CT", the tag in a file name that a two-digit cut number follows. */
extern const char *g_eventCutTag;

/* The number of the cut that a file of a scene is for: the two characters behind "_CT", taken as
 * digits, or 0 without the tag. The search ends at the first '.' of the name. fileName must have at
 * least one character. */
int GetEventCutNumber(const char *fileName);

/* Returns a copy of name that ends at its first '.' (one in the first character does not count), or
 * null for a null name. The caller frees it with FreeMemory. name must have at least one character.
 * The North American Xbox release has it as a function of its own (0x22C4A0). GetEventCutNumber,
 * PjsEventPlayerList::GetCloneNumber and FindOrCreateEntry of both lists call it there and expand
 * it here. */
inline char *CopyNameWithoutExtension(const char *name) {
    if (name) {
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
