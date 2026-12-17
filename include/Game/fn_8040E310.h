#ifndef GAME_FN_8040E310_H
#define GAME_FN_8040E310_H

#include "layout_check.h"

/* Inferred pad binding. Mode 0 is unused, 1 emits a key and 2 contributes a mask. */
struct Fn8040E310Object {
    Fn8040E310Object();
    ~Fn8040E310Object();
    void SetKey(unsigned short value);
    void SetMask(unsigned int value);

    /* 0x00 */ unsigned short key;
    /* 0x04 */ unsigned int mask;
    /* 0x08 */ int mode;
};
CHECK_SIZEOF(Fn8040E310Object, 0xC);

#endif
