#ifndef GAME_RESOURCE_RESOURCEONEFILEREQ_H
#define GAME_RESOURCE_RESOURCEONEFILEREQ_H

#include "Game/Resource/Resource.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Resource/ResourceRequest.h"
#include <cstring>
#include <string>
#include <vector>
#include "layout_check.h"

class TOneFile;
namespace GadgetBuilder {
struct GadgetData;
} // namespace GadgetBuilder

/* One request for a file of an archive (0x2C bytes; names inferred). */
struct ResourceRequest {
    enum { FLAG_BY_NAME = 1 };

    /* Matching workaround: the empty constructor is inferred. A class with one is copied member by
     * member and its name byte by byte, as in the PS2 release (SLUS-21261, 0x317330); without one
     * the compiler copies a request as a single block (allocator::construct has 56 instead of 72
     * bytes). Revisit if another form of the class with that copy turns up. */
    ResourceRequest() {}

    /* The PS2 release has a copy of it (0x3148E0). */
    bool operator==(const ResourceRequest &other) const {
        return index == other.index && flags == other.flags && kind == other.kind &&
               strcmp(name, other.name) == 0;
    }

    /* 0x00 */ int index; /* the file's index in the archive, without FLAG_BY_NAME */
    /* 0x04 */ u32 flags;
    /* 0x08 */ ResourceRequestKind kind;
    /* 0x0C */ char name[0x20];
};
CHECK_SIZEOF(ResourceRequest, 0x2C);

typedef std::vector<ResourceRequest> ResourceRequestList;

/* ResourceOneFileReq (class name from RTTI, with Resource as its only base): the requested files of
 * one .one archive. The constructor requires requests != NULL; the lookups by index (GetData,
 * GetBoneId, GetMotionId and GetDataSize) use m_records[index - TOneFile::FIRST_FILE] unchecked
 * when m_records != NULL (same contract as ResourceOneFile). The names of its records, its own
 * functions and its members are inferred. */
class ResourceOneFileReq : public Resource {
  public:
    /* One file of the archive (0x3C bytes, the same members as ResourceOneFile::Record with types
     * of its own). The files that nobody asked for have an empty record. */
    struct Record {
        enum {
            TYPE_NONE = 0,
            TYPE_BON_BOP = 1,
            TYPE_MTN_MTP = 2,
            TYPE_DFF = 3,
            TYPE_TXD = 4,
            TYPE_UVA = 5,
            TYPE_BIN = 6,
            TYPE_PTB_CCL = 7,
            TYPE_DMA = 8,
            TYPE_CSD = 9,
            TYPE_ADB = 10
        };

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
        /* 0x20 */ void *data;
        /* 0x24 */ TextureChangeNode *node;
        /* 0x28 */ RelocatableFile *relocatableFile;
        /* 0x2C */ u32 type;
        /* 0x30 */ unsigned int boneId;
        /* 0x34 */ unsigned int motionId;
        /* 0x38 */ u32 size; /* the size of the file's contents, or of the CProject */
    };

    ResourceOneFileReq(const char *name, ResourceRequestList *requests);
    virtual ~ResourceOneFileReq();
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

    /* Loads the requested files of another kind than .BIN. */
    bool LoadFiles(TOneFile *file);
    /* Loads the requested .BIN files and requests the files that they name. */
    bool LoadBinRequests(TOneFile *file);
    bool UnloadFiles();
    /* Requests the files that gadgetData names and finds the parts of its models. */
    void AddBinDependencies(GadgetBuilder::GadgetData *gadgetData, TOneFile *file);
    void AddIndexRequest(int index);

    /* 0x04 */ LoadState m_state;
    /* 0x08 */ std::string m_fileName;
    /* 0x14 */ Record *m_records;
    /* s32, not int: with an int, Read (USA (GUPE8P) 0x8006B090) exchanges the registers of this
     * count and of the archive. */
    /* 0x18 */ s32 m_recordCount;
    /* 0x1C */ ResourceRequestList m_requests;

  private:
    /* Reconstruction safeguards: the native copy contract is unknown, so copying and assignment
     * are declared private and left undefined. */
    ResourceOneFileReq(const ResourceOneFileReq &);
    ResourceOneFileReq &operator=(const ResourceOneFileReq &);
};
CHECK_SIZEOF(ResourceOneFileReq::Record, 0x3C);
CHECK_SIZEOF(ResourceOneFileReq, 0x28);

/* The requests for the archive that is loaded next. */
extern ResourceRequestList g_resourceRequests;

/* Empties g_resourceRequests and reserves room for 0x200 requests (name inferred). */
void ClearResourceRequests();

#endif
