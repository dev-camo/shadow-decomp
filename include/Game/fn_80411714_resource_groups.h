#ifndef GAME_FN_80411714_RESOURCE_GROUPS_H
#define GAME_FN_80411714_RESOURCE_GROUPS_H

#include "layout_check.h"

/* Groups of numbered resources (the unit at 0x80411714; every name here is inferred from the code).
 * A group is loaded from a file image or registered from a single block of data, covers a range
 * of consecutive 16-bit ids and is linked into a list of the loaded groups. An id is zero when it
 * names nothing. */

/* A record in the chain that an item holds; the chain ends with a record whose size is 0xFFFF. The
 * size is the distance to the next record. The flags are the record's event id as
 * MotionResourceNextEvent hands it back, kind bits 0x8000 and 0x4000 included (inferred).
 * MotionResourceRelocateGroup reverses the bytes of the chain of a group written in the opposite
 * byte order. */
typedef struct ResourceRecord {
    /* 0x00 */ unsigned short flags;
    /* 0x02 */ unsigned short size;
} ResourceRecord;
CHECK_SIZEOF(ResourceRecord, 0x4);

/* The header of a block of an item's data. Elements follow it (16-bit elements when flag 1 of the
 * data is set, otherwise 32-bit), and the size is the distance to the next block. */
typedef struct ResourceBlock {
    /* 0x00 */ int size;
    /* 0x04 */ unsigned short count;      /* number of entries; curve keys in MotionKeyCursorInit */
    /* 0x06 */ signed char trailingBytes; /* unused trailing bytes (MotionKeyCursorRewind) */
    /* 0x07 */ signed char hasNext;
} ResourceBlock;
CHECK_SIZEOF(ResourceBlock, 0x8);

/* The data of an item: a header followed by a chain of blocks (version 3 and later). */
typedef struct ResourceData {
    /* 0x00 */ unsigned char version;
    /* 0x01 */ unsigned char byteOrderFlag;
    /* 0x04 */ unsigned int entryId;
    /* 0x08 */ unsigned int size; /* in bytes, header included */
    /* 0x0C */ unsigned char unknown0C;
    /* 0x0D */ unsigned char flags;
    /* 0x0E */ unsigned char unknown0E[2];
    /* 0x10 */ unsigned short unknown10;
    /* 0x12 */ unsigned short unknown12;
    /* 0x14 */ char name[32];
    /* 0x34 */ ResourceBlock firstBlock;
} ResourceData;
CHECK_SIZEOF(ResourceData, 0x3C);

/* The entry of an id: the name, the data and a chain of records. */
typedef struct ResourceItem {
    /* 0x00 */ char *name;
    /* 0x04 */ ResourceData *data;
    /* 0x08 */ ResourceRecord *records;
} ResourceItem;
CHECK_SIZEOF(ResourceItem, 0xC);

/* A copy in main memory of an item whose data lies in ARAM; the copy is shared by reference
 * count. */
typedef struct ResourceInstance {
    /* 0x00 */ unsigned short id;
    /* 0x02 */ short referenceCount;
    /* 0x04 */ ResourceItem item;
    /* 0x10 */ struct ResourceInstance *next;
    /* 0x14 */ unsigned char unknown14[0xC];
} ResourceInstance;
CHECK_SIZEOF(ResourceInstance, 0x20);

/* Where the three parts of an item lie in ARAM. */
typedef struct ResourceSource {
    /* 0x00 */ unsigned int nameAddress;
    /* 0x04 */ int nameSize;
    /* 0x08 */ unsigned int dataAddress;
    /* 0x0C */ int dataSize;
    /* 0x10 */ unsigned int recordsAddress;
    /* 0x14 */ int recordsSize;
} ResourceSource;
CHECK_SIZEOF(ResourceSource, 0x18);

/* Common header of loaded groups. A single-item allocation puts its ResourceItem at 0x14.
 * A group whose data is in ARAM has the ARAM address and instance list there instead. */
typedef struct ResourceGroup {
    /* 0x00 */ unsigned short firstId;
    /* 0x02 */ unsigned short count;
    /* 0x04 */ unsigned char ownsGroup;
    /* 0x05 */ unsigned char byteOrderFlag;
    /* 0x06 */ unsigned char hasInstances;
    /* 0x07 */ unsigned char unknown07;
    /* 0x08 */ void (*release)(void *);
    /* 0x0C */ struct ResourceGroup *next;
    /* 0x10 */ ResourceItem *items;
} ResourceGroup;
CHECK_SIZEOF(ResourceGroup, 0x14);

#ifdef __cplusplus
extern "C" {
#endif

struct MotionRange;

void MotionResourceReleaseAllInstances(void);
unsigned int MotionResourceGetEntryId(unsigned short id);
ResourceBlock *MotionResourceNextBlock(unsigned short id);
int MotionResourceGetRange(struct MotionRange *range, unsigned short id);
unsigned short MotionResourceFindIdByName(const char *name);
const char *MotionResourceGetName(unsigned short id);
ResourceData *MotionResourceGetData(unsigned short id);
void MotionResourceUnloadGroup(unsigned short id);
/* Register a .MTP image with 32-bit offsets, including on hosts with wider pointers. */
unsigned short MotionResourceLoadGroup(void *image, void (*release)(void *), int assignId);
unsigned short MotionResourceLoadItem(void *data, const char *path, void (*release)(void *),
                                      int assignId);
/* In-place relocation requires slots large enough for native pointers. */
void MotionResourceRelocateGroup(ResourceGroup *group);
unsigned short MotionResourceRegisterGroup(ResourceGroup *group);
void MotionResourceReleaseInstance(unsigned short id);
void MotionResourceAcquireInstance(unsigned short id);
ResourceGroup *MotionResourceMoveGroupToAram(ResourceGroup *group);
int MotionResourceValidateData(ResourceData *data);

/* The enumerator returns an event ID and a pointer into the encoded event record. The query
 * copies the payload for a requested ID into destination (behaviour inferred). */
int MotionResourceNextEvent(unsigned short motionId, unsigned short *eventId,
                            const struct MotionRange *range, void **payload, int stopped);
int MotionResourceFindEvent(unsigned short motionId, unsigned short eventId,
                            const struct MotionRange *range, void *destination, int stopped);

#ifdef __cplusplus
}
#endif

#endif
