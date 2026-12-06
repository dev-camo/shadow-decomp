#ifndef GAME_UNKRESOURCE_80012700_H
#define GAME_UNKRESOURCE_80012700_H

#include <dolphin/types.h>
#include "layout_check.h"

/* One entry of the table that a resource keeps at 0x30 (placeholder name; the entries are 0x1C
 * bytes apart and fn_80208848 finds one by the word at 0x4). Ornament reads the last three
 * floats as a sound-position offset. They remain scalar fields because this borrowed resource
 * record has no recovered C++ subobject construction. */
struct UnkResourceRecord_80208848 {
    /* 0x0 */ const char *name;
    /* 0x4 */ s32 id;
    /* 0x8 */ u32 field_0x8; /* ThreatObj passes it to fn_801D54F4 as a 16-bit value */
    /* 0x0C */ u8 field_0xC[4];
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ float field_0x18;
};
CHECK_SIZEOF(UnkResourceRecord_80208848, 0x1C);

/* One entry of the table that a resource keeps at 0x8, with its count at 0xC (placeholder name;
 * the entries are 0x10 bytes apart and fn_80208900 finds one by name). BreakWall passes the word
 * at 0x8 to GadgetModelInfo::fn_80162A68 as its first argument. */
struct UnkResourceEntry_80208900 {
    /* 0x0 */ const char *name;
    /* 0x4 */ u8 field_0x4[0x8 - 0x4];
    /* 0x8 */ s32 field_0x8;
    /* 0xC */ u8 field_0xC[0x10 - 0xC];
};
CHECK_SIZEOF(UnkResourceEntry_80208900, 0x10);

/* The cached resource manager and the payload consumed by fn_80208848/80208888
 * (placeholder names; the original classes are unknown). */
class UnkResourceManager_800122D4 {
  public:
    /* 0x00 */ u8 field_0x0[0x14];
    /* fn_801E2234 stores 0x17 here at start-up (meaning unknown). */
    /* 0x14 */ s32 field_0x14;
};
/* Checks only the mapped prefix, not the object's size. */
CHECK_SIZEOF(UnkResourceManager_800122D4, 0x18);
class UnkResource_80012700;
class Resource;

extern "C" {
UnkResourceManager_800122D4 *fn_800122D4(void);
/* Returns what virtual slot 0x14 of the resource registered under key returns, or 4 when key is
 * absent (behaviour inferred; the PJS launcher's Loader waits for 3). */
int fn_80012408(UnkResourceManager_800122D4 *manager, int key);
/* Returns the resource's 32-bit indexed value, or zero when key is absent (inferred). */
u32 fn_80012608(UnkResourceManager_800122D4 *manager, int key, int index);
void *fn_8001277C(UnkResourceManager_800122D4 *manager, int key, int index);
/* Returns the motion pack id of the resource's indexed entry, or zero when key is absent. For a
 * ResourceOneFile (slot 0x20, fn_8001483C) the entry is number index - 2 of its 0x3C-byte entries
 * and the result is zero when it has no entries or the entry's word at 0x2C is not 1, otherwise
 * the entry's word at 0x30: its loader stores 1 at 0x2C and the id that fn_804109C4 or
 * fn_804108F0 returns for the loaded pack at 0x30 (0x80013ED8-0x80013EF4, 0x80013F78-0x80013F94).
 * The BossMotion task's object passes it to
 * fn_8041B908 as the id (0x8017A6F0); fn_802CDB08 passes it on through fn_802CD870, which gives a
 * non-zero id to Unk801A4430::fn_801A4B30, and that passes it to fn_8041B908 when it has no
 * control yet. */
unsigned int fn_80012684(UnkResourceManager_800122D4 *manager, int key, int index);
/* Unloads and removes the resource registered under key (behaviour inferred). */
void fn_800127F8(UnkResourceManager_800122D4 *manager, int key);
/* Registers resource when key is absent; returns whether it was inserted (inferred). */
bool fn_8001299C(UnkResourceManager_800122D4 *manager, int key, Resource *resource);
/* Registers resource under the first absent key of the 100 from the manager's word at 0x14 on,
 * adds 1 to the manager's word at 0x10 and returns the key, or returns -1 when all 100 are taken
 * (behaviour inferred). */
int fn_800128D8(UnkResourceManager_800122D4 *manager, Resource *resource);
/* Looks up the entry for key arg1 in manager (fn_800124E4, compared with fn_8001247C's result);
 * when present, returns its named file payload through resource virtual slot 0x1C, otherwise null.
 * Payload types vary by file kind; callers select the corresponding type. */
void *fn_80012700(UnkResourceManager_800122D4 *manager, int arg1, const char *name);
/* As fn_80012700, but returns the payload with the given id through resource virtual slot 0x30
 * (behaviour inferred from its body). */
void *fn_80012510(UnkResourceManager_800122D4 *manager, int arg1, int id);
/* Returns the record of resource whose word at 0x4 equals id, or null (behaviour inferred). */
UnkResourceRecord_80208848 *fn_80208848(UnkResource_80012700 *resource, int id);
/* Returns the record whose name equals name (strcmp), or null (behaviour inferred). */
UnkResourceRecord_80208848 *fn_80208888(UnkResource_80012700 *resource, const char *name);
/* Returns the entry of the table at 0x8 whose name equals name (strcmp), or null (behaviour
 * inferred). */
UnkResourceEntry_80208900 *fn_80208900(UnkResource_80012700 *resource, const char *name);
}

#endif
