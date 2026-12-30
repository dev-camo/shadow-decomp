/* The byte order of the files of the motion library (the original file name is unknown; the names
 * are inferred). */
#include <cstring>

#include "Game/MotionByteOrder.h"

static int s_byteOrderFlag;

int MotionSetByteOrder(int byteOrderFlag) {
    int previous = s_byteOrderFlag;

    s_byteOrderFlag = byteOrderFlag;
    return previous;
}

int MotionGetByteOrder() {
    return s_byteOrderFlag;
}

/* In both functions one pointer first reads the pair of the source and then writes that of the
 * destination, as in the North American Xbox release (0x378DA0 and 0x378E20). That is what the
 * const_cast is for. */
void MotionSwapBytes16(void *destination, const void *source, int count) {
    char *in = static_cast<char *>(const_cast<void *>(source));
    char *out = static_cast<char *>(destination);
    int index = 0;

    if (source == 0 || destination == 0) {
        return;
    }

    for (; index < count; index++) {
        unsigned char *pair = reinterpret_cast<unsigned char *>(in);
        unsigned char copy[2];

        copy[0] = pair[0];
        copy[1] = pair[1];
        pair = reinterpret_cast<unsigned char *>(out);
        pair[0] = copy[1];
        pair[1] = copy[0];
        in += sizeof(copy);
        out += sizeof(copy);
    }
}

void MotionSwapBytes32(void *destination, const void *source, int count) {
    char *in = static_cast<char *>(const_cast<void *>(source));
    char *out = static_cast<char *>(destination);
    int index = 0;

    if (source == 0 || destination == 0) {
        return;
    }

    for (; index < count; index++) {
        unsigned short copy[2];

        //! @bug The original reads and writes the halves of values of other types, among them
        //! floats, which C++ does not define. Other builds copy them.
#ifdef SHADOW_MATCHING
        unsigned short *pair = reinterpret_cast<unsigned short *>(in);

        copy[0] = pair[0];
        copy[1] = pair[1];
#else
        std::memcpy(copy, in, sizeof(copy));
#endif
        MotionSwapBytes16(&copy[0], &copy[0], 1);
        MotionSwapBytes16(&copy[1], &copy[1], 1);
#ifdef SHADOW_MATCHING
        pair = reinterpret_cast<unsigned short *>(out);
        pair[0] = copy[1];
        pair[1] = copy[0];
#else
        std::memcpy(out, &copy[1], sizeof(copy[1]));
        std::memcpy(out + sizeof(copy[1]), &copy[0], sizeof(copy[0]));
#endif
        in += sizeof(copy);
        out += sizeof(copy);
    }
}
