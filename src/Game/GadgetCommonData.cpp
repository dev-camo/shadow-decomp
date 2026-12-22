/* The GadgetCommonData set-object types and their hooks. The file name is inferred from the
 * record names and the file's place among the Gadget files. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/GadgetCommonData.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetModelInfo.h"
#include "Game/ResourceOneFileReq.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkResource_80012700.h"

GadgetTypeInfo lbl_8052AFC8 = {
    "GadgetCommonDataStart", fn_8015D8B4, fn_8015D8B0, 0, 0, 0x80, 0x2580, 1, 0, 0, 0,
};
GadgetTypeInfo lbl_8052AFEC = {
    "GadgetCommonDataEnd", fn_8015D854, fn_8015D820, 0, 0, 0x80, 0x2581, 1, 0, 0, 0,
};

void fn_8015D8B4(void) {
    fn_8006B5A0();
    fn_8015F018();
    fn_801692A0(UnkManager_800CB69C::Instance());
    fn_8015FA48();
}

void fn_8015D8B0(void) {}

void fn_8015D854(void) {
    UnkResourceManager_800122D4::Instance()->Register(
        RESOURCE_COMMON_GADGET, new ResourceOneFileReq("stg_cmn_gdt.one", &lbl_80575EE4));
}

void fn_8015D820(void) {
    fn_80169258(UnkManager_800CB69C::Instance());
    fn_8015EF54();
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_COMMON_GADGET);
}
