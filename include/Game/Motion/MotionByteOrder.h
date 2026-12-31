#ifndef GAME_MOTION_MOTIONBYTEORDER_H
#define GAME_MOTION_MOTIONBYTEORDER_H

/* The byte order of the files of the motion library (MotionByteOrder.cpp). All names here are
 * inferred. */

extern "C" {

/* The flag that files in our own byte order have. It is 0, unless the first function sets another
 * one, which returns the old value. */
int MotionSetByteOrder(int byteOrderFlag);
int MotionGetByteOrder();

/* Copy count values of 16 or 32 bits and reverse the bytes of each. The source may be the
 * destination. */
void MotionSwapBytes16(void *destination, const void *source, int count);
void MotionSwapBytes32(void *destination, const void *source, int count);
}

/* Whether a file with this flag has the other byte order. This is a macro in the original too: the
 * North American Xbox release, whose compiler expands no function, has the two tests in place in
 * each function that reads a file. */
#define NEEDS_BYTE_SWAP(byteOrderFlag)                                                             \
    (((byteOrderFlag) && !MotionGetByteOrder()) || (!(byteOrderFlag) && MotionGetByteOrder()))

#endif
