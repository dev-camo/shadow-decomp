#ifndef GAME_FN_8042_NAME_REGISTRY_H
#define GAME_FN_8042_NAME_REGISTRY_H

/* The name registry, byte-order and ARAM helpers and the start-up and shut-down wrappers at
 * 0x80420C30-0x804215C4. Their callers include the pack loader in fn_80410630.c and the resource
 * groups in fn_80411714.cpp. The original names and types are unknown; all names and descriptions
 * here are inferred from the code. */

/* A reference-counted table that maps a name to the identifiers registered under it (inferred).
 * Its layout is private to the registry functions declared below (NameRegistryFind to
 * NameRegistryCreate). */
typedef struct NameRegistry NameRegistry;

#ifdef __cplusplus
extern "C" {
#endif

NameRegistry *NameRegistryCreate(void);
void NameRegistryDestroy(NameRegistry *registry);
/* Returns the identifier registered under the name, or 0. */
unsigned int NameRegistryFind(NameRegistry *registry, const char *name);
/* Registers the identifier under the name, or adds a reference to an existing registration; returns
 * the identifier, or 0 when the registry or the name is missing or the entry cannot be allocated. */
unsigned int NameRegistryRegisterWithId(NameRegistry *registry, const char *name, unsigned int id);
/* Registers a new identifier under the name, or adds a reference to the name's first registration;
 * returns the identifier, or 0 when the registry or the name is missing or the entry cannot be
 * allocated. */
unsigned int NameRegistryRegister(NameRegistry *registry, const char *name);
/* Drops one reference to the identifier registered under the name. */
void NameRegistryRelease(NameRegistry *registry, const char *name, unsigned int id);

/* Copy count 16-bit and 32-bit values from source to destination, reversing the bytes of each
 * (source may equal destination). */
void MotionSwapBytes16(void *destination, const void *source, int count);
void MotionSwapBytes32(void *destination, const void *source, int count);
/* Returns the byte-order setting that the pack loader compares with a file's own byte-order
 * flag. */
int MotionGetByteOrder(void);
/* Sets the byte-order setting and returns the previous setting. */
int MotionSetByteOrder(int byteOrder);

/* Start-up (MotionLibStartup: the motion playback state and the ARAM area) and shut-down
 * (MotionLibShutdown: the ARAM area) wrappers, called by the constructor and the destructor of
 * MotionSystem (roles inferred). */
void MotionLibShutdown(void);
void MotionLibStartup(void);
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
