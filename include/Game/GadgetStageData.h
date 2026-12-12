#ifndef GAME_GADGETSTAGEDATA_H
#define GAME_GADGETSTAGEDATA_H

#include "Game/GadgetTypeInfo.h"

/* The set-object types "GadgetStageDataStart" and "GadgetStageDataEnd" (names from their records),
 * whose hooks load and release the current stage's gadget and effect files. The set-object type
 * table at 0x8052B080 (USA (GUPE8P)) lists the first record at 0x8052B1E4 and the second at
 * 0x8052B428. */
extern GadgetTypeInfo lbl_8052B678;
extern GadgetTypeInfo lbl_8052B69C;

extern "C" {
/* The hooks of the two records (behaviour from their bodies). GadgetStageDataStart's first hook
 * empties the resource request list lbl_80575EE4 (fn_8006B5A0); its second hook is empty.
 * GadgetStageDataEnd's first hook formats "stg%04d/stg%04d_gdt.one" with the word at 0xA8 of
 * lbl_8057D6A0 for both numbers and, when the file manager's function at 0x4 returns true for
 * that path, passes a ResourceOneFileReq for it with lbl_80575EE4 (or a null
 * request when the allocation fails) to UnkResourceManager_800122D4::Register with key 1. It then
 * formats "stg%04d/stg%04d_fx.one" the same way and, when that path passes the same test, stores
 * the launcher fn_80304F40 creates for it as the launch info that fn_80168A50, fn_80168B38 and
 * fn_80168C48 use. Its second hook releases that launch info and calls
 * UnkResourceManager_800122D4::Remove with key 1. */
void fn_80168FF4(void);
void fn_80168FF0(void);
void fn_80168E64(void);
void fn_80168D68(void);
}

#endif
