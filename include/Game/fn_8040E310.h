#ifndef GAME_FN_8040E310_H
#define GAME_FN_8040E310_H

#include "layout_check.h"

/* Inferred pad binding. Mode 0 is unused, 1 emits a key and 2 contributes a mask. */
struct Fn8040E310Object {
    Fn8040E310Object();
    ~Fn8040E310Object();
    /* Removes the binding, as the constructor, SetKey and SetMask do first with the same three
     * statements. Matching workaround: an inferred inline member (name inferred), of which no copy
     * is known. SetKey and SetMask stay calls in the implementor's functions of the same names (USA
     * (GUPE8P) 0x8040E4A8 and 0x8040E474), which the compiler does with such short functions only
     * when they contain a call that could be expanded as well. Revisit when a release with a
     * copy turns up. */
    void Clear() {
        mask = 0;
        key = 0;
        mode = 0;
    }
    void SetKey(unsigned short value);
    void SetMask(unsigned int value);

    /* 0x00 */ unsigned short key;
    /* 0x04 */ unsigned int mask;
    /* 0x08 */ int mode;
};
CHECK_SIZEOF(Fn8040E310Object, 0xC);

#endif
