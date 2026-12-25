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
 * resets the resource request list g_resourceRequests, creates GadgetCrash3D's random number
 * generator and tables (fn_8015F018) and the table of UnkManager_800CB69C (fn_801692A0) and calls
 * fn_8015FA48; its second hook is empty. GadgetCommonDataEnd's first hook passes a
 * ResourceOneFileReq for "stg_cmn_gdt.one" with g_resourceRequests (or a null resource when the
 * allocation fails) to ResourceManager::Register with RESOURCE_COMMON_GADGET, which registers it
 * when that key is absent; its second hook deletes the manager's table (fn_80169258) and
 * GadgetCrash3D's random number generator, tables and the two objects at 0x805EF1F0 and 0x805EF1F4
 * (USA (GUPE8P); fn_8015EF54) and calls ResourceManager::Remove with RESOURCE_COMMON_GADGET. */
void fn_8015D8B4(void);
void fn_8015D8B0(void);
void fn_8015D854(void);
void fn_8015D820(void);
}

#endif
