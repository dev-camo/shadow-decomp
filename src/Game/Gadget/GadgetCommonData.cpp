/* The GadgetCommonData set-object types, their hooks and the effect helpers that use the launcher
 * of the common effects. The file name is inferred from the record names and the file's place among
 * the Gadget files. The helpers belong to it as PlayStageEffect does to GadgetStageData.cpp: in
 * both files, in USA (GUPE8P) and in the PS2 release (SLUS-21261), they stand in front of the hooks
 * (here 0x8015D754 and 0x2DEA90). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Resource/ResourceOneFileReq.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Resource/ResourceManager.h"

using Effect::System::EffectElement;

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

boost::weak_ptr<EffectElement> PlayCommonEffect(const Vector3 *position, const Vector3 *direction,
                                                int id) {
    /* position must be non-null (unchecked, inferred precondition): LaunchEffectAtDirection takes
     * it by reference. */
    return LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, *position, direction, id, 0);
}

boost::weak_ptr<EffectElement> PlayCommonEffect(const Vector3 *position, int id) {
    Vector3 up(0.0f, 1.0f, 0.0f);
    return PlayCommonEffect(position, &up, id);
}

boost::weak_ptr<EffectElement> PlayCommonEffect(const Matrix34 *matrix, int id) {
    return LaunchEffectAtMatrix(EFFECT_LAUNCHER_COMMON, matrix, id, 0);
}
