#ifndef GAME_GADGETCOMMONDATA_H
#define GAME_GADGETCOMMONDATA_H

#include "Game/GadgetTypeInfo.h"

/* The set-object types "GadgetCommonDataStart" and "GadgetCommonDataEnd" (names from their
 * records), whose hooks set up and release data shared by the gadgets (purpose inferred from the
 * names and the hooks). The set-object type table at 0x8052B080 (USA (GUPE8P)) starts with the
 * first record; the second is its entry at 0x8052B160. */
extern GadgetTypeInfo lbl_8052AFC8;
extern GadgetTypeInfo lbl_8052AFEC;

extern "C" {
/* The hooks of the two records (behaviour from their bodies). GadgetCommonDataStart's first hook
 * resets the resource request list g_resourceRequests, creates the random number generator and the
 * tables of the crash effects (GadgetCrash3D::Initialize) and the table of the SwitchManager and
 * calls GadgetModelInfo::InitializeFlags; its second hook is empty. GadgetCommonDataEnd's first
 * hook passes a ResourceOneFileReq for "stg_cmn_gdt.one" with g_resourceRequests (or a null
 * resource when the allocation fails) to ResourceManager::Register with RESOURCE_COMMON_GADGET,
 * which registers it when that key is absent; its second hook deletes the SwitchManager's table and
 * what the crash effects have (GadgetCrash3D::Finalize) and calls ResourceManager::Remove with
 * RESOURCE_COMMON_GADGET. */
void fn_8015D8B4(void);
void fn_8015D8B0(void);
void fn_8015D854(void);
void fn_8015D820(void);
}

#endif
