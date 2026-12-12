#ifndef GAME_RESOURCEONEFILE_H
#define GAME_RESOURCEONEFILE_H

#include <cstring>
#include "Game/UnkString_8004F888.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "layout_check.h"

class UnkFile_8004CFB0;
class UnkTable_8040E61C;
struct PackEntry;
struct RpClump;
struct RtDict;
struct RwTexDictionary;
struct UnkManagerNode_80013BC4;

/* Class names come from RTTI. Resource's vtable (0x8051C66C in USA, GUPE8P) has the destructor
 * (0x80012890) and 14 null entries for pure virtual functions; ResourceOneFile and
 * ResourceOneFileReq override them all. The slot names are placeholders. The behaviour comments
 * come from ResourceOneFile's bodies (USA addresses; ResourceOneFileReq's are in its vtable at
 * 0x8051FA3C).
 *
 * The lookups are unchecked. By index they count from 2 (index 2 is the resource's first file),
 * and with records loaded the index must be at least 2 and below 2 plus their number. By name they
 * compare with strcmp, so name and the stored names must be valid terminated strings;
 * ResourceOneFile searches from the last record back. Its name lookups of slots 7 and 9 return
 * the matched record's id without the type test that slots 6 and 8 make. */
class Resource {
  public:
    /* Inline: ResourceOneFile's destructor expands it (USA 0x80014C24). */
    virtual ~Resource() {}
    /* Advances loading (0x800149F4). */
    virtual void UnkSlot1() = 0;
    /* Releases the loaded files (0x800149D4). */
    virtual void UnkSlot2() = 0;
    /* Returns the loading state, field_0x4 (0x800149CC). 3 means loading has finished, not that
     * it succeeded: the synchronous load sets it when the file object could not be allocated
     * and ignores the loader's result. */
    virtual int UnkSlot3() = 0;
    /* Returns the data of the file with that index, or null (0x80014980). */
    virtual void *UnkSlot4(int index) = 0;
    /* Returns the data of the file with that name, or null (0x800148E0; EffectObjectPJS calls
     * it). */
    virtual void *UnkSlot5(const char *name) = 0;
    /* Return the pack id that the loader got for a .BON or .BOP file (fn_804109C4,
     * fn_804108F0), by index (0x8001483C) or by name (0x800147C4), or 0. */
    virtual unsigned int UnkSlot6(int index) = 0;
    virtual unsigned int UnkSlot7(const char *name) = 0;
    /* Return the id that the loader got for a .MTN or .MTP file (fn_80412BFC, fn_80412B74), by
     * index (0x80014790) or by name (0x80014718), or 0. */
    virtual unsigned int UnkSlot8(int index) = 0;
    virtual unsigned int UnkSlot9(const char *name) = 0;
    /* Return the "NSMC" chunk data of a file (fn_80011CE8 with kind 2), by index (0x800146C8)
     * or by name (0x80014640), or null. */
    virtual void *UnkSlot10(int index) = 0;
    virtual void *UnkSlot11(const char *name) = 0;
    /* Returns the index of the file with that name, or -1 (0x80014870). */
    virtual int UnkSlot12(const char *name) = 0;
    /* Return the size of a file, by index (0x8001461C) or by name (0x800145A4), or 0. */
    virtual u32 UnkSlot13(int index) = 0;
    virtual u32 UnkSlot14(const char *name) = 0;
};
CHECK_SIZEOF(Resource, 0x4);

/* One file of a ResourceOneFile (placeholder names; 0x3C bytes, the loader's array stride). The
 * loader (USA (GUPE8P) 0x80013C30) fills one for each entry of the archive, by the extension of
 * its name; the type values are the loader's. */
struct UnkResourceOneFileRecord {
    enum {
        TYPE_NONE = 0,
        TYPE_BON_BOP = 1, /* a pack: packId */
        TYPE_MTN_MTP = 2, /* motionId */
        TYPE_DFF = 3,     /* data is an RpClump */
        TYPE_TXD = 4,     /* data is an RwTexDictionary */
        TYPE_UVA = 5,     /* data is an RtDict of UV animations */
        TYPE_PTB_CCL = 6, /* data and table */
        TYPE_SNB = 7,
        TYPE_ADB = 8, /* data and node */
        TYPE_EFD = 9
    };

    /* Makes the name empty (only its first byte is written) and clears every word (a weak copy
     * at 0x80014550, after the loader that first uses it). */
    UnkResourceOneFileRecord() {
        strcpy(name, "");
        data = NULL;
        node = NULL;
        table = NULL;
        type = TYPE_NONE;
        packId = 0;
        motionId = 0;
        size = 0;
    }

    /* 0x00 */ char name[0x20];
    /* 0x20 */ void *data; /* the file's loaded data; its type follows from type */
    /* 0x24 */ UnkManagerNode_80013BC4 *node;
    /* 0x28 */ UnkTable_8040E61C *table;
    /* 0x2C */ u32 type;
    /* 0x30 */ unsigned int packId;
    /* 0x34 */ unsigned int motionId;
    /* 0x38 */ u32 size; /* the entry's word at 0x2C */
};
CHECK_SIZEOF(UnkResourceOneFileRecord, 0x3C);

class ResourceOneFile : public Resource {
  public:
    ResourceOneFile(const char *name, bool asynchronous);
    virtual ~ResourceOneFile();
    virtual void UnkSlot1();
    virtual void UnkSlot2();
    virtual int UnkSlot3();
    virtual void *UnkSlot4(int index);
    virtual void *UnkSlot5(const char *name);
    virtual unsigned int UnkSlot6(int index);
    virtual unsigned int UnkSlot7(const char *name);
    virtual unsigned int UnkSlot8(int index);
    virtual unsigned int UnkSlot9(const char *name);
    virtual void *UnkSlot10(int index);
    virtual void *UnkSlot11(const char *name);
    virtual int UnkSlot12(const char *name);
    virtual u32 UnkSlot13(int index);
    virtual u32 UnkSlot14(const char *name);

    /* Fill the records from the archive and release them (names inferred). */
    bool LoadFiles(UnkFile_8004CFB0 *file);
    bool UnloadFiles();

    /* 0x04 */ int field_0x4;
    /* 0x08 */ UnkString_8004F888 field_0x8;
    /* The records and their count. The constructor sets neither. LoadFiles sets neither when the
     * file is not loaded, and stores the count but not the pointer when the archive has no
     * entries. UnloadFiles frees the records and nulls the pointer but leaves the count. The name
     * lookups and UnloadFiles read the records whenever the count is positive, so they are only
     * safe after a load that allocated them and before an unload. */
    /* 0x14 */ UnkResourceOneFileRecord *field_0x14;
    /* 0x18 */ int field_0x18;
    /* 0x1C */ UnkBitFlags_80014E04 field_0x1C;
    /* 0x20 */ UnkFile_8004CFB0 *field_0x20; /* the archive while it is read */
    /* 0x24 */ int *field_0x24;              /* &field_0x4, for fn_80014DAC */
};
CHECK_SIZEOF(ResourceOneFile, 0x28);

struct UnkResourceRequest_8006B384;

/* The list of requests that ResourceOneFileReq's constructor goes through (placeholder name): the
 * word at 0x4 is the number of requests (fn_8006B394) and the word at 0x8 points to the requests,
 * 0x2C bytes each (fn_8006B384). lbl_80575EE4 is one; fn_8006B5A0 empties it (behaviour inferred
 * from these bodies). */
class UnkResourceRequestList_80575EE4 {
  public:
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ u32 field_0x4;
    /* 0x8 */ UnkResourceRequest_8006B384 *field_0x8;

  private:
    /* Reconstruction safeguards: the view is only borrowed through lbl_80575EE4 and
     * ResourceOneFileReq's member, the native constructor and destructor are not recovered and the
     * native copy contract is unknown, so copying and assignment are declared private and left
     * undefined. */
    UnkResourceRequestList_80575EE4(const UnkResourceRequestList_80575EE4 &);
    UnkResourceRequestList_80575EE4 &operator=(const UnkResourceRequestList_80575EE4 &);
};
CHECK_SIZEOF(UnkResourceRequestList_80575EE4, 0xC);

/* ResourceOneFileReq (class name from RTTI, with Resource as its only base): a one-file resource
 * built with a request list. The constructor (0x8006B2A4) stores the name in its string at 0x8,
 * clears the words at 0x4, 0x14 and 0x18 and adds each request of requests to its own list at 0x1C
 * (behaviour inferred from its body). It only borrows requests and keeps no pointer to it; the
 * object owns its list at 0x1C, which the destructor (0x8006B1D8) destroys (fn_8006B254) before
 * the string at 0x8. */
class ResourceOneFileReq : public Resource {
  public:
    ResourceOneFileReq(const char *name, UnkResourceRequestList_80575EE4 *requests);
    virtual ~ResourceOneFileReq();
    virtual void UnkSlot1();
    virtual void UnkSlot2();
    virtual int UnkSlot3();
    virtual void *UnkSlot4(int index);
    virtual void *UnkSlot5(const char *name);
    virtual unsigned int UnkSlot6(int index);
    virtual unsigned int UnkSlot7(const char *name);
    virtual unsigned int UnkSlot8(int index);
    virtual unsigned int UnkSlot9(const char *name);
    virtual void *UnkSlot10(int index);
    virtual void *UnkSlot11(const char *name);
    virtual int UnkSlot12(const char *name);
    virtual u32 UnkSlot13(int index);
    virtual u32 UnkSlot14(const char *name);

    /* 0x04 */ int field_0x4;
    /* 0x08 */ UnkString_8004F888 field_0x8;
    /* 0x14 */ int field_0x14;
    /* 0x18 */ int field_0x18;
    /* 0x1C */ UnkResourceRequestList_80575EE4 field_0x1C;

  private:
    /* Reconstruction safeguards: the native copy contract is unknown, so copying and assignment
     * are declared private and left undefined. */
    ResourceOneFileReq(const ResourceOneFileReq &);
    ResourceOneFileReq &operator=(const ResourceOneFileReq &);
};
CHECK_SIZEOF(ResourceOneFileReq, 0x28);

extern UnkResourceRequestList_80575EE4 lbl_80575EE4;

extern "C" {
/* The archive read callback of ResourceOneFile: user points to its field_0x20, and the function
 * stores 2 in the state that the next word points to; nothing when user is null (behaviour from
 * its body). */
void fn_80014DAC(void *user);
/* The release callbacks that ResourceOneFile passes for its packs and motions: both free data
 * (fn_80049B34). */
void fn_80014DC4(void *data);
void fn_80014DE4(void *data);
/* Empties lbl_80575EE4: reserves room for 0x200 requests (fn_8006BE70, which aborts with a
 * reserve length error when that is too many), then goes through the requests and sets the count
 * to 0 (fn_8006B5D8) (behaviour from the bodies). */
void fn_8006B5A0(void);
}

#endif
