#ifndef GAME_FN_8003A840_H
#define GAME_FN_8003A840_H

#include "Game/HandleUser.h"
#include "Game/Singleton.h"
#include "Game/Task.h"
#include "Game/fn_80169350.h"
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

/* The state of a block's part (names inferred). An enumeration: the PS2 release (SLUS-21261) keeps
 * it in one byte (0x45DA04). LandALoadMananger moves it on while it loads the part. */
enum UnkBlockPartState_8003A540 {
    BLOCK_PART_FREE,
    /* The loading task exists. */
    BLOCK_PART_CREATED,
    /* The archive and the models are loading. */
    BLOCK_PART_LOADING_MODELS,
    /* No recovered function stores it; TBlockManage::fn_8003A4C0 counts it as loading. */
    BLOCK_PART_STATE_3,
    /* The last model is loaded, the collision world is not. */
    BLOCK_PART_LOADING_COLLISION,
    BLOCK_PART_LOADED
};

/* A block's part as UnkManager_8003A840::CreatePart creates it (placeholder name). */
struct UnkBlockPart_8003A540 {
    /* 0x00 */ UnkBlockPartState_8003A540 m_state;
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

/* An entry of the world table (member names inferred). The original table has fifteen records
 * with a 0x18 stride. */
struct UnkWorldEntry_8051D208 {
    /* The tag that the names of the archive entries of the entry's models contain ("_N_", ...). */
    /* 0x00 */ const char *tag;
    /* The name of the entry's LandDispManager. */
    /* 0x04 */ const char *taskName;
    /* The flags that Render passes to SetRenderState. */
    /* 0x08 */ u32 renderFlags;
    /* The level of UnkLayerManager_80046178 that the LandDispManager is created under. */
    /* 0x0C */ s32 layer;
    /* 0x10 */ RpWorld *world;
    /* 0x14 */ LandDispManager *disp;
};
CHECK_SIZEOF(UnkWorldEntry_8051D208, 0x18);

/* The land manager (placeholder name after its accessor, USA (GUPE8P) 0x8003A840; it has no RTTI,
 * and its methods are in the file that the original's diagnostics call LandManager.cpp). It loads
 * the parts of a stage's blocks and renders their worlds and the fifteen worlds of s_worldTable.
 * Method names are inferred. */
class UnkManager_8003A840 : public Sonicteam::System::Singleton<UnkManager_8003A840> {
  public:
    /* Out of line (USA (GUPE8P) 0x800475F0 and 0x800474B4). */
    UnkManager_8003A840();
    ~UnkManager_8003A840();

    /* Returns null when field_0x1810 is set or no part is free. Otherwise clears the first free
     * part and creates a LandALoadMananger that loads block's archive, named after data, into it,
     * then returns the part. block is not checked. It is s32: TBlockManage::fn_8003A6B4 passes
     * the value that it has converted for the array index (USA (GUPE8P) 0x8003A744); for an int
     * the compiler would convert the index again. */
    UnkBlockPart_8003A540 *CreatePart(UnkBlockFile_8003AB68 *data, s32 block);
    /* Frees a loaded part (BLOCK_PART_LOADED): finishes the objects of its models' handles,
     * destroys their worlds and the collision world, releases their texture dictionaries and frees
     * the part. Parts in other states are left as they are. */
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

    /* The world of world table entry index, which is not checked (USA (GUPE8P) 0x800593D0; name
     * inferred). */
    RpWorld *GetWorld(int index) {
        return s_worldTable[index].world;
    }

    /* Small functions of Game/LandManager.cpp. The compiler expands them at every call, so the
     * game has no copies of them (the PS2 release (SLUS-21261) has one of LoadTexDict, at
     * 0x469050). */
    /* Destroys the worlds of the world table. */
    void DestroyWorlds();
    /* Loads the dictionary that LoadBlockTextures describes and returns it, or null. */
    RwTexDictionary *LoadTexDict(const char *path, const char *dictName);
    /* Destroys the block textures, if any. */
    void FreeBlockDict();
    /* Counts one model fewer that uses cached dictionary index and destroys the dictionary when
     * no model uses it any more (index is not checked). */
    void ReleaseTexDict(int index);
    /* The two digits after "_TEX" in name, or 0 when name does not contain it. */
    int GetTexIndex(const char *name);
    /* The cached dictionary index, or null when index is not in 1 to 9. */
    RwTexDictionary *GetTexDict(int index);
    /* The number of models that use cached dictionary index (index is not checked). */
    s32 GetTexRefCount(int index);
    /* Stores dict as cached dictionary index (index is not checked). */
    void SetTexDict(int index, RwTexDictionary *dict);
    /* Counts one more model that uses cached dictionary index (index is not checked). */
    void AddTexRef(int index);
    /* The first free part, or null. */
    UnkBlockPart_8003A540 *FindFreePart();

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

    /* The world table, at 0x8051D208 in the USA release (name inferred). It is a static member by
     * inference: CreateAll, fn_8016F9E0 and the StageManager's start step call Instance, do not
     * use the pointer and read an entry, which is what reading a static member through the
     * instance compiles to. */
    static UnkWorldEntry_8051D208 s_worldTable[15];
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
    LandDispManager(Task *parent, WorldIndex index);
    virtual ~LandDispManager();
    virtual void Update(float dt);

    /* Clears the land manager's field_0x1810, m_showCollision and field_0x1809 and creates the
     * task of each world table entry, keeping their handles (name inferred). */
    static void CreateAll();
    /* Finishes the tasks of those handles that still exist (name inferred). */
    static void FinishAll();

    /* The world table entry (member name inferred). */
    /* 0x30 */ WorldIndex m_index;
};
CHECK_SIZEOF(LandDispManager, 0x38);

/* LandALoadMananger (class name from RTTI, spelt so there): the task that loads block m_block's
 * archive into m_part. Update steps through m_state: it reads the archive, the cached texture
 * dictionaries its entries name, the models of the world table's tags and the collision world.
 * Member names are inferred. */
class LandALoadMananger : public Task {
  public:
    /* The states (names inferred). An enumeration: the PS2 release (SLUS-21261) keeps m_state in
     * one byte (0x468A54). The three LOADING states wait for a callback. */
    enum State {
        STATE_FINISHED,
        /* Goes on with READ_ARCHIVE at once. */
        STATE_START,
        /* Looks up the cached dictionary of each entry of the archive. */
        STATE_CHECK_TEXTURES,
        /* Waits for a dictionary's archive, then starts loading the dictionary. */
        STATE_READING_TEXTURES,
        STATE_LOADING_TEXTURES,
        /* Frees the dictionary's archive and goes back to CHECK_TEXTURES. */
        STATE_FREE_TEXTURE_FILE,
        STATE_READ_ARCHIVE,
        STATE_READING_ARCHIVE,
        STATE_START_MODELS,
        STATE_LOADING_MODELS,
        STATE_START_COLLISION,
        STATE_LOADING_COLLISION,
        /* Finishes the task. */
        STATE_DONE
    };

    /* Registers the task with UnkManager_80014B90 under the name "LandALoadManager". */
    LandALoadMananger(Task *parent, const char *name, int block, UnkBlockPart_8003A540 *part);
    virtual ~LandALoadMananger();
    virtual void Update(float dt);

    /* Starts loading model i of part from the first entry of file, from entry 2 on, whose name
     * contains the tag of world table entry i, and returns whether it started any. Stores block in
     * the part. */
    bool LoadModels(UnkBlockPart_8003A540 *part, UnkFile_8004CFB0 *file, int block);
    /* Starts loading the collision world of the first entry of file, from entry 2 on, whose name
     * contains "_COLI" and returns true; without one, marks the part loaded and returns false.
     * The compiler expands it in Update. */
    bool LoadCollision(UnkFile_8004CFB0 *file);

    /* The block's name, of which the archive names are made. */
    /* 0x28 */ char m_blockName[0x40];
    /* The block's archive: "<name>/<name>_<block>.one". */
    /* 0x68 */ char m_path[0x40];
    /* 0xA8 */ UnkBlockPart_8003A540 *m_part;
    /* 0xAC */ UnkFile_8004CFB0 *m_file;
    /* The archive of the cached dictionary being loaded. */
    /* 0xB0 */ UnkFile_8004CFB0 *m_texFile;
    /* 0xB4 */ State m_state;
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

#endif
