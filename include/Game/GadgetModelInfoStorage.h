#ifndef GAME_GADGETMODELINFO_STORAGE_H
#define GAME_GADGETMODELINFO_STORAGE_H

#include "boost/shared_ptr.hpp"
#include "Game/HandleUser.h"
#include <list>
#include <dolphin/types.h>
#include "layout_check.h"

struct RpClump;
struct RwFrame;
typedef struct RwMatrixTag RwMatrix;
struct _stMtnPlayWork;
struct UnkCrashEntry_802086C0;
class MotionBinding;
struct UnkModelAtomicState;
/* What a part's word at 0x20 points to: the part release deletes it without running a destructor,
 * and nothing in GadgetModelInfo allocates it, so no member is known. */
struct UnkModelOwnedAllocation {};
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* Partial motion-resource layout: the name that GadgetModelInfo::SetupMotion compares and the
 * identifier at +0x18. */
struct UnkModelMotionResource {
    /* 0x00 */ const char *name;
    /* 0x04 */ const char *partName;   /* compared with the names of the part entries */
    /* 0x08 */ u8 field_0x8[4];        /* Unrecovered storage. */
    /* 0x0C */ const char *field_0xC;  /* passed to fn_804106C0 for the motion's id */
    /* 0x10 */ const char *fileName;   /* GetMotionId's name when it ends in .MTP */
    /* 0x14 */ const char *field_0x14; /* passed to fn_80412738 otherwise */
    /* 0x18 */ int field_0x18;
};
CHECK_SIZEOF(UnkModelMotionResource, 0x1C);

/* The list's motion payload; its native destructor releases the shared control only. */
struct UnkModelMotionData {
    UnkModelMotionData();
    ~UnkModelMotionData() {}

    /* 0x00 */ const char *field_0x0;
    /* 0x04 */ boost::shared_ptr<_stMtnPlayWork> field_0x4;
    /* 0x0C */ MotionBinding *motionBinding;
    /* 0x10 */ unsigned int field_0x10;
    /* 0x14 */ u32 motionId; /* returned by GadgetModelInfo::GetMotionID */
    /* 0x18 */ const UnkModelMotionResource *field_0x18;
    /* 0x1C */ u32 field_0x1C;
};
CHECK_SIZEOF(UnkModelMotionData, 0x20);

/* The full part payload is separate from the small UnkModelPart_8015FA78 callback record.
 * Its native destructor is empty; fn_80162944 performs the explicit allocation cleanup. */
struct UnkModelPartData {
    UnkModelPartData();
    ~UnkModelPartData() {}
    void fn_80162944();

    /* 0x00 */ RpClump *field_0x0;
    /* 0x04 */ RwFrame *field_0x4;
    /* 0x08 */ const char *field_0x8;
    /* The handle of the part's texture animation task (invalid when it has none). */
    /* 0x0C */ UnkHandle_80039ED4 field_0xC;
    /* 0x10 */ const UnkCrashEntry_802086C0 *field_0x10;
    /* 0x14 */ RwMatrix *field_0x14;
    /* 0x18 */ u32 field_0x18;
    /* 0x1C */ UnkModelAtomicState *field_0x1C;
    /* 0x20 */ UnkModelOwnedAllocation *field_0x20;
};
CHECK_SIZEOF(UnkModelPartData, 0x24);

/* An entry of the resource's probe table (the array at 0x18 of the model resource, 0x18 bytes
 * apart). EnableCollisionSettingSub attaches a probe from it: the name the probe is attached under,
 * the collision file passed to GetData, two small indices into its lookup tables and the id that
 * the probe lookups compare. The North American Xbox release says that the indices are an "illegal
 * rotate order" and an "illegal culling group" when they are too large (0x17D540, 0x17D9A0). */
struct UnkModelProbeResource {
    /* 0x00 */ const char *name;
    /* 0x04 */ const char *fileName;
    /* 0x08 */ int rotateOrder; /* 0 to 2, unchecked */
    /* 0x0C */ int
        cullingGroup; /* index into the table of the culling groups (0 to 10, unchecked) */
    /* 0x10 */ u8 field_0x10[4]; /* Unrecovered storage. */
    /* 0x14 */ int id;
};
CHECK_SIZEOF(UnkModelProbeResource, 0x18);

/* An element of the model's probe list: the name the probe was attached under, the collision
 * probe, its resource entry and one word whose use is not known (layout from the list's 0x1C-byte
 * nodes and the name, probe and id lookups). */
struct UnkModelProbeData {
    UnkModelProbeData() : name(0), resource(0), field_0x10(0) {}

    /* Hands the probe back to the world when there is one (fn_800C78B0) and clears the name, the
     * resource entry and the last word (behaviour from its body). */
    void fn_8016193C();

    /* 0x00 */ const char *name;
    /* 0x04 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe;
    /* 0x0C */ const UnkModelProbeResource *resource;
    /* 0x10 */ u32 field_0x10;
};
CHECK_SIZEOF(UnkModelProbeData, 0x14);

#endif
