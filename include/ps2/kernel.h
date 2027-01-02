#ifndef PS2_KERNEL_H
#define PS2_KERNEL_H

/* Functions of the PS2's kernel library that the game calls. Their names are from an unstripped PS2
 * binary of Sonic Heroes, which has the same library. */

#ifdef __cplusplus
extern "C" {
#endif

/* Lets the calling thread wait (signature inferred: the callers pass small constants and ignore the
 * result). */
int DelayThread(unsigned int microseconds);

#ifdef __cplusplus
}
#endif

#endif
