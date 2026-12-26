/* Byte reversal in the library at 0x80410630-0x8042166C (file and function names inferred). The
 * pack and resource loaders reverse fields in place, so each iteration reads both halves before
 * writing either one. */
#include "Game/fn_8042_name_registry.h"
#include <string.h>

void MotionSwapBytes16(void *destination, const void *source, int count) {
    unsigned char *out = destination;
    const unsigned char *in = source;
    /* Matching workaround: a byte array or advancing both cursors after the stores changes
     * the registers in four instructions here and eight in the inlined copies. Revisit when
     * the original byte-swap helper is found. */
    int bytes[2];

    if (source == 0 || destination == 0) {
        return;
    }

    for (; count > 0; count--) {
        bytes[0] = in[0];
        bytes[1] = in[1];
        in += 2;
        out[0] = bytes[1];
        out[1] = bytes[0];
        out += 2;
    }
}

/* Reverse the bytes within each half, then exchange the halves. The original uses aligned
 * halfword loads and stores even for fields of other types. Use memcpy in portable builds to
 * avoid accessing those fields through an incompatible pointer. */
void MotionSwapBytes32(void *destination, const void *source, int count) {
    unsigned char *out = destination;
    const unsigned char *in = source;
#ifdef SHADOW_MATCHING
    unsigned short halves[2];
#else
    unsigned char halves[2][2];
#endif

    if (source == 0 || destination == 0) {
        return;
    }

    for (; count > 0; count--) {
#ifdef SHADOW_MATCHING
        halves[0] = ((const unsigned short *)in)[0];
        halves[1] = ((const unsigned short *)in)[1];
#else
        memcpy(halves, in, 4);
#endif
        MotionSwapBytes16(&halves[0], &halves[0], 1);
        MotionSwapBytes16(&halves[1], &halves[1], 1);
#ifdef SHADOW_MATCHING
        ((unsigned short *)out)[0] = halves[1];
        ((unsigned short *)out)[1] = halves[0];
#else
        memcpy(out, &halves[1], 2);
        memcpy(out + 2, &halves[0], 2);
#endif
        in += 4;
        out += 4;
    }
}
