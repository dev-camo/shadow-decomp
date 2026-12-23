#ifndef GAME_RESOURCEONEFILEREQ_H
#define GAME_RESOURCEONEFILEREQ_H

#include "Game/Resource.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkString_8004F888.h"
#include <cstring>
#include <vector>
#include "layout_check.h"

class TOneFile;
struct UnkBinTable_80069C7C;

/* Matching workaround: wrapping the 32-byte name buffer in a struct and writing an inline copy
 * constructor on UnkResourceRequest_8006B384 makes MWCC emit the original 3-word + 32-byte copy
 * loop in allocator::construct (72 bytes), std::__fill_objects (84 bytes) and
 * std::__copy_backward_objects_loop (88 bytes). A plain char[0x20] member with the implicit copy
 * constructor emits a single 44-byte loop (56 bytes in allocator::construct). Revisit if the
 * original name type or copy form is identified. */
struct UnkResourceRequestName_8006B384 {
    char buf[0x20];
    operator char *() {
        return buf;
    }
    operator const char *() const {
        return buf;
    }
};

/* One entry in the resource request list (placeholder name; 0x2C bytes). field_0x4 is 0 for an
 * index request (field_0x0) or 1 for a name request (field_0xC); field_0x8 is 1 for a .BIN
 * pre-pass request and 0 for a normal resource request. */
struct UnkResourceRequest_8006B384 {
    /* 0x00 */ int field_0x0;
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ UnkResourceRequestName_8006B384 field_0xC;

    UnkResourceRequest_8006B384() {}
    UnkResourceRequest_8006B384(const UnkResourceRequest_8006B384 &other)
        : field_0x0(other.field_0x0), field_0x4(other.field_0x4), field_0x8(other.field_0x8),
          field_0xC(other.field_0xC) {}

    bool operator==(const UnkResourceRequest_8006B384 &other) const {
        return field_0x0 == other.field_0x0 && field_0x4 == other.field_0x4 &&
               field_0x8 == other.field_0x8 && strcmp(field_0xC.buf, other.field_0xC.buf) == 0;
    }
};
CHECK_SIZEOF(UnkResourceRequest_8006B384, 0x2C);

typedef std::vector<UnkResourceRequest_8006B384> UnkResourceRequestList_80575EE4;

/* One file of a ResourceOneFileReq (placeholder name; 0x3C bytes, same layout as
 * UnkResourceOneFileRecord with its own type enum covering .BIN, .PTB/.CCL, .DMA, .CSD and .ADB). */
struct UnkResourceOneFileReqRecord {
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

    UnkResourceOneFileReqRecord() {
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
    /* 0x20 */ void *data;
    /* 0x24 */ UnkManagerNode_80013BC4 *node;
    /* 0x28 */ UnkTable_8040E61C *table;
    /* 0x2C */ u32 type;
    /* 0x30 */ unsigned int boneId;
    /* 0x34 */ unsigned int motionId;
    /* 0x38 */ u32 size;
};
CHECK_SIZEOF(UnkResourceOneFileReqRecord, 0x3C);

/* ResourceOneFileReq (class name from RTTI, with Resource as its only base): a one-file resource
 * built with a request list. Constructor requires requests != NULL; the lookups by index (GetData,
 * GetBoneId, GetMotionId and UnkSlot13) use field_0x14[index - 2] unchecked when field_0x14 != NULL
 * (same contract as ResourceOneFile). Non-virtual method names (LoadFiles, LoadBinRequests,
 * UnloadFiles, AddBinDependencies, AddIndexRequest) are inferred from their bodies. */
class ResourceOneFileReq : public Resource {
  public:
    ResourceOneFileReq(const char *name, UnkResourceRequestList_80575EE4 *requests);
    virtual ~ResourceOneFileReq();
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

    bool LoadFiles(TOneFile *file);
    bool LoadBinRequests(TOneFile *file);
    bool UnloadFiles();
    void AddBinDependencies(UnkBinTable_80069C7C *table, TOneFile *file);
    void AddIndexRequest(int index);

    /* 0x04 */ int field_0x4;
    /* 0x08 */ std::string field_0x8;
    /* 0x14 */ UnkResourceOneFileReqRecord *field_0x14;
    /* s32, not int: with an int, Read (USA (GUPE8P) 0x8006B090) exchanges the registers of this
     * count and of the archive. */
    /* 0x18 */ s32 field_0x18;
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
/* Empties lbl_80575EE4: reserves room for 0x200 requests, then clears the vector (behaviour from
 * its body). */
void fn_8006B5A0(void);
}

#endif
