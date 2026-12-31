#ifndef GAME_PERIPHERAL_PAD2KEYBOARDBINDING_H
#define GAME_PERIPHERAL_PAD2KEYBOARDBINDING_H

#include "layout_check.h"

/* Pad-to-keyboard button binding used by Sonicteam::System::Peripheral::Pad2Keyboard::Implementor
 * (struct, file, method and member names inferred; the struct has no RTTI record). Mode 0 is
 * unused, 1 emits key and 2 contributes mask. */
struct Pad2KeyboardBinding {
    Pad2KeyboardBinding();
    ~Pad2KeyboardBinding();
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
CHECK_SIZEOF(Pad2KeyboardBinding, 0xC);

#endif
