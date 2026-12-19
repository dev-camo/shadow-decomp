#ifndef GAME_FN_8003A840_H
#define GAME_FN_8003A840_H

#include "Game/HandleUser.h"
#include "Game/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpWorld;
struct RwCamera;
struct RwTexDictionary;
struct UnkBlockFile_8003AB68;
class UnkFile_8004CFB0;
class LandDispManager;

/* One model of a block part (placeholder name; its implicit constructor, at USA (GUPE8P)
 * 0x800476D4, only constructs the handle). Model i holds the world of the archive entry whose name
 * contains the tag of world table entry i. Member names are inferred. */
struct UnkBlockModel_800476D4 {
    /* 0x0 */ RpWorld *world;
    /* The cached texture dictionary the world uses: the two digits after "_TEX" in the entry's
     * name, or 0 for the block textures (UnkManager_8003A840::m_blockDict). */
    /* 0x4 */ s32 texIndex;
    /* What fn_8004FB78 returned for the world. */
    /* 0x8 */ UnkHandle_80039ED4 handle;
};
CHECK_SIZEOF(UnkBlockModel_800476D4, 0xC);

/* A block's part as UnkManager_8003A840::CreatePart creates it (placeholder name). */
struct UnkBlockPart_8003A540 {
    /* 0 is free. LandALoadMananger sets 1 to 4 while it loads and 5 when the part is loaded (the
     * land manager frees only parts in state 5; fn_8003A6B4 treats 1 to 4 as still loading). */
    /* 0x00 */ s32 m_state;
    /* By world table entry (member name inferred). */
    /* 0x04 */ UnkBlockModel_800476D4 m_models[15];
    /* The world of the archive entry whose name contains "_COLI" (the collision queries of
     * Game/fn_8001E858.cpp use it). */
    /* 0xB8 */ RpWorld *world;
    /* The block whose part this is (member name inferred). */
    /* 0xBC */ s32 m_block;
};
CHECK_SIZEOF(UnkBlockPart_8003A540, 0xC0);

/* A texture dictionary that the land manager caches by index (placeholder name): the number of
 * models that use it and the dictionary. Member names are inferred. */
struct UnkTexDictRef_80573220 {
    /* 0x0 */ s32 count;
    /* 0x4 */ RwTexDictionary *dict;
};
CHECK_SIZEOF(UnkTexDictRef_80573220, 0x8);

/* The land manager: the object that fn_8003A840 returns (placeholder name; it has no RTTI, and
 * its methods are in the file that the original's diagnostics call LandManager.cpp). It loads the
 * parts of a stage's blocks and renders their worlds and the fifteen worlds of lbl_8051D208.
 * Method names are inferred. */
class UnkManager_8003A840 {
  public:
    /* Out of line (USA (GUPE8P) 0x800475F0 and 0x800474B4); fn_8003A840 constructs the one
     * instance and registers its destructor. */
    UnkManager_8003A840();
    ~UnkManager_8003A840();

    /* Returns null when field_0x1810 is set or no part is free. Otherwise clears the first free
     * part and creates a LandALoadMananger that loads block's archive, named after data, into it,
     * then returns the part. block is not checked. */
    UnkBlockPart_8003A540 *CreatePart(UnkBlockFile_8003AB68 *data, int block);
    /* Frees a loaded part (state 5): finishes the objects of its models' handles, destroys their
     * worlds and the collision world, releases their texture dictionaries and frees the part.
     * Parts in other states are left as they are. */
    void FreePart(UnkBlockPart_8003A540 *part);
    /* Frees every part, then the block textures. */
    void FreeAll();
    /* Replaces the block textures with the dictionary of the archive at path: the entry called
     * dictName, or without a name the first of entries 2 to 14 whose name contains ".TXD".
     * Returns whether a dictionary was loaded. */
    bool LoadBlockTextures(const char *path, const char *dictName);
    /* Creates an empty world for each world table entry. */
    void CreateWorlds();
    /* Sets the world's lighting and the render states for the flags of a world table entry
     * (Game/CameraRender.cpp passes its own flags and no world). */
    void SetRenderState(u32 flags, RpWorld *world);
    /* Renders world table entry index into camera: model index of each loaded part whose block
     * TBlockManage counts as inside (the collision worlds instead when m_showCollision is set),
     * then the entry's own world when it has clumps. Requires lbl_8051CE88[0]; does nothing when
     * index has bit 0x200 set. */
    void Render(RwCamera *camera, int index);

    /* Inline helpers, defined in Game/LandManager.cpp. Apart from FreeBlockDict they do not use
     * the object. */
    /* The first free part, or null. */
    inline UnkBlockPart_8003A540 *FindFreePart();
    /* The task that world table entry index's display task is created under. */
    inline Task *GetDispParent(int index);
    /* The two digits after "_TEX" in name, or 0 when name does not contain it. */
    inline int GetTexIndex(const char *name);
    /* The cached dictionary index, or null when index is not in 1 to 9. */
    inline RwTexDictionary *GetTexDict(int index);
    /* The number of models that use cached dictionary index (index is not checked). */
    inline s32 GetTexRefCount(int index);
    /* Stores dict as cached dictionary index (index is not checked). */
    inline void SetTexDict(int index, RwTexDictionary *dict);
    /* Counts one more model that uses cached dictionary index (index is not checked). */
    inline void AddTexRef(int index);
    /* Counts one model fewer that uses cached dictionary index and destroys the dictionary when
     * no model uses it any more (index is not checked). */
    inline void ReleaseTexDict(int index);
    /* Destroys the block textures, if any. */
    inline void FreeBlockDict();

    /* 0x0000 */ UnkBlockPart_8003A540 m_parts[32];
    /* Not accessed by any recovered function. */
    /* 0x1800 */ u8 field_0x1800[0x1804 - 0x1800];
    /* The dictionary that LoadBlockTextures loads, which models without a cached dictionary use
     * (member name inferred). */
    /* 0x1804 */ RwTexDictionary *m_blockDict;
    /* Render draws the parts' collision worlds instead of their models, and not the table's
     * worlds, while it is set. Only the constructor and LandDispManager::CreateAll write it
     * (member name inferred). */
    /* 0x1808 */ bool m_showCollision;
    /* TFogSet sets it to 1 when it applies a fog colour and clears it when no fog applies and
     * when it is constructed or destroyed; SetRenderState passes it as the fog enable state for
     * flag 0x4. */
    /* 0x1809 */ u8 field_0x1809;
    /* TPauseManager sets it when the pause opens and clears it when the pause ends; the
     * constructor sets it (meaning unknown). */
    /* 0x180A */ u8 field_0x180A;
    /* 0x180B */ u8 field_0x180B;
    /* The constructor sets -7.0f and the stage initialization stores a value; no recovered
     * function reads it. */
    /* 0x180C */ f32 field_0x180C;
    /* Set to 1 by StageAction::EndAction::EndAction and StageAction::GoalAction; CreatePart
     * creates no part while it is set, and LandDispManager::CreateAll clears it. */
    /* 0x1810 */ u8 field_0x1810;
    /* 0x1811 */ u8 field_0x1811[0x1818 - 0x1811];

    /* Ten cached texture dictionaries; GetTexDict accepts indices 1 to 9 (member name
     * inferred). */
    static UnkTexDictRef_80573220 s_texDicts[10];

  private:
    /* Reconstruction safeguard: copying is not recovered. */
    UnkManager_8003A840(const UnkManager_8003A840 &);
    UnkManager_8003A840 &operator=(const UnkManager_8003A840 &);
};
/* The size of the instance in Game/TBlockManage.cpp's .bss. */
CHECK_SIZEOF(UnkManager_8003A840, 0x1818);
CHECK_OFFSETOF(UnkManager_8003A840, m_blockDict, 0x1804);
CHECK_OFFSETOF(UnkManager_8003A840, field_0x180C, 0x180C);
CHECK_OFFSETOF(UnkManager_8003A840, field_0x1810, 0x1810);

/* LandDispManager (class name from RTTI): the task of world table entry m_index, which renders
 * that entry every frame. */
class LandDispManager : public Task, public HandleUser {
  public:
    /* Names the task after the entry, registers its handle and stores it in the entry. */
    LandDispManager(Task *parent, int index);
    virtual ~LandDispManager();
    virtual void Update(float dt);

    /* Clears the land manager's field_0x1810, m_showCollision and field_0x1809 and creates the
     * task of each world table entry, keeping their handles (name inferred). */
    static void CreateAll();
    /* Finishes the tasks of those handles that still exist (name inferred). */
    static void FinishAll();

    /* The world table entry (member name inferred). */
    /* 0x30 */ s32 m_index;
};
CHECK_SIZEOF(LandDispManager, 0x38);

/* LandALoadMananger (class name from RTTI, spelt so there): the task that loads block m_block's
 * archive into m_part. Update steps through m_state: it reads the archive, the cached texture
 * dictionaries its entries name, the models of the world table's tags and the collision world.
 * Member names are inferred. */
class LandALoadMananger : public Task {
  public:
    /* Registers the task with UnkManager_80014B90 under the name "LandALoadManager". */
    LandALoadMananger(Task *parent, const char *name, int block, UnkBlockPart_8003A540 *part);
    virtual ~LandALoadMananger();
    virtual void Update(float dt);

    /* Starts loading model i of part from the first entry of file, from entry 2 on, whose name
     * contains the tag of world table entry i, and returns whether it started any. Stores block in
     * the part. */
    bool LoadModels(UnkBlockPart_8003A540 *part, UnkFile_8004CFB0 *file, int block);
    /* Starts loading the collision world of the first entry of file, from entry 2 on, whose name
     * contains "_COLI" and returns true; without one, marks the part loaded and returns false. */
    inline bool LoadCollision(UnkFile_8004CFB0 *file);

    /* The block's name, of which the archive names are made. */
    /* 0x28 */ char m_blockName[0x40];
    /* The block's archive: "<name>/<name>_<block>.one". */
    /* 0x68 */ char m_path[0x40];
    /* 0xA8 */ UnkBlockPart_8003A540 *m_part;
    /* 0xAC */ UnkFile_8004CFB0 *m_file;
    /* The archive of the cached dictionary being loaded. */
    /* 0xB0 */ UnkFile_8004CFB0 *m_texFile;
    /* 0xB4 */ s32 m_state;
    /* The entry of m_file whose cached dictionary is checked next (from 2). */
    /* 0xB8 */ s32 m_entry;
    /* 0xBC */ s32 m_texIndex;
    /* 0xC0 */ s32 m_block;
    /* Set for each model whose world is still loading. */
    /* 0xC4 */ bool m_pending[15];
};
CHECK_OFFSETOF(LandALoadMananger, m_part, 0xA8);
CHECK_OFFSETOF(LandALoadMananger, m_pending, 0xC4);
CHECK_SIZEOF(LandALoadMananger, 0xD8);

/* An entry of the world table (member names inferred). The original table has fifteen records
 * with a 0x18 stride. */
struct UnkWorldEntry_8051D208 {
    /* The tag that the names of the archive entries of the entry's models contain ("_N_", ...). */
    /* 0x00 */ const char *tag;
    /* The name of the entry's LandDispManager. */
    /* 0x04 */ const char *taskName;
    /* The flags that Render passes to SetRenderState. */
    /* 0x08 */ u32 renderFlags;
    /* The level of fn_80046178's object that the LandDispManager is created under. */
    /* 0x0C */ s32 layer;
    /* 0x10 */ RpWorld *world;
    /* 0x14 */ LandDispManager *disp;
};
CHECK_SIZEOF(UnkWorldEntry_8051D208, 0x18);

extern UnkWorldEntry_8051D208 lbl_8051D208[15];

/* The pointer fn_8003A840 caches (placeholder name; defined with the data of an earlier file, USA
 * (GUPE8P) 0x805EDFBC). */
extern UnkManager_8003A840 *lbl_805EDFBC;

extern "C" {
/* Returns the manager, which CreateStatic<UnkManager_8003A840>::Create (Game/Singleton.h)
 * constructs on the first call. */
UnkManager_8003A840 *fn_8003A840(void);
/* The original getter does not inspect the manager argument or bound the index. */
inline RpWorld *fn_800593D0(UnkManager_8003A840 *, int index) {
    return lbl_8051D208[index].world;
}
/* Returns the LandDispManager of entry index. Inferred inline helper (name inferred): the
 * StageManager start step calls fn_8003A840, drops the result and reads the disp of entry 0, the
 * same shape as fn_800593D0; no out-of-line copy is known. */
inline LandDispManager *GetLandDisp(UnkManager_8003A840 *, int index) {
    return lbl_8051D208[index].disp;
}
}

#endif
