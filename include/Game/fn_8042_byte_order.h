#ifndef GAME_FN_8042_BYTE_ORDER_H
#define GAME_FN_8042_BYTE_ORDER_H

#include "Game/fn_8042_name_registry.h"

/* Matching workaround: a macro instead of an inline function, because an inline function would keep
 * the inline functions that use it, such as FixBoneHeader, from being inlined, which changes
 * fn_80410630.o and fn_80411714.o. Revisit if the original's form of the test, or another inline
 * setting for these units, is found.
 *
 * Whether the byte-order flag that a file stores differs from the setting that MotionGetByteOrder
 * returns, so that the loader has to reverse the bytes of the file's values (inferred from the
 * loaders of the bones and of the resource groups). */
#define NEEDS_BYTE_SWAP(byteOrderFlag)                                                             \
    (((byteOrderFlag) && !MotionGetByteOrder()) || (!(byteOrderFlag) && MotionGetByteOrder()))

#endif
