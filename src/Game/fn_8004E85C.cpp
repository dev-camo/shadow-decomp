/* Power-of-two alignment helper (USA (GUPE8P) 0x8004E85C..0x8004E870; original file name
 * unknown). Rounds value up to the next multiple of align (requires align to be a power of two;
 * 32-bit unsigned types are chosen as a convention since add/subi/andc are sign-agnostic). */
#include "Game/fn_8004E85C.h"

extern "C" u32 fn_8004E85C(u32 value, u32 align) {
    return (value + (align - 1)) & ~(align - 1);
}
