#ifndef GAME_RESOURCEONEFILE_H
#define GAME_RESOURCEONEFILE_H

#include <cstring>
#include "Game/Resource.h"
#include "Game/UnkString_8004F888.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "layout_check.h"

class TOneFile;
class UnkTable_8040E61C;
struct PackEntry;
struct RpClump;
struct RtDict;
struct RwTexDictionary;
struct UnkManagerNode_80013BC4;

/* One file of a ResourceOneFile (placeholder names; 0x3C bytes, the loader's array stride). The
 * loader (USA (GUPE8P) 0x80013C30) fills one for each entry of the archive, by the extension of
 * its name; the type values are the loader's. */
struct UnkResourceOneFileRecord {
    enum {
        TYPE_NONE = 0,
        TYPE_BON_BOP = 1, /* boneId */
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
        boneId = 0;
        motionId = 0;
        size = 0;
    }

    /* 0x00 */ char name[0x20];
    /* 0x20 */ void *data; /* the file's loaded data; its type follows from type */
    /* 0x24 */ UnkManagerNode_80013BC4 *node;
    /* 0x28 */ UnkTable_8040E61C *table;
    /* 0x2C */ u32 type;
    /* 0x30 */ unsigned int boneId; /* BoneId in the message of GetBoneId */
    /* 0x34 */ unsigned int motionId;
    /* 0x38 */ u32 size; /* the size of the file's contents */
};
CHECK_SIZEOF(UnkResourceOneFileRecord, 0x3C);

/* What ResourceOneFile passes to the archive read as the callback's user data (fn_80014DAC): the
 * archive while it is read and the state that the callback sets to 2 when the read is done. */
struct UnkArchiveRead_80014DAC {
    /* 0x0 */ TOneFile *file;
    /* 0x4 */ int *state;
};
CHECK_SIZEOF(UnkArchiveRead_80014DAC, 0x8);

class ResourceOneFile : public Resource {
  public:
    ResourceOneFile(const char *name, bool asynchronous);
    virtual ~ResourceOneFile();
    virtual void Read();
    virtual void UnkSlot2();
    virtual int UnkSlot3();
    virtual void *GetData(int index);
    virtual void *GetData(const char *name);
    virtual unsigned int GetBoneId(int index);
    virtual unsigned int GetBoneId(const char *name);
    virtual unsigned int GetMotionId(int index);
    virtual unsigned int GetMotionId(const char *name);
    virtual void *GetCameraMotion(int index);
    virtual void *GetCameraMotion(const char *name);
    virtual int UnkSlot12(const char *name);
    virtual u32 UnkSlot13(int index);
    virtual u32 UnkSlot14(const char *name);

    /* Fill the records from the archive and release them (names inferred). */
    bool LoadFiles(TOneFile *file);
    bool UnloadFiles();

    /* 0x04 */ int field_0x4;
    /* 0x08 */ std::string field_0x8;
    /* The records and their count. The constructor sets neither. LoadFiles sets neither when the
     * file is not loaded, and stores the count but not the pointer when the archive has no
     * entries. UnloadFiles frees the records and nulls the pointer but leaves the count. The name
     * lookups and UnloadFiles read the records whenever the count is positive, so they are only
     * safe after a load that allocated them and before an unload. */
    /* 0x14 */ UnkResourceOneFileRecord *field_0x14;
    /* 0x18 */ int field_0x18;
    /* 0x1C */ UnkBitFlags_80014E04 field_0x1C;
    /* 0x20 */ UnkArchiveRead_80014DAC field_0x20;
};
CHECK_SIZEOF(ResourceOneFile, 0x28);

extern "C" {
/* The archive read callback of ResourceOneFile: user is its UnkArchiveRead_80014DAC, whose
 * state the function sets to 2; nothing when user is null (behaviour from its body). */
void fn_80014DAC(void *user);
/* The release callbacks that ResourceOneFile passes for its bones and motions: both free data
 * (FreeMemory). */
void fn_80014DC4(void *data);
void fn_80014DE4(void *data);
}

#endif
