#ifndef GAME_MOTION_MOTIONARAM_H
#define GAME_MOTION_MOTIONARAM_H

/* The part of ARAM that the motion library reserves for the packs of motions, 6 MB, and the
 * transfers (MotionAram.cpp). The Xbox release does not have these functions. All names here are
 * inferred. */

extern "C" {

void MotionAramStartup();
void MotionAramShutdown();

/* Returns the address of a free block of at least size bytes, a multiple of 32, or 0. */
unsigned int MotionAramAlloc(unsigned int size);
void MotionAramFree(unsigned int address);

/* Both wait for the end of the transfer. The addresses and the size are multiples of 32. */
void MotionAramWrite(unsigned int address, const void *source, int size);
void MotionAramRead(void *destination, unsigned int address, int size);
}

#endif
