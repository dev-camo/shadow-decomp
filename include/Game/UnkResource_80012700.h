#ifndef GAME_UNKRESOURCE_80012700_H
#define GAME_UNKRESOURCE_80012700_H

#include <dolphin/types.h>
#include <map>
#include "rw/rwcore.h"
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

/* One part of a model entry (placeholder name; 8 bytes apart): the index at 0x4 selects the
 * entry of the resource's table at 0x0 that GadgetModelInfo::fn_80162AD0 builds the part from.
 * The word at 0x0 is not read there. */
struct UnkResourcePartRef_80162AD0 {
    /* 0x0 */ u8 field_0x0[4];
    /* 0x4 */ s32 index;
};
CHECK_SIZEOF(UnkResourcePartRef_80162AD0, 0x8);

/* One entry of the table that a resource keeps at 0x8, with its count at 0xC (placeholder name;
 * the entries are 0x10 bytes apart and fn_80208900 finds one by name). BreakWall passes the word
 * at 0x8 to GadgetModelInfo::fn_80162A68 as its first argument. */
struct UnkResourceEntry_80208900 {
    /* 0x0 */ const char *name;
    /* 0x4 */ const UnkResourcePartRef_80162AD0 *parts; /* the parts GadgetModelInfo builds */
    /* 0x8 */ s32 field_0x8;
    /* 0xC */ s32 partCount;
};
CHECK_SIZEOF(UnkResourceEntry_80208900, 0x10);

class Resource;

/* The resource manager (placeholder name: the class has no RTTI). It keeps the loaded resources by
 * key in a map; ResourceManagerTask advances their loading every frame. Method names are inferred
 * from their bodies (USA (GUPE8P) 0x800122D4-0x80012A30 and 0x80012B58/0x80012C90). The lookups
 * (GetLoadState, GetChunk, GetMotionId, GetPackId, GetData) return zero (GetLoadState: 4) when
 * key is absent; the resource stored under a key must be live. A successful Register gives the
 * manager the resource, and Remove deletes it. */
class UnkResourceManager_800122D4 {
  public:
    /* Both empty the map and clear the two counters. Emptying frees only the map's nodes: the
     * destructor does not release or delete resources still registered. */
    UnkResourceManager_800122D4();
    ~UnkResourceManager_800122D4();

    /* Returns the manager, creating it on the first call: Create constructs a function-local
     * static instance and registers its destructor, and Instance keeps the result in s_instance.
     * Matching workaround: the pair has the shape of Sonicteam::System::Singleton with the
     * CreateStatic policy (Game/Singleton.h), but derived from those templates the class does not
     * match. With the constructor and destructor out of line, Create is expanded into Instance;
     * the original has it as its own function (USA (GUPE8P) 0x80012308). Defined in the class,
     * they are emitted right after Create instead of at 0x80012B58 and 0x80012C90. Static members
     * of the class give the original's code and order. Revisit if the original's form of the
     * singleton is found. */
    static UnkResourceManager_800122D4 *Instance();
    static UnkResourceManager_800122D4 *Create();

    /* Returns the loading state of the resource under key (Resource slot 3), or 4 when key is
     * absent. Callers wait for 3 (the PJS launcher's loader, for one). */
    int GetLoadState(int key);
    /* Returns the "NSMC" chunk data of the resource's file with that index (slot 10). */
    void *GetChunk(int key, int index);
    /* Return the motion id of the resource's file with that name or index (slots 9 and 8). */
    unsigned int GetMotionId(int key, const char *name);
    unsigned int GetMotionId(int key, int index);
    /* Returns the pack id of the resource's file with that index (slot 6). For a ResourceOneFile
     * the file is number index - 2, and the result is the id that fn_804109C4 or fn_804108F0
     * returned when the pack was loaded, or zero when the file is not a loaded pack. The BossMotion
     * task's object passes it to fn_8041B908 as the id (0x8017A6F0); fn_802CDB08 passes it on
     * through fn_802CD870, which gives a non-zero id to Unk801A4430::fn_801A4B30, and that passes
     * it to fn_8041B908 when it has no control yet. */
    unsigned int GetPackId(int key, int index);
    /* Return the data of the resource's file with that name or index (slots 5 and 4). The data's
     * type depends on the file's kind; callers cast it to the type they expect. */
    void *GetData(int key, const char *name);
    void *GetData(int key, int index);
    /* Releases the resource under key (slot 2), deletes it and removes the key; does nothing
     * when key is absent. */
    void Remove(int key);
    /* Registers resource under the first absent key of the 100 from field_0x14 on, adds 1 to the
     * loading count and returns the key, or returns -1 when all 100 are taken. On -1 the
     * resource stays with the caller. */
    int Register(Resource *resource);
    /* Registers resource under key when key is absent, adds 1 to the loading count and returns
     * true; returns false when key is taken, leaving resource with the caller. */
    bool Register(int key, Resource *resource);
    /* Advances every resource that has not finished loading (slots 3 and 1) and counts them. */
    void Update(float dt);

    /* 0x00 */ std::map<int, Resource *> m_resources;
    /* 0x10 */ int m_loadingCount;
    /* fn_801E2234 stores 0x17 here at start-up: the first key that Register(Resource *) tries. */
    /* 0x14 */ int field_0x14;

  private:
    static UnkResourceManager_800122D4 *s_instance;
};
CHECK_SIZEOF(UnkResourceManager_800122D4, 0x18);

struct UnkCrashRecord_802087F4;
struct UnkModelMotionResource;
struct UnkModelProbeResource;
struct UnkModelAtomicEntry;

/* One 0x40-byte entry of the table at 0x0 of a resource, with its count at 0x4 (placeholder name).
 * CrashInfoCtrl::fn_802086C0 searches it by name, GadgetModelInfo::fn_8015F7BC by the id at 0x3C,
 * and GadgetModelInfo::fn_80162AD0 builds one model part from each entry it selects. */
struct UnkCrashEntry_802086C0 {
    /* 0x00 */ const char *name;     /* compared with the record's 0x18 string (name inferred) */
    /* 0x04 */ const char *fileName; /* passed to GetData for the part's clump */
    /* 0x08 */ const char *registryName; /* registered with the part's clump when not null */
    /* 0x0C */ const char *motionName;   /* the texture animation file, when not null */
    /* 0x10 */ const char *parentName;   /* the part this one is attached to (bit 0 at 0x38) */
    /* 0x14 */ s32 parentFrameId;        /* the frame of that part it is attached under */
    /* The part's position (SuperComputer adds it to its own). */
    /* 0x18 */ RwV3d field_0x18;
    /* The part's rotation about the x, y and z axes, applied z first. */
    /* 0x24 */ float angleX;
    /* 0x28 */ float angleY;
    /* 0x2C */ float angleZ;
    /* 0x30 */ s32 field_0x30;
    /* 0x34 */ s32 kind; /* selects the part's render manager entry */
    /* 0x38 */ u32
        field_0x38; /* bit 0: attached to a parent; bit 1: the clump's data selects its world */
    /* 0x3C */ s32 id;
};
CHECK_SIZEOF(UnkCrashEntry_802086C0, 0x40);

/* A gadget model resource as the CrashInfoCtrl functions read it (placeholder name; the payload
 * that GetData returns for some files). Each table is a pointer to its first entry and a
 * count; only the members that those functions read are mapped. */
class UnkResource_80012700 {
  public:
    /* 0x00 */ UnkCrashEntry_802086C0 *m_crashEntries; /* searched by name (fn_802086C0) */
    /* 0x04 */ s32 m_crashEntryCount;
    /* 0x08 */ UnkResourceEntry_80208900 *m_entries; /* searched by name (fn_80208900) */
    /* 0x0C */ s32 m_entryCount;
    /* 0x10 */ UnkModelMotionResource *m_motions; /* searched by id (GadgetModelInfo) */
    /* 0x14 */ s32 m_motionCount;
    /* 0x18 */ UnkModelProbeResource *m_probes; /* searched by id (GadgetModelInfo) */
    /* 0x1C */ s32 m_probeCount;
    /* 0x20 */ UnkModelAtomicEntry *m_atomicEntries; /* searched by id and name (GadgetModelInfo) */
    /* 0x24 */ s32 m_atomicEntryCount;
    /* 0x28 */ UnkCrashRecord_802087F4 *m_crashRecords; /* searched by id (CrashInfoCtrl) */
    /* 0x2C */ s32 m_crashRecordCount;
    /* 0x30 */ UnkResourceRecord_80208848 *m_records; /* searched by id and by name */
    /* 0x34 */ s32 m_recordCount;
};
/* Checks only the mapped prefix, not the object's size. */
CHECK_SIZEOF(UnkResource_80012700, 0x38);

extern "C" {
/* fn_80208848, fn_80208888 and fn_80208900 are defined in Game/CrashInfoCtrl.cpp; each returns
 * null when resource is null or the table's count is zero or negative (the loops compare it as
 * signed). The tables are read without a check: a positive count needs its table pointer valid
 * for that many entries. A returned entry borrows the resource's storage.
 * Returns the first record of resource whose word at 0x4 equals id, or null (behaviour
 * inferred). */
UnkResourceRecord_80208848 *fn_80208848(UnkResource_80012700 *resource, int id);
/* Returns the first record whose name equals name, or null (behaviour inferred). Each compared
 * entry's name and name itself must be valid NUL-terminated strings (strcmp); name is not read
 * when the loop compares nothing. */
UnkResourceRecord_80208848 *fn_80208888(UnkResource_80012700 *resource, const char *name);
/* Returns the first entry of the table at 0x8 whose name equals name, or null (behaviour
 * inferred), with the same name requirements as fn_80208888. */
UnkResourceEntry_80208900 *fn_80208900(UnkResource_80012700 *resource, const char *name);
}

#endif
