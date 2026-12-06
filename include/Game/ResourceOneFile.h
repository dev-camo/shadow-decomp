#ifndef GAME_RESOURCEONEFILE_H
#define GAME_RESOURCEONEFILE_H

#include "Game/UnkString_8004F888.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "layout_check.h"

struct UnkResourceOneFileRecord;
class UnkFile_8004CFB0;

/* Class names come from RTTI. Only the destructor and the virtual slots up to UnkSlot5 (vtable
 * offset 0x1C, called by EffectObjectPJS to look up a named entry) are represented; the remaining
 * virtual methods are not called here. */
class Resource {
  public:
    virtual ~Resource();
    virtual void UnkSlot1() = 0;
    virtual void UnkSlot2() = 0;
    /* Returns field_0x4 (ResourceOneFile at USA (GUPE8P) 0x800149CC; ResourceOneFileReq at
     * 0x8006B068; behaviour inferred from their bodies). */
    virtual int UnkSlot3() = 0;
    /* Looks up an entry by index and returns its pointer or null (ResourceOneFile at USA (GUPE8P)
     * 0x80014980; ResourceOneFileReq at 0x8006AFEC; behaviour inferred from their bodies). */
    virtual void *UnkSlot4(int index) = 0;
    /* Looks up a named entry in the resource (ResourceOneFile implementation at USA (GUPE8P)
     * 0x800148E0; ResourceOneFileReq at 0x8006AF68; behaviour inferred from their bodies). */
    virtual void *UnkSlot5(const char *name) = 0;
};
CHECK_SIZEOF(Resource, 0x4);

class ResourceOneFile : public Resource {
  public:
    ResourceOneFile(const char *name, bool asynchronous);
    virtual ~ResourceOneFile();
    virtual void UnkSlot1();
    virtual void UnkSlot2();
    virtual int UnkSlot3();
    virtual void *UnkSlot4(int index);
    virtual void *UnkSlot5(const char *name);

    /* 0x04 */ int field_0x4;
    /* 0x08 */ UnkString_8004F888 field_0x8;
    /* 0x14 */ UnkResourceOneFileRecord *field_0x14;
    /* 0x18 */ int field_0x18;
    /* 0x1C */ UnkBitFlags_80014E04 field_0x1C;
    /* 0x20 */ UnkFile_8004CFB0 *field_0x20;
    /* 0x24 */ int *field_0x24;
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
/* Empties lbl_80575EE4: reserves room for 0x200 requests (fn_8006BE70, which aborts with a
 * reserve length error when that is too many), then goes through the requests and sets the count
 * to 0 (fn_8006B5D8) (behaviour from the bodies). */
void fn_8006B5A0(void);
}

#endif
