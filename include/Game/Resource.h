#ifndef GAME_RESOURCE_H
#define GAME_RESOURCE_H

#include <dolphin/types.h>
#include "layout_check.h"

struct KeyFrameMotion;

/* Class names come from RTTI. Resource's vtable (0x8051C66C in USA, GUPE8P) has the destructor
 * (0x80012890) and 14 null entries for pure virtual functions; ResourceOneFile and
 * ResourceOneFileReq override them all. The North American Xbox release names Read (0x4F100 and
 * 0x2A0660) and GetCameraMotion (0x4E670 and 0x4E6D0) in the messages of their checks. GetData,
 * GetBoneId and GetMotionId are inferred from GetCameraMotion and from the messages that they print
 * when they have no result: "Can't Find Data", "Can't Find BoneId" and "Can't Find MotionId"
 * (0x4E3B0, 0x4E4D0 and 0x4E5A0). The other functions' names are inferred from the bodies. The
 * behaviour comments come from ResourceOneFile's bodies (USA addresses; ResourceOneFileReq's are in
 * its vtable at 0x8051FA3C).
 *
 * The lookups are unchecked. By index they count from 2 (index 2 is the resource's first file), and
 * with records loaded the index must be at least 2 and below 2 plus their number. By name they
 * compare with strcmp, so name and the stored names must be valid terminated strings;
 * ResourceOneFile searches from the last record back. Its GetBoneId and GetMotionId by name return
 * the matched record's id without the type test that the ones by index make. */
class Resource {
  public:
    /* How far a resource has been loaded (names inferred). It is an enumeration: the PS2 release
     * (SLUS-21261) keeps it in one byte (GetLoadState is at 0x2A2EA0 there). */
    enum LoadState {
        LOAD_NOT_STARTED,
        LOAD_READING,  /* the archive is being read */
        LOAD_READ,     /* the archive is in memory, and its files have to be loaded from it */
        LOAD_FINISHED, /* also when there was no archive to load */
        LOAD_FAILED    /* the read could not be started */
    };

    /* Inline: ResourceOneFile's destructor expands it (USA 0x80014C24). */
    virtual ~Resource() {}
    /* Advances loading (0x800149F4). */
    virtual void Read() = 0;
    /* Releases the loaded files (0x800149D4). */
    virtual void Release() = 0;
    /* Returns the loading state (0x800149CC). LOAD_FINISHED does not mean that the load succeeded:
     * the synchronous one sets it also when the file object could not be allocated, and it ignores
     * the loader's result. */
    virtual LoadState GetLoadState() = 0;
    /* Returns the data of the file with that index, or null (0x80014980). */
    virtual void *GetData(int index) = 0;
    /* Returns the data of the file with that name, or null (0x800148E0; EffectObjectPJS calls
     * it). */
    virtual void *GetData(const char *name) = 0;
    /* Return the bone id that the loader got for a .BON or .BOP file (PackLoadEntry,
     * PackLoadFile), by index (0x8001483C) or by name (0x800147C4), or 0. */
    virtual unsigned int GetBoneId(int index) = 0;
    virtual unsigned int GetBoneId(const char *name) = 0;
    /* Return the id that the loader got for a .MTN or .MTP file (MotionResourceLoadItem,
     * MotionResourceLoadGroup), by index (0x80014790) or by name (0x80014718), or 0. */
    virtual unsigned int GetMotionId(int index) = 0;
    virtual unsigned int GetMotionId(const char *name) = 0;
    /* Return the camera motion of a .SNB file (GetKeyFrameMotion), by index (0x800146C8) or by name
     * (0x80014640), or null. ResourceOneFileReq's return null. */
    virtual KeyFrameMotion *GetCameraMotion(int index) = 0;
    virtual KeyFrameMotion *GetCameraMotion(const char *name) = 0;
    /* Returns the index of the file with that name, or -1 (0x80014870). */
    virtual int GetIndex(const char *name) = 0;
    /* Return the size of a file's data, by index (0x8001461C) or by name (0x800145A4), or 0. */
    virtual u32 GetDataSize(int index) = 0;
    virtual u32 GetDataSize(const char *name) = 0;
};
CHECK_SIZEOF(Resource, 0x4);

#endif
