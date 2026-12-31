#ifndef GAME_SYSTEM_LANDMANAGER_H
#define GAME_SYSTEM_LANDMANAGER_H

#include "Game/System/HandleUser.h"
#include "Game/System/RenderLevel.h"
#include "Game/System/Singleton.h"
#include "Game/System/Task.h"
#include "Game/System/WorldIndex.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpWorld;
struct RwCamera;
struct RwTexDictionary;
struct BlockFile;
class TOneFile;
class LandDispManager;

/* One of the 15 worlds that draw a block; the i-th one belongs to the i-th entry of the world
 * table. The names of this record and its members and of those that follow are inferred. */
struct BlockModel {
    /* 0x0 */ RpWorld *world;
    /* The cached texture dictionary that the world uses, or 0 when it uses the textures that all
     * blocks share. It is the number behind "_TEX" in the name of the world's file. */
    /* 0x4 */ s32 texIndex;
    /* The handle that TTextureChangeManager::CreateTextureChangeForWorld returned for the world. */
    /* 0x8 */ Handle handle;
};
CHECK_SIZEOF(BlockModel, 0xC);

/* How far a block is loaded; LandALoadMananger moves it on. An enumeration: the PS2 release
 * (SLUS-21261) keeps it in one byte (0x45DA04). */
enum BlockPartState {
    BLOCK_PART_FREE,
    /* The loading task exists. */
    BLOCK_PART_CREATED,
    /* The archive and the models are loading. */
    BLOCK_PART_LOADING_MODELS,
    /* Nothing stores it, but TBlockManage::IsLoading counts it as loading. */
    BLOCK_PART_STATE_3,
    /* The last model is loaded, the collision world is not. */
    BLOCK_PART_LOADING_COLLISION,
    BLOCK_PART_LOADED
};

/* The worlds of a loaded block. The LandManager has room for 32 blocks. */
struct BlockPart {
    /* 0x00 */ BlockPartState state;
    /* By world table entry. */
    /* 0x04 */ BlockModel models[WORLD_COUNT];
    /* What the collision queries of CollisionManager.cpp use, from the file whose name
     * contains "_COLI". */
    /* 0xB8 */ RpWorld *collisionWorld;
    /* The number of the block. */
    /* 0xBC */ s32 block;
};
CHECK_SIZEOF(BlockPart, 0xC0);

/* The land manager loads the blocks of a stage's land for TBlockManage and draws them. The class
 * has no RTTI. Its name is inferred from the name of its source file, which the original passes to
 * the destroy functions; the names of its functions and members are inferred too. */
class LandManager : public Sonicteam::System::Singleton<LandManager> {
  public:
    /* The number of blocks that can be loaded at once. */
    enum { PART_MAX = 32 };
    /* The number of cached texture dictionaries with number 0, which stands for none. */
    enum { TEX_DICT_MAX = 10 };

    /* A texture dictionary that the worlds of several blocks use, and the number of those
     * worlds. */
    struct CachedTexDict {
        /* 0x0 */ s32 count;
        /* 0x4 */ RwTexDictionary *dict;
    };

    /* The worlds are sorted by how they are drawn: an entry stands for one way of drawing. */
    struct WorldEntry {
        /* 0x00 */ const char *tag;      /* part of the names of the entry's files: "_N_", ... */
        /* 0x04 */ const char *taskName; /* the name of the entry's LandDispManager */
        /* 0x08 */ u32 renderFlags;      /* RenderStateFlag */
        /* 0x0C */ RenderLevel level;    /* the level in which the entry's task draws */
        /* 0x10 */ RpWorld *world; /* a world without land, for the clumps that are added to it */
        /* 0x14 */ LandDispManager *disp;
    };

    LandManager();
    ~LandManager();

    /* Returns null when m_loadingStopped is set or no part is free. Otherwise clears the first free
     * part and creates a LandALoadMananger that loads the archive of file's block into it, then
     * returns the part. block is not checked. It is s32: TBlockManage::UpdateParts passes the
     * value that it has converted for the array index (USA (GUPE8P) 0x8003A744); for an int the
     * compiler would convert the index again. */
    BlockPart *CreatePart(BlockFile *file, s32 block);
    /* Frees a loaded part (BLOCK_PART_LOADED): finishes the objects of its models' handles,
     * destroys their worlds and the collision world, releases their texture dictionaries and frees
     * the part. Parts in other states are left as they are. */
    void FreePart(BlockPart *part);
    /* Frees every part, then the block textures. */
    void FreeAll();
    /* Replaces the block textures with the dictionary of the archive at path: the entry called
     * dictName, or without a name the first of entries 2 to 14 whose name contains ".TXD".
     * Returns whether a dictionary was loaded. */
    bool LoadBlockTextures(const char *path, const char *dictName);
    /* Creates an empty world for each world table entry. */
    void CreateWorlds();
    /* Sets the world's lighting and the render states for flags (RenderStateFlag). Without a world
     * it sets only the states. */
    void SetRenderState(u32 flags, RpWorld *world);
    /* Draws the models of world table entry index of all loaded blocks that contain the position
     * in the block manager's current row, then the entry's own world when it has clumps. While
     * m_showCollision is set, it draws the collision worlds of these blocks and nothing else. Does
     * nothing when there is no block manager or when index has bit 0x200 set. */
    void Render(RwCamera *camera, WorldIndex index);

    /* The world of world table entry index, which is not checked (USA (GUPE8P) 0x800593D0). */
    RpWorld *GetWorld(WorldIndex index) {
        return s_worldTable[index].world;
    }

    /* Matching workaround: these six are inferred inline members (names inferred). The PS2 release
     * (SLUS-21261) calls Instance() where they are used (see Singleton.h):
     * LandDispManager::CreateAll (0x4682EC, 0x4682F4 and 0x46839C), LandDispManager::Update
     * (0x468420), TPauseManager::CloseMenu (0x2CE7EC) and StageManager::stageInitialize (0x2FB3C0),
     * among others. In CreateAll the GameCube releases show it too: they load each stored 0 behind
     * the call (USA (GUPE8P) 0x800460A8, 0x800460B4 and 0x8004614C), where this compiler loads it
     * before the call for a store like LandManager::Instance()->m_loadingStopped = false. Revisit
     * when a release with a copy turns up. */
    void SetShowCollision(bool show) {
        m_showCollision = show;
    }
    void SetFogEnabled(bool enabled) {
        m_fogEnabled = enabled;
    }
    void SetField0x180A(bool value) {
        field_0x180A = value;
    }
    void SetMipmapK(float k) {
        m_mipmapK = k;
    }
    /* The task of the first world calls it before it draws. It does nothing in any known release:
     * the E3 2005 prototype (G9SJ8P), which expands the accessor, does not use the object there
     * either (0x8005CAD0). What it was for is not known. */
    void BeginRender() {}
    void SetLoadingStopped(bool stopped) {
        m_loadingStopped = stopped;
    }

    /* Small functions of LandManager.cpp. The compiler expands them at every call, so the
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
    BlockPart *FindFreePart();

    /* 0x0000 */ BlockPart m_parts[PART_MAX];
    /* Not accessed by any recovered function. */
    /* 0x1800 */ u8 field_0x1800[0x1804 - 0x1800];
    /* The textures that all blocks share, from LoadBlockTextures. */
    /* 0x1804 */ RwTexDictionary *m_blockDict;
    /* See Render. The constructor and LandDispManager::CreateAll clear it, and nothing sets it. */
    /* 0x1808 */ bool m_showCollision;
    /* TFogSet sets it when it applies a fog colour and clears it when no fog applies and when it
     * is constructed or destroyed. SetRenderState passes it as the fog enable state. */
    /* 0x1809 */ bool m_fogEnabled;
    /* The constructor sets it, TPauseManager sets it when the pause opens and clears it when the
     * pause ends. Nothing reads it, in the PS2 release either (meaning unknown). */
    /* 0x180A */ bool field_0x180A;
    /* 0x180B */ u8 field_0x180B;
    /* The K value of the block textures' mipmaps, from the stage's settings. Only the PS2 release
     * uses it: it passes the value with the block textures to its texture manager (0x469160). */
    /* 0x180C */ f32 m_mipmapK;
    /* While it is set, CreatePart creates no part. StageAction::EndAction and
     * StageAction::GoalAction set it, and LandDispManager::CreateAll clears it. */
    /* 0x1810 */ bool m_loadingStopped;
    /* 0x1811 */ u8 field_0x1811[0x1818 - 0x1811];

    /* The world table, at 0x8051D208 in the USA release (name inferred). It is a static member by
     * inference: CreateAll, TPjsEventActionModelMotion::SetWorldIndex and the StageManager's start
     * step call Instance, do not use the pointer and read an entry, which is what reading a static
     * member through the instance compiles to. */
    static WorldEntry s_worldTable[WORLD_COUNT];
    /* The cached texture dictionaries; index 0 stands for none. */
    static CachedTexDict s_texDicts[TEX_DICT_MAX];

  private:
    /* Reconstruction safeguard: copying is not recovered. */
    LandManager(const LandManager &);
    LandManager &operator=(const LandManager &);
};
/* The size of the instance in TBlockManage.cpp's .bss. */
CHECK_SIZEOF(LandManager, 0x1818);
CHECK_OFFSETOF(LandManager, m_blockDict, 0x1804);
CHECK_OFFSETOF(LandManager, m_mipmapK, 0x180C);
CHECK_OFFSETOF(LandManager, m_loadingStopped, 0x1810);
CHECK_SIZEOF(LandManager::CachedTexDict, 0x8);
CHECK_SIZEOF(LandManager::WorldEntry, 0x18);

/* LandDispManager (class name from RTTI): the task of world table entry m_index, which renders
 * that entry every frame. */
class LandDispManager : public Task, public HandleUser {
  public:
    /* Names the task after the entry, registers its handle and stores it in the entry. */
    LandDispManager(Task *parent, WorldIndex index);
    virtual ~LandDispManager();
    virtual void Update(float dt);

    /* Clears the land manager's m_loadingStopped, m_showCollision and m_fogEnabled and creates the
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

    /* Registers the task with InitManager under the name "LandALoadManager". */
    LandALoadMananger(Task *parent, const char *name, int block, BlockPart *part);
    virtual ~LandALoadMananger();
    virtual void Update(float dt);

    /* Starts loading model i of part from the first entry of file, from entry 2 on, whose name
     * contains the tag of world table entry i, and returns whether it started any. Stores block in
     * the part. */
    bool LoadModels(BlockPart *part, TOneFile *file, int block);
    /* Starts loading the collision world of the first entry of file, from entry 2 on, whose name
     * contains "_COLI" and returns true; without one, marks the part loaded and returns false.
     * The compiler expands it in Update. */
    bool LoadCollision(TOneFile *file);

    /* The block's name, of which the archive names are made. */
    /* 0x28 */ char m_blockName[0x40];
    /* The block's archive: "<name>/<name>_<block>.one". */
    /* 0x68 */ char m_path[0x40];
    /* 0xA8 */ BlockPart *m_part;
    /* 0xAC */ TOneFile *m_file;
    /* The archive of the cached dictionary being loaded. */
    /* 0xB0 */ TOneFile *m_texFile;
    /* 0xB4 */ State m_state;
    /* The entry of m_file whose cached dictionary is checked next (from 2). */
    /* 0xB8 */ s32 m_entry;
    /* 0xBC */ s32 m_texIndex;
    /* 0xC0 */ s32 m_block;
    /* Set for each model whose world is still loading. */
    /* 0xC4 */ bool m_pending[WORLD_COUNT];
};
CHECK_OFFSETOF(LandALoadMananger, m_part, 0xA8);
CHECK_OFFSETOF(LandALoadMananger, m_pending, 0xC4);
CHECK_SIZEOF(LandALoadMananger, 0xD8);

#endif
