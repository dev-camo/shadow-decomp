#ifndef GAME_UNKFILEINDEX_801E2878_H
#define GAME_UNKFILEINDEX_801E2878_H

#include <cstring>
#include "layout_check.h"

/* The names of the game's files and the index that fn_801E2718 searches them with (USA (GUPE8P)
 * .data 0x8053E530, .sdata2 0x805F6498 and .bss 0x80583AF8; names and defining file unknown).
 * lbl_8053E530 holds g_unk805F6498 upper-case paths with their first letters in ascending
 * order. Once UnkFileIndex_801E2878 is constructed, lbl_80583AF8[n] is the index of the first
 * path that starts with the letter 'A' + n or a later one, and lbl_80583AF8[26] is the number of
 * paths. */
extern const char *lbl_8053E530[];
extern const int g_unk805F6498;
extern int lbl_80583AF8[27];

/* The index of the game's file names by first letter (placeholder name, after the function that
 * constructs the only one). The object is empty: the constructor fills lbl_80583AF8. */
class UnkFileIndex_801E2878 {
  public:
    UnkFileIndex_801E2878() {
        memset(lbl_80583AF8, 0xFF, sizeof(lbl_80583AF8));

        for (int i = g_unk805F6498 - 1; i >= 0; i--) {
            const char letter = lbl_8053E530[i][0];

            if (letter >= 'A' && letter <= 'Z') {
                lbl_80583AF8[letter - 'A'] = i;
            }
        }

        lbl_80583AF8[26] = g_unk805F6498;

        /* A letter that no path starts with takes the next letter's index. */
        for (int i = 25; i >= 0; i--) {
            if (lbl_80583AF8[i] < 0) {
                lbl_80583AF8[i] = lbl_80583AF8[i + 1];
            }
        }
    }
};

#endif
