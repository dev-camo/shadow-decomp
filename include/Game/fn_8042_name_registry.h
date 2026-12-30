#ifndef GAME_FN_8042_NAME_REGISTRY_H
#define GAME_FN_8042_NAME_REGISTRY_H

/* The byte-order and ARAM helpers at 0x804210E4-0x804215C4. Their callers include the loader of the
 * bones in Bone.cpp and the resource groups in fn_80411714.cpp. The original names and types are
 * unknown; all names and descriptions here are inferred from the code. */

#ifdef __cplusplus
extern "C" {
#endif

/* Copy count 16-bit and 32-bit values from source to destination, reversing the bytes of each
 * (source may equal destination). */
void MotionSwapBytes16(void *destination, const void *source, int count);
void MotionSwapBytes32(void *destination, const void *source, int count);
/* Returns the byte-order setting that the loaders compare with a file's own byte-order flag. */
int MotionGetByteOrder(void);
/* Sets the byte-order setting and returns the previous setting. */
int MotionSetByteOrder(int byteOrder);

/* Release (MotionAramShutdown) and reserve (MotionAramStartup) the 6 MB ARAM area that
 * MotionAramAlloc allocates from, and set up its list of blocks. */
void MotionAramShutdown(void);
void MotionAramStartup(void);

/* Reads size bytes from ARAM into main memory (the 32-byte aligned copy that
 * MotionResourceAcquireInstance makes). */
void MotionAramRead(void *destination, unsigned int aramAddress, int size);
/* Writes size bytes from main memory to ARAM (the block that MotionResourceMoveGroupToAram builds).
 */
void MotionAramWrite(unsigned int aramAddress, const void *source, int size);
/* Releases the ARAM block that starts at an address (called by MotionResourceUnloadGroup). */
void MotionAramFree(unsigned int aramAddress);
/* Allocates an ARAM block of the given size (rounded up to 32 bytes) and returns its address, or
 * 0. */
unsigned int MotionAramAlloc(unsigned int size);

#ifdef __cplusplus
}
#endif

#endif
