/* A DES cipher on 8-byte blocks that keeps every bit in a byte of its own (class placeholder
 * name UnkCipher_80297FBC; the file name is a placeholder after its first function). The
 * memory-card save code encrypts and decrypts the save data with it. Table and local names are
 * inferred from the standard DES algorithm. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/UnkCipher_80297FBC.h"
#include <cstring>

/* The standard DES tables, with bit numbers counted from 0. */

/* Initial permutation, as two tables for the left and the right half. The cipher loads them
 * through two base registers; one 64-entry table indexed with j + 32 (or a [2][32] table) is
 * loaded through a single moving pointer instead. */
static const int s_initialPermutationLeft[32] = {
    57, 49, 41, 33, 25, 17, 9,  1, 59, 51, 43, 35, 27, 19, 11, 3,
    61, 53, 45, 37, 29, 21, 13, 5, 63, 55, 47, 39, 31, 23, 15, 7,
};
static const int s_initialPermutationRight[32] = {
    56, 48, 40, 32, 24, 16, 8,  0, 58, 50, 42, 34, 26, 18, 10, 2,
    60, 52, 44, 36, 28, 20, 12, 4, 62, 54, 46, 38, 30, 22, 14, 6,
};

/* Final permutation (the inverse of the initial one). */
static const int s_finalPermutation[64] = {
    39, 7,  47, 15, 55, 23, 63, 31, 38, 6,  46, 14, 54, 22, 62, 30, 37, 5,  45, 13, 53, 21,
    61, 29, 36, 4,  44, 12, 52, 20, 60, 28, 35, 3,  43, 11, 51, 19, 59, 27, 34, 2,  42, 10,
    50, 18, 58, 26, 33, 1,  41, 9,  49, 17, 57, 25, 32, 0,  40, 8,  48, 16, 56, 24,
};

/* Expansion of the 32-bit half to 48 bits. */
static const int s_expansion[48] = {
    31, 0,  1,  2,  3,  4,  3,  4,  5,  6,  7,  8,  7,  8,  9,  10, 11, 12, 11, 12, 13, 14, 15, 16,
    15, 16, 17, 18, 19, 20, 19, 20, 21, 22, 23, 24, 23, 24, 25, 26, 27, 28, 27, 28, 29, 30, 31, 0,
};

/* Permutation of the S-box output. */
static const int s_permutation[32] = {
    15, 6, 19, 20, 28, 11, 27, 16, 0,  14, 22, 25, 4,  17, 30, 9,
    1,  7, 23, 13, 31, 26, 2,  8,  18, 12, 29, 5,  21, 10, 3,  24,
};

/* The eight S-boxes, each four rows of 16 values. */
static const int s_sBoxes[8][4][16] = {
    {
        {14, 4, 13, 1, 2, 15, 11, 8, 3, 10, 6, 12, 5, 9, 0, 7},
        {0, 15, 7, 4, 14, 2, 13, 1, 10, 6, 12, 11, 9, 5, 3, 8},
        {4, 1, 14, 8, 13, 6, 2, 11, 15, 12, 9, 7, 3, 10, 5, 0},
        {15, 12, 8, 2, 4, 9, 1, 7, 5, 11, 3, 14, 10, 0, 6, 13},
    },
    {
        {15, 1, 8, 14, 6, 11, 3, 4, 9, 7, 2, 13, 12, 0, 5, 10},
        {3, 13, 4, 7, 15, 2, 8, 14, 12, 0, 1, 10, 6, 9, 11, 5},
        {0, 14, 7, 11, 10, 4, 13, 1, 5, 8, 12, 6, 9, 3, 2, 15},
        {13, 8, 10, 1, 3, 15, 4, 2, 11, 6, 7, 12, 0, 5, 14, 9},
    },
    {
        {10, 0, 9, 14, 6, 3, 15, 5, 1, 13, 12, 7, 11, 4, 2, 8},
        {13, 7, 0, 9, 3, 4, 6, 10, 2, 8, 5, 14, 12, 11, 15, 1},
        {13, 6, 4, 9, 8, 15, 3, 0, 11, 1, 2, 12, 5, 10, 14, 7},
        {1, 10, 13, 0, 6, 9, 8, 7, 4, 15, 14, 3, 11, 5, 2, 12},
    },
    {
        {7, 13, 14, 3, 0, 6, 9, 10, 1, 2, 8, 5, 11, 12, 4, 15},
        {13, 8, 11, 5, 6, 15, 0, 3, 4, 7, 2, 12, 1, 10, 14, 9},
        {10, 6, 9, 0, 12, 11, 7, 13, 15, 1, 3, 14, 5, 2, 8, 4},
        {3, 15, 0, 6, 10, 1, 13, 8, 9, 4, 5, 11, 12, 7, 2, 14},
    },
    {
        {2, 12, 4, 1, 7, 10, 11, 6, 8, 5, 3, 15, 13, 0, 14, 9},
        {14, 11, 2, 12, 4, 7, 13, 1, 5, 0, 15, 10, 3, 9, 8, 6},
        {4, 2, 1, 11, 10, 13, 7, 8, 15, 9, 12, 5, 6, 3, 0, 14},
        {11, 8, 12, 7, 1, 14, 2, 13, 6, 15, 0, 9, 10, 4, 5, 3},
    },
    {
        {12, 1, 10, 15, 9, 2, 6, 8, 0, 13, 3, 4, 14, 7, 5, 11},
        {10, 15, 4, 2, 7, 12, 9, 5, 6, 1, 13, 14, 0, 11, 3, 8},
        {9, 14, 15, 5, 2, 8, 12, 3, 7, 0, 4, 10, 1, 13, 11, 6},
        {4, 3, 2, 12, 9, 5, 15, 10, 11, 14, 1, 7, 6, 0, 8, 13},
    },
    {
        {4, 11, 2, 14, 15, 0, 8, 13, 3, 12, 9, 7, 5, 10, 6, 1},
        {13, 0, 11, 7, 4, 9, 1, 10, 14, 3, 5, 12, 2, 15, 8, 6},
        {1, 4, 11, 13, 12, 3, 7, 14, 10, 15, 6, 8, 0, 5, 9, 2},
        {6, 11, 13, 8, 1, 4, 10, 7, 9, 5, 0, 15, 14, 2, 3, 12},
    },
    {
        {13, 2, 8, 4, 6, 15, 11, 1, 10, 9, 3, 14, 5, 0, 12, 7},
        {1, 15, 13, 8, 10, 3, 7, 4, 12, 5, 6, 11, 0, 14, 9, 2},
        {7, 11, 4, 1, 9, 12, 14, 2, 0, 6, 10, 13, 15, 3, 5, 8},
        {2, 1, 14, 7, 4, 10, 8, 13, 15, 12, 9, 0, 3, 5, 6, 11},
    },
};

/* Permuted choice 1: the 56 key bits that are used. */
static const int s_keyPermutation1[56] = {
    56, 48, 40, 32, 24, 16, 8,  0,  57, 49, 41, 33, 25, 17, 9,  1,  58, 50, 42,
    34, 26, 18, 10, 2,  59, 51, 43, 35, 62, 54, 46, 38, 30, 22, 14, 6,  61, 53,
    45, 37, 29, 21, 13, 5,  60, 52, 44, 36, 28, 20, 12, 4,  27, 19, 11, 3,
};

/* Permuted choice 2: the 48 bits of each round key. */
static const int s_keyPermutation2[48] = {
    13, 16, 10, 23, 0,  4,  2,  27, 14, 5,  20, 9,  22, 18, 11, 3,  25, 7,  15, 6,  26, 19, 12, 1,
    40, 51, 30, 36, 46, 54, 29, 39, 50, 44, 32, 47, 43, 48, 38, 55, 33, 52, 45, 41, 49, 35, 28, 31,
};

/* How far each round key has rotated the two key halves in total. */
static const int s_keyRotations[16] = {
    1, 2, 4, 6, 8, 10, 12, 14, 15, 17, 19, 21, 23, 25, 27, 28,
};

/* Returns bit index of the bit string data, counting from the top bit of the first byte. */
#define DES_BIT(data, index) (((data)[(index) / 8] & (1 << (7 - (index) % 8))) != 0)

UnkCipher_80297FBC::UnkCipher_80297FBC() {
    memset(m_roundKeys, 0, sizeof(m_roundKeys));
}

UnkCipher_80297FBC::~UnkCipher_80297FBC() {
    memset(m_roundKeys, 0, sizeof(m_roundKeys));
}

void UnkCipher_80297FBC::fn_80297E18(const char *key) {
    char selected[56];
    char rotated[56];

    memset(selected, 0, sizeof(selected));
    for (int j = 0; j < 56; j++) {
        selected[j] = DES_BIT(key, s_keyPermutation1[j]);
    }
    for (int i = 0; i < 16; i++) {
        char *roundKey = m_roundKeys[i];

        for (int j = 0; j < 28; j++) {
            int from = (j + s_keyRotations[i]) % 28;
            rotated[j] = selected[from];
            rotated[j + 28] = selected[from + 28];
        }
        for (int j = 0; j < 48; j++) {
            roundKey[j] = rotated[s_keyPermutation2[j]];
        }
    }
}

void UnkCipher_80297FBC::fn_80297AB0(const char *in, char *out, int encrypt) {
    char mixed[48];
    /* The two halves are one 64-byte array: the frame places it between expanded and mixed,
     * where two 32-byte arrays would be placed among the other 32-byte locals. */
    char block[64];
    char expanded[48];
    char substituted[32];
    char permuted[32];
    char *left = &block[0];
    char *right = &block[32];

    for (int j = 0; j < 32; j++) {
        left[j] = DES_BIT(in, s_initialPermutationLeft[j]);
        right[j] = DES_BIT(in, s_initialPermutationRight[j]);
    }
    for (int round = 0; round < 16; round++) {
        /* Decryption applies the round keys in reverse order. */
        const char *roundKey = m_roundKeys[encrypt != 0 ? round : 15 - round];

        for (int j = 0; j < 48; j++) {
            expanded[j] = right[s_expansion[j]];
        }
        for (int j = 0; j < 48; j++) {
            mixed[j] = expanded[j] ^ roundKey[j];
        }
        for (int j = 0; j < 8; j++) {
            int row = 0;
            int column = 0;

            row |= mixed[j * 6 + 0] << 1;
            row |= mixed[j * 6 + 5];
            column |= mixed[j * 6 + 1] << 3;
            column |= mixed[j * 6 + 2] << 2;
            column |= mixed[j * 6 + 3] << 1;
            column |= mixed[j * 6 + 4];

            char value = s_sBoxes[j][row][column];
            substituted[j * 4 + 0] = (value >> 3) & 1;
            substituted[j * 4 + 1] = (value >> 2) & 1;
            substituted[j * 4 + 2] = (value >> 1) & 1;
            substituted[j * 4 + 3] = value & 1;
        }
        for (int j = 0; j < 32; j++) {
            permuted[j] = substituted[s_permutation[j]];
        }
        for (int j = 0; j < 32; j++) {
            char previous = left[j];
            left[j] = right[j];
            right[j] = permuted[j] ^ previous;
        }
    }

    /* The last round's halves are joined as right then left. */
    memset(out, 0, 8);
    for (int j = 0; j < 64; j++) {
        int from = s_finalPermutation[j];
        if (from < 32) {
            if (right[from]) {
                out[j / 8] |= 1 << (7 - j % 8);
            }
        } else if (left[from - 32]) {
            out[j / 8] |= 1 << (7 - j % 8);
        }
    }
}
