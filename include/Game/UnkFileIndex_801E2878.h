#ifndef GAME_UNKFILEINDEX_801E2878_H
#define GAME_UNKFILEINDEX_801E2878_H

#include <cstring>
#include "layout_check.h"

/* The paths include files and directories. For each letter, fn_801E2718 searches from
 * g_firstPathByLetter[letter - 'A'] up to the next entry. The final entry is the path count.
 * The names and the grouping in FileList.cpp are inferred from the lookup and initialization. */
extern const char *g_filePaths[];
extern const int g_filePathCount;
extern int g_firstPathByLetter[27];

/* The index of the game's file names by first letter (placeholder name, after the function that
 * constructs the only one). Its constructor fills g_firstPathByLetter, so the object needs no
 * data members. */
class UnkFileIndex_801E2878 {
  public:
    UnkFileIndex_801E2878() {
        memset(g_firstPathByLetter, 0xFF, sizeof(g_firstPathByLetter));

        for (int i = g_filePathCount - 1; i >= 0; i--) {
            const char letter = g_filePaths[i][0];

            if (letter >= 'A' && letter <= 'Z') {
                g_firstPathByLetter[letter - 'A'] = i;
            }
        }

        g_firstPathByLetter[26] = g_filePathCount;

        /* A letter that no path starts with takes the next letter's index. */
        for (int i = 25; i >= 0; i--) {
            if (g_firstPathByLetter[i] < 0) {
                g_firstPathByLetter[i] = g_firstPathByLetter[i + 1];
            }
        }
    }
};

#endif
