/* The GadgetCommonData set-object types and their hooks. The file name is inferred from the
 * record names and the file's place among the Gadget files. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Resource/ResourceOneFileReq.h"
#include "Game/Gadget/SwitchManager.h"
#include "Game/Resource/ResourceManager.h"

GadgetTypeInfo g_gadgetCommonDataStartGadgetTypeInfo = {
    "GadgetCommonDataStart",
    InitializeGadgetCommonDataStart,
    FinalizeGadgetCommonDataStart,
    0,
    0,
    0x80,
    0x2580,
    1,
    0,
    0,
    0,
};
GadgetTypeInfo g_gadgetCommonDataEndGadgetTypeInfo = {
    "GadgetCommonDataEnd",
    InitializeGadgetCommonDataEnd,
    FinalizeGadgetCommonDataEnd,
    0,
    0,
    0x80,
    0x2581,
    1,
    0,
    0,
    0,
};

void InitializeGadgetCommonDataStart() {
    ClearResourceRequests();
    GadgetCrash3D::Initialize();
    SwitchManager::Instance()->Initialize();
    GadgetModelInfo::InitializeFlags();
}

void FinalizeGadgetCommonDataStart() {}

void InitializeGadgetCommonDataEnd() {
    ResourceManager::Instance()->Register(
        RESOURCE_COMMON_GADGET, new ResourceOneFileReq("stg_cmn_gdt.one", &g_resourceRequests));
}

void FinalizeGadgetCommonDataEnd() {
    SwitchManager::Instance()->Finalize();
    GadgetCrash3D::Finalize();
    ResourceManager::Instance()->Remove(RESOURCE_COMMON_GADGET);
}
