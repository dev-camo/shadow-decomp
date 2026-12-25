#ifndef GAME_GADGETMODELINFO_STORAGE_H
#define GAME_GADGETMODELINFO_STORAGE_H

#include "boost/shared_ptr.hpp"
#include "Game/GadgetData.h"
#include "Game/HandleUser.h"
#include <list>
#include <dolphin/types.h>
#include "layout_check.h"

struct RpClump;
struct RwFrame;
typedef struct RwMatrixTag RwMatrix;
struct _stMtnPlayWork;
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

/* The list's motion payload; its native destructor releases the shared control only. */
struct UnkModelMotionData {
    UnkModelMotionData();
    ~UnkModelMotionData() {}

    /* 0x00 */ const char *field_0x0;
    /* 0x04 */ boost::shared_ptr<_stMtnPlayWork> field_0x4;
    /* 0x0C */ MotionBinding *motionBinding;
    /* 0x10 */ unsigned int field_0x10;
    /* 0x14 */ u32 motionId; /* returned by GadgetModelInfo::GetMotionID */
    /* 0x18 */ const GadgetBuilder::MotionInfo *field_0x18;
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
    /* 0x10 */ const GadgetBuilder::ModelPartInfo *field_0x10;
    /* 0x14 */ RwMatrix *field_0x14;
    /* 0x18 */ u32 field_0x18;
    /* 0x1C */ UnkModelAtomicState *field_0x1C;
    /* 0x20 */ UnkModelOwnedAllocation *field_0x20;
};
CHECK_SIZEOF(UnkModelPartData, 0x24);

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
    /* 0x0C */ const GadgetBuilder::CollisionSetting *resource;
    /* 0x10 */ u32 field_0x10;
};
CHECK_SIZEOF(UnkModelProbeData, 0x14);

#endif
