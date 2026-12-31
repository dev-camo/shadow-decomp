#ifndef GAME_RESOURCE_RESOURCEONEFILE_H
#define GAME_RESOURCE_RESOURCEONEFILE_H

#include <cstring>
#include <string>
#include "Game/Resource/Resource.h"
#include "Game/System/BitSet.h"
#include "layout_check.h"

class TOneFile;
class RelocatableFile;
struct TextureChangeNode;

/* ResourceOneFile (class name from RTTI, with Resource as its only base): all files of one .one
 * archive. The names of its records, its own functions and its members are inferred. */
class ResourceOneFile : public Resource {
  public:
    /* One file of the archive (0x3C bytes). LoadFiles fills one for each entry, by the extension
     * of its name. */
    struct Record {
        enum {
            TYPE_NONE = 0,
            TYPE_BON_BOP = 1, /* boneId */
            TYPE_MTN_MTP = 2, /* motionId */
            TYPE_DFF = 3,     /* data is an RpClump */
            TYPE_TXD = 4,     /* data is an RwTexDictionary */
            TYPE_UVA = 5,     /* data is an RtDict of UV animations */
            TYPE_PTB_CCL = 6, /* data and relocatableFile */
            TYPE_SNB = 7,
            TYPE_ADB = 8, /* data and node */
            TYPE_EFD = 9
        };

        /* Makes the name empty (only its first byte is written) and clears every word (a weak
         * copy at USA (GUPE8P) 0x80014550, after LoadFiles, which uses it). */
        Record() {
            strcpy(name, "");
            data = NULL;
            node = NULL;
            relocatableFile = NULL;
            type = TYPE_NONE;
            boneId = 0;
            motionId = 0;
            size = 0;
        }

        /* 0x00 */ char name[0x20];
        /* 0x20 */ void *data; /* the file's loaded data; its type follows from type */
        /* 0x24 */ TextureChangeNode *node;
        /* 0x28 */ RelocatableFile *relocatableFile;
        /* 0x2C */ u32 type;
        /* 0x30 */ unsigned int boneId; /* BoneId in the message of GetBoneId */
        /* 0x34 */ unsigned int motionId;
        /* 0x38 */ u32 size; /* the size of the file's contents */
    };

    /* What Read passes to the callback of an asynchronous read. */
    struct ReadParam {
        /* 0x0 */ TOneFile *file; /* the archive while it is read */
        /* 0x4 */ LoadState *state;
    };

    /* Bits of m_flags. */
    enum { FLAG_ASYNCHRONOUS };

    ResourceOneFile(const char *name, bool asynchronous);
    virtual ~ResourceOneFile();
    virtual void Read();
    virtual void Release();
    virtual LoadState GetLoadState();
    virtual void *GetData(int index);
    virtual void *GetData(const char *name);
    virtual unsigned int GetBoneId(int index);
    virtual unsigned int GetBoneId(const char *name);
    virtual unsigned int GetMotionId(int index);
    virtual unsigned int GetMotionId(const char *name);
    virtual KeyFrameMotion *GetCameraMotion(int index);
    virtual KeyFrameMotion *GetCameraMotion(const char *name);
    virtual int GetIndex(const char *name);
    virtual u32 GetDataSize(int index);
    virtual u32 GetDataSize(const char *name);

    /* Fill the records from the archive and release them. */
    bool LoadFiles(TOneFile *file);
    bool UnloadFiles();

    /* 0x04 */ LoadState m_state;
    /* 0x08 */ std::string m_fileName;
    /* The records and their count. The constructor sets neither. LoadFiles sets neither when the
     * file is not loaded, and stores the count but not the pointer when the archive has no
     * entries. UnloadFiles frees the records and nulls the pointer but leaves the count. The name
     * lookups and UnloadFiles read the records whenever the count is positive, so they are only
     * safe after a load that allocated them and before an unload. */
    /* 0x14 */ Record *m_records;
    /* 0x18 */ int m_recordCount;
    /* 0x1C */ BitSet32 m_flags;
    /* 0x20 */ ReadParam m_readParam;
};
CHECK_SIZEOF(ResourceOneFile::Record, 0x3C);
CHECK_SIZEOF(ResourceOneFile::ReadParam, 0x8);
CHECK_SIZEOF(ResourceOneFile, 0x28);

#endif
