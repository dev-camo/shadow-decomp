#ifndef GAME_MOTION_MOTIONPACK_H
#define GAME_MOTION_MOTIONPACK_H

#include "Game/Motion/MotionCurve.h"
#include "Game/Motion/MotionRange.h"
#include "layout_check.h"

/* The packs of motions (MotionPack.cpp). A .MTP file is a pack, a .MTN file a single motion, for
 * which the loader makes a pack. The motions of a pack have consecutive ids, and 0 stands for no
 * motion. All names here are inferred. */

/* The kind of an event is in its id. Its frames follow the header. All other events have none. */
enum MotionEventKind {
    MOTION_EVENT_KIND_FRAME = 0x4000, /* one frame */
    MOTION_EVENT_KIND_WINDOW = 0x8000 /* the first and the last frame; -1 is that of the motion */
};

/* An event of a motion. Its data follow the frames. The next event lies size bytes behind this one;
 * the size 0xFFFF ends the list. */
struct MotionEventRecord {
    /* 0x00 */ unsigned short id; /* MotionEventId */
    /* 0x02 */ unsigned short size;
};
CHECK_SIZEOF(MotionEventRecord, 0x4);

/* A motion, the contents of a .MTN file: this header and the curves, in the order of the nodes of
 * the bones. */
struct MotionData {
    /* 0x00 */ unsigned char version; /* 3 is the lowest that the loader takes */
    /* 0x01 */ unsigned char byteOrderFlag;
    /* 0x04 */ unsigned int boneId; /* set by MotionRegisterPack */
    /* 0x08 */ unsigned int size;   /* with the header, in bytes */
    /* 0x0C */ unsigned char field_0x0C;
    /* 0x0D */ unsigned char flags; /* bits 0x1, 0x2 and 0x4 have to be set for a .MTN file */
    /* 0x0E */ unsigned char field_0x0E[2];
    /* 0x10 */ unsigned short startFrame;
    /* 0x12 */ unsigned short endFrame;
    /* 0x14 */ char boneName[32]; /* of the bones that the motion was made for */
    /* 0x34 */ MotionCurve firstCurve;
};
CHECK_SIZEOF(MotionData, 0x3C);

/* The parts of a motion in main memory. The file has their offsets from its start. */
struct MotionPackEntry {
    /* 0x00 */ char *name;
    /* 0x04 */ MotionData *data;
    /* 0x08 */ MotionEventRecord *events; /* null for a motion without events */
};
CHECK_SIZEOF(MotionPackEntry, 0xC);

/* A copy in main memory of a motion that lies in ARAM. Its users share it. */
struct MotionCopy {
    /* 0x00 */ unsigned short id;
    /* 0x02 */ short referenceCount;
    /* 0x04 */ MotionPackEntry entry;
    /* 0x10 */ MotionCopy *next;
    /* 0x14 */ unsigned char field_0x14[0xC];
};
CHECK_SIZEOF(MotionCopy, 0x20);

/* The parts of a motion in ARAM. */
struct MotionAramEntry {
    /* 0x00 */ unsigned int nameAddress;
    /* 0x04 */ int nameSize;
    /* 0x08 */ unsigned int dataAddress;
    /* 0x0C */ int dataSize;
    /* 0x10 */ unsigned int eventsAddress; /* 0 for a motion without events */
    /* 0x14 */ int eventsSize;
};
CHECK_SIZEOF(MotionAramEntry, 0x18);

/* The header of a .MTP file. The loaded packs form a list. */
struct MotionPack {
    /* 0x00 */ unsigned short firstId;
    /* 0x02 */ unsigned short count;
    /* 0x04 */ unsigned char ownsHeader; /* made for a .MTN file, release gets only the data */
    /* 0x05 */ unsigned char byteOrderFlag;
    /* 0x06 */ unsigned char inAram; /* this is the header of a MotionAramPack */
    /* 0x07 */ unsigned char field_0x07;
    /* 0x08 */ void (*release)(void *);
    /* 0x0C */ MotionPack *next;
    /* 0x10 */ MotionPackEntry *entries;
};
CHECK_SIZEOF(MotionPack, 0x14);

/* What is left in main memory of a pack in ARAM. One MotionAramEntry for each motion follows. */
struct MotionAramPack {
    /* 0x00 */ MotionPack header;
    /* 0x14 */ unsigned int address;
    /* 0x18 */ MotionCopy *copies;
};
CHECK_SIZEOF(MotionAramPack, 0x1C);

extern "C" {

/* Takes the contents of a .MTN file; its motion gets the name of the file without folder and
 * extension. Returns the id of the motion, or 0. The release function gets the contents as soon as
 * the library does not need them: after the move to ARAM, or when the file is not accepted. */
unsigned short MotionLoadData(void *data, const char *path, void (*release)(void *), int assignId);
/* Takes the contents of a .MTP file. Returns the id of the first motion, or 0. With assignId the
 * motions get free ids in place of those in the file. */
unsigned short MotionLoadPack(void *file, void (*release)(void *), int assignId);
void MotionUnload(unsigned short id);

/* Copies a motion from ARAM to main memory, unless there is a copy; each call wants a call of the
 * second function. */
void MotionAcquireCopy(unsigned short id);
void MotionReleaseCopy(unsigned short id);
void MotionReleaseAllCopies();

/* The name stands in a buffer that the next call overwrites. The function does not give back the
 * copy of a motion in ARAM. */
const char *MotionGetName(unsigned short id);
unsigned short MotionFindIdByName(const char *name);
/* Sets the first, the last and the current frame, not the speed. Returns whether there is such a
 * motion. */
int MotionGetRange(MotionRange *range, unsigned short id);
unsigned int MotionGetBoneId(unsigned short id);
/* Returns the first curve of a motion, or with 0 the one behind the last that it returned. */
MotionCurve *MotionNextCurve(unsigned short id);

/* Look for the next event of a motion that happens in the range: the first function for one with
 * the given id, whose data it copies, the second for any. With the id 0 for the motion they go on
 * behind the last event that they found. stopped says that a frame event at the current frame
 * counts although the motion does not move. */
int MotionFindEvent(unsigned short motionId, unsigned short eventId, const MotionRange *range,
                    void *data, int stopped);
int MotionNextEvent(unsigned short motionId, unsigned short *eventId, const MotionRange *range,
                    void **data, int stopped);
/* The event that one of the two functions found last, or 0. */
MotionEventRecord *MotionGetLastEvent();
/* The same for the frames of the events, whatever the current frame is: they set the first and the
 * last frame of the range for a window, and its current frame for a single one. */
int MotionFindEventFrames(unsigned short motionId, unsigned short eventId, MotionRange *range);
int MotionNextEventFrames(unsigned short motionId, unsigned short *eventId, MotionRange *range);
}

#endif
