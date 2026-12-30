/* The land manager and its tasks: LandALoadMananger loads a block's archive into a part, and
 * LandDispManager renders a world table entry every frame. The file name comes from the __FILE__
 * string that the destroy calls pass. Functions are defined in reverse address order because the
 * compiler emits them in reverse definition order.
 *
 * The object also holds weak copies that the link takes from other files (HandleUser's vtable, and
 * the instances and guards of other files' singletons), and the destructor records that those
 * singletons' Instance copies use. */
#include "Game/LandManager.h"
#include "Game/CreateEmptyWorld.h"
#include "Game/Render.h"
#include "Game/TBlockManage.h"
#include "Game/TDestroyManager.h"
#include "Game/TOneFile.h"
#include "Game/GameState.h"
#include "Game/TTextureChangeManager.h"
#include "Game/InitManager.h"
#include "Game/TextureManager.h"
#include "Game/CLIGHT.h"
#include "Game/CameraScreenManager.h"
#include "Game/ClumpUtility.h"
#include "Game/TaskManager.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstdio>
#include <dolphin/gx/GXEnum.h>
#include <cstring>
#include <cstdint>

using SonicteamUSA::System::Camera::CameraScreenManager;

LandManager::WorldEntry LandManager::s_worldTable[WORLD_COUNT] = {
    {"_N_", "LandDispManager_N", RENDER_STATE_OPEQ | RENDER_STATE_LINEAR_FILTER,
     RenderLevel_OpeqWorld, NULL, NULL},
    {"_D_", "LandDispManager_D", RENDER_STATE_OPEQ | RENDER_STATE_LINEAR_FILTER,
     RenderLevel_OpeqWorld, NULL, NULL},
    {"_OS_", "LandDispManager_OS",
     RENDER_STATE_OPEQ | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_FOG, RenderLevel_OpeqWorld, NULL,
     NULL},
    {"_OSL_", "LandDispManager_OSL",
     RENDER_STATE_OPEQ | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_FOG | RENDER_STATE_LIGHT,
     RenderLevel_OpeqWorld, NULL, NULL},
    {"_O_", "LandDispManager_O", RENDER_STATE_OPEQ | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_FOG,
     RenderLevel_OpeqWorld, NULL, NULL},
    {"_OW_", "LandDispManager_OW",
     RENDER_STATE_OPEQ | RENDER_STATE_NO_CULL | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_FOG,
     RenderLevel_OpeqWorld, NULL, NULL},
    {"_OL_", "LandDispManager_OL",
     RENDER_STATE_OPEQ | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_FOG | RENDER_STATE_LIGHT,
     RenderLevel_OpeqWorld, NULL, NULL},
    {"_P_", "LandDispManager_P", RENDER_STATE_PUNCH | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_FOG,
     RenderLevel_OpeqWorld, NULL, NULL},
    {"_AF_", "LandDispManager_AF",
     RENDER_STATE_TRANS | RENDER_STATE_NO_CULL | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_FOG,
     RenderLevel_TransWorld, NULL, NULL},
    {"_A_", "LandDispManager_A",
     RENDER_STATE_TRANS | RENDER_STATE_NO_CULL | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_FOG,
     RenderLevel_TransWorld, NULL, NULL},
    {"_AL_", "LandDispManager_AL",
     RENDER_STATE_TRANS | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_FOG | RENDER_STATE_LIGHT,
     RenderLevel_TransWorld, NULL, NULL},
    {"_K_", "LandDispManager_K",
     RENDER_STATE_ADD | RENDER_STATE_NO_CULL | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_FOG,
     RenderLevel_AddWorld, NULL, NULL},
    {"_M_", "LandDispManager_M",
     RENDER_STATE_INVERT | RENDER_STATE_NO_CULL | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_FOG,
     RenderLevel_AddWorld, NULL, NULL},
    {"_G_", "LandDispManager_G",
     RENDER_STATE_ADD | RENDER_STATE_NO_CULL | RENDER_STATE_LINEAR_FILTER, RenderLevel_GlareWorld,
     NULL, NULL},
    {"_GL_", "LandDispManager_GL",
     RENDER_STATE_ADD | RENDER_STATE_NO_CULL | RENDER_STATE_LINEAR_FILTER | RENDER_STATE_LIGHT,
     RenderLevel_GlareWorld, NULL, NULL},
};

/* Defined in this file: it lies in the file's .sdata2, after the world table's tags. That the
 * constructor initialises m_mipmapK from it is inferred from the value; the compiler gives the
 * constructor its own copy of the literal either way. */
const float g_defaultMipmapK = -7.0f;

/* The name LandALoadMananger gives its tasks (variable name inferred). */
static const char *s_loadName = "LandALoadMananger";

LandManager::CachedTexDict LandManager::s_texDicts[TEX_DICT_MAX];

/* The handles of the LandDispManager tasks, by world table entry (variable name inferred). */
static Handle s_dispHandles[WORLD_COUNT];

/* What LoadModels passes to OnModelLoaded for each model it starts loading (name and member
 * names inferred). */
struct ModelRequest {
    /* 0x0 */ LandALoadMananger *task;
    /* 0x4 */ BlockPart *part;
    /* 0x8 */ s32 index;
};
CHECK_SIZEOF(ModelRequest, 0xC);

/* The loader callbacks of LandALoadMananger (names inferred). */
static void OnTexDictLoaded(void *result, void *user);
static void OnCollisionLoaded(void *result, void *user);
static void OnModelLoaded(void *result, void *user);

LandManager::LandManager()
    : m_blockDict(NULL), m_mipmapK(g_defaultMipmapK), m_loadingStopped(false) {
    memset(m_parts, 0, sizeof(m_parts));
    memset(s_texDicts, 0, sizeof(s_texDicts));
    CreateWorlds();
    m_showCollision = false;
    field_0x180A = true;
}

LandManager::~LandManager() {
    DestroyWorlds();
    FreeAll();
}

/* The destroy functions take the file and line of their caller for their diagnostics. The lines
 * passed below are the ones the original's __LINE__ gave (USA (GUPE8P) 0x800473EC, 0x80047484,
 * 0x80047450 and 0x80047358), which also show that FreeBlockDict and ReleaseTexDict stood far
 * behind this function; this file's layout does not reproduce the original's. */
void LandManager::FreePart(BlockPart *part) {
    if (part->state == BLOCK_PART_LOADED) {
        for (int i = 0; i < WORLD_COUNT; i++) {
            BlockModel *model = &part->models[i];
            if (FindHandleUser(model->handle) != NULL) {
                TTextureChangeManagerSingleton::Instance()->FinishTextureChange(model->handle);
            }
            if (model->world != NULL) {
                TDestroyManager::DestroyWorld(model->world, __FILE__, 300);
                model->world = NULL;
            }
            if (model->texIndex != 0) {
                ReleaseTexDict(model->texIndex);
            }
        }
        if (part->collisionWorld != NULL) {
            TDestroyManager::DestroyWorld(part->collisionWorld, __FILE__, 313);
            part->collisionWorld = NULL;
        }
        part->state = BLOCK_PART_FREE;
    }
}

void LandManager::FreeAll() {
    for (int i = 0; i < PART_MAX; i++) {
        FreePart(&m_parts[i]);
    }
    FreeBlockDict();
}

void LandManager::Render(RwCamera *camera, WorldIndex index) {
    if (index & 0x200) {
        return;
    }
    TBlockManage *const blockManager = TBlockManage::s_instances[0];
    if (blockManager == NULL) {
        return;
    }
    for (int i = 0; i < PART_MAX; i++) {
        BlockPart *part = &m_parts[i];
        RpWorld *world;
        /* Matching workaround: compared with false because MWCC swaps the arms of an if/else
         * whose condition is a logical not, which would put the collision world first; the
         * original tests the flag (USA (GUPE8P) 0x800471E4) and falls through to the model's. */
        if (m_showCollision == false) {
            world = part->models[index].world;
        } else {
            world = part->collisionWorld;
        }
        if (part->state == BLOCK_PART_LOADED && world != NULL &&
            blockManager->IsInside(part->block, TBlockManage::INSIDE_CURRENT_ROW)) {
            RpWorldAddCamera(world, camera);
            RwCameraBeginUpdate(camera);
            SetRenderState(s_worldTable[index].renderFlags, world);
            RpWorldRender(world);
            RwCameraEndUpdate(camera);
            RpWorldRemoveCamera(world, camera);
        }
    }
    if (!m_showCollision) {
        RpWorld *world = GetWorld(index);
        if (world != NULL && world->numClumpsInWorld > 0) {
            RpWorldAddCamera(world, camera);
            RwCameraBeginUpdate(camera);
            SetRenderState(s_worldTable[index].renderFlags, world);
            RpWorldRender(world);
            RwCameraEndUpdate(camera);
            RpWorldRemoveCamera(world, camera);
        }
    }
}

/* RENDER_STATE_LIGHT sets rpWORLDNORMALS and rpWORLDLIGHT and passes the world to
 * CLIGHT::ChangeWorld; without it the two flags are cleared and no world is passed. */
void LandManager::SetRenderState(u32 flags, RpWorld *world) {
    if (world != NULL) {
        RwUInt32 worldFlags = world->flags;
        if (flags & RENDER_STATE_LIGHT) {
            world->flags = worldFlags | rpWORLDNORMALS | rpWORLDLIGHT;
            CLIGHT::Instance()->ChangeWorld(world);
        } else {
            world->flags = worldFlags & ~(rpWORLDNORMALS | rpWORLDLIGHT);
            CLIGHT::Instance()->ChangeWorld(NULL);
        }
    }
    if (flags & RENDER_STATE_TRANS) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwGameCubeSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        _rwDlRenderStateSetZCompLoc(TRUE);
    } else if (flags & RENDER_STATE_ADD) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwGameCubeSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        _rwDlRenderStateSetZCompLoc(TRUE);
    } else if (flags & RENDER_STATE_INVERT) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVDESTCOLOR)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
        RwGameCubeSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        _rwDlRenderStateSetZCompLoc(TRUE);
    } else if (flags & RENDER_STATE_PUNCH) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwGameCubeSetAlphaCompare(GX_GREATER, 200, GX_AOP_AND, GX_ALWAYS, _RwDlStateCache.ref1);
        _rwDlRenderStateSetZCompLoc(FALSE);
    } else if (flags & RENDER_STATE_SPRITE) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwGameCubeSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        _rwDlRenderStateSetZCompLoc(TRUE);
    } else {
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwGameCubeSetAlphaCompare(GX_GREATER, 1, GX_AOP_AND, GX_ALWAYS, _RwDlStateCache.ref1);
        _rwDlRenderStateSetZCompLoc(FALSE);
    }
    if (flags & RENDER_STATE_LINEAR_FILTER) {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(rwFILTERLINEAR)));
    } else {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(rwFILTERNAFILTERMODE)));
    }
    if (flags & RENDER_STATE_NO_CULL) {
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
    } else {
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLBACK)));
    }
    if (flags & RENDER_STATE_FOG) {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(m_fogEnabled)));
    } else {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    }
}

void LandManager::CreateWorlds() {
    for (int i = 0; i < WORLD_COUNT; i++) {
        s_worldTable[i].world = CreateEmptyWorld();
    }
}

/* Matching workaround: an inferred function (name included), of which no copy is known. The
 * original has it expanded in the destructor (USA (GUPE8P) 0x800474D0 to 0x8004750C), like the
 * North American Xbox release (0x1BDB6), and copies the counter's zero into the table offset and
 * the null pointer that it stores. With the loop written out in the destructor, the counter gets a
 * zero of its own: of the destructor's 41 words, 7 or 8 differ with a for, while or do-while loop,
 * whatever the counter's type and the bound's form, or with the world in a local variable; 3 or 4
 * with a reference or a pointer to the world; 33 with a reference or a pointer to the entry; and 40
 * with a pointer that walks through the table. The function reads the table directly: with GetWorld
 * it would stay a call in the destructor. Revisit when a release with a copy turns up. */
void LandManager::DestroyWorlds() {
    for (int i = 0; i < WORLD_COUNT; i++) {
        if (s_worldTable[i].world != NULL) {
            RpWorldDestroy(s_worldTable[i].world);
            s_worldTable[i].world = NULL;
        }
    }
}

bool LandManager::LoadBlockTextures(const char *path, const char *dictName) {
    if (m_blockDict != NULL) {
        FreeBlockDict();
    }
    m_blockDict = LoadTexDict(path, dictName);
    TextureManagerSingleton::Instance()->ChangeTextureFilterMode(m_blockDict,
                                                                 rwFILTERLINEARMIPLINEAR);
    return m_blockDict != NULL;
}

RwTexDictionary *LandManager::LoadTexDict(const char *path, const char *dictName) {
    TOneFile *file = new TOneFile(path, NULL);
    if (file == NULL) {
        return NULL;
    }
    RwTexDictionary *dict = NULL;
    if (dictName != NULL) {
        dict = file->OneFileLoadTextureDictionay(file->CheckFileID(dictName), NULL, NULL);
    } else {
        for (int i = TOneFile::FIRST_FILE; i < 15; i++) {
            const OneFileEntry *entry = file->GetEntry(i);
            if (entry == NULL) {
                break;
            }
            if (strstr(entry->name, ".TXD") != NULL) {
                dict = file->OneFileLoadTextureDictionay(i, NULL, NULL);
                break;
            }
        }
    }
    delete file;
    return dict;
}

void LandManager::FreeBlockDict() {
    if (m_blockDict != NULL) {
        TDestroyManager::DestroyTexDictionary(m_blockDict, __FILE__, 785);
        m_blockDict = NULL;
    }
}

void LandManager::ReleaseTexDict(int index) {
    if (s_texDicts[index].count != 0) {
        s_texDicts[index].count--;
        if (s_texDicts[index].count == 0) {
            if (s_texDicts[index].dict != NULL) {
                TDestroyManager::DestroyTexDictionary(s_texDicts[index].dict, __FILE__, 803);
            }
            s_texDicts[index].dict = NULL;
        }
    }
}

int LandManager::GetTexIndex(const char *name) {
    const char *digits = strstr(name, "_TEX");
    if (digits != NULL) {
        digits += strlen("_TEX");
        return (digits[0] - '0') * 10 + (digits[1] - '0');
    }
    return 0;
}

RwTexDictionary *LandManager::GetTexDict(int index) {
    if (index > 0 && index < TEX_DICT_MAX) {
        return s_texDicts[index].dict;
    }
    return NULL;
}

s32 LandManager::GetTexRefCount(int index) {
    return s_texDicts[index].count;
}

void LandManager::SetTexDict(int index, RwTexDictionary *dict) {
    s_texDicts[index].dict = dict;
}

void LandManager::AddTexRef(int index) {
    s_texDicts[index].count++;
}

LandALoadMananger::LandALoadMananger(Task *parent, const char *name, int block, BlockPart *part)
    : Task(parent) {
    m_name = s_loadName;
    sprintf(m_path, "%s/%s_%02d.one", name, name, block);
    strcpy(m_blockName, name);
    m_part = part;
    m_state = STATE_START;
    m_part->state = BLOCK_PART_CREATED;
    m_file = NULL;
    m_texFile = NULL;
    m_entry = TOneFile::FIRST_FILE;
    m_texIndex = 0;
    m_block = block;
    InitManagerSingleton::Instance()->Register(this, 0, "LandALoadManager");
}

LandALoadMananger::~LandALoadMananger() {
    if (m_file != NULL) {
        delete m_file;
    }
    if (m_texFile != NULL) {
        delete m_texFile;
    }
    InitManagerSingleton::Instance()->Unregister(this);
}

/* The callbacks move the task on too: OnTexDictLoaded caches the dictionary and goes to
 * STATE_FREE_TEXTURE_FILE, OnModelLoaded goes to STATE_START_COLLISION with the last model, and
 * OnCollisionLoaded stores the collision world and goes to STATE_DONE. */
void LandALoadMananger::Update(float dt) {
    switch (m_state) {
    case STATE_START:
        m_state = STATE_READ_ARCHIVE;
    case STATE_READ_ARCHIVE:
        m_part->state = BLOCK_PART_LOADING_MODELS;
        m_file = new TOneFile(NULL, NULL);
        if (m_file != NULL) {
            if (m_file->LoadOneFileAsync(m_path, NULL, NULL, 0, 0)) {
                m_state = STATE_READING_ARCHIVE;
            } else {
                m_part->state = BLOCK_PART_LOADED;
                m_state = STATE_DONE;
            }
        } else {
            m_state = STATE_DONE;
        }
        break;
    case STATE_READING_ARCHIVE:
        if (m_file->Exist()) {
            m_state = STATE_CHECK_TEXTURES;
        }
        break;
    case STATE_CHECK_TEXTURES: {
        OneFileHeader *header = m_file->GetHeader();
        while (m_entry < header->entryCount + TOneFile::FIRST_FILE) {
            m_texIndex = LandManager::Instance()->GetTexIndex(m_file->GetEntry(m_entry)->name);
            m_entry++;
            if (m_texIndex != 0) {
                if (LandManager::Instance()->GetTexRefCount(m_texIndex) == 0) {
                    m_texFile = new TOneFile(NULL, NULL);
                    if (m_texFile != NULL) {
                        char path[0x40];
                        //! @bug The format takes the block's name twice, but only one name is
                        //! passed: the index fills the second %s and %02d reads a missing
                        //! argument.
                        sprintf(path, "%s/%s_TEX%02d.one", m_blockName, m_texIndex);
                        if (m_texFile->LoadOneFileAsync(path, NULL, NULL, 0, 0)) {
                            m_state = STATE_READING_TEXTURES;
                            return;
                        }
                        delete m_texFile;
                        m_texFile = NULL;
                    }
                } else {
                    LandManager::Instance()->AddTexRef(m_texIndex);
                }
            }
        }
        m_state = STATE_START_MODELS;
        break;
    }
    case STATE_READING_TEXTURES:
        if (m_texFile->Exist()) {
            if (LandManager::Instance()->GetTexDict(m_texIndex) == NULL) {
                m_texFile->OneFileLoadTextureDictionay(TOneFile::FIRST_FILE, OnTexDictLoaded, this);
            }
            m_state = STATE_LOADING_TEXTURES;
        }
        break;
    case STATE_FREE_TEXTURE_FILE:
        delete m_texFile;
        m_texFile = NULL;
        m_state = STATE_CHECK_TEXTURES;
        break;
    case STATE_START_MODELS:
        if (LoadModels(m_part, m_file, m_block)) {
            m_state = STATE_LOADING_MODELS;
        } else {
            m_state = STATE_START_COLLISION;
        }
        break;
    case STATE_START_COLLISION:
        if (LoadCollision(m_file)) {
            m_state = STATE_LOADING_COLLISION;
        } else {
            m_state = STATE_DONE;
        }
        break;
    case STATE_DONE:
        m_state = STATE_FINISHED;
        Finish();
        break;
    }
}

bool LandALoadMananger::LoadModels(BlockPart *part, TOneFile *file, int block) {
    bool started = false;
    memset(m_pending, 0, sizeof(m_pending));
    for (int i = 0; i < WORLD_COUNT; i++) {
        int index = file->SearchFileID(LandManager::s_worldTable[i].tag, TOneFile::FIRST_FILE);
        if (index > 0) {
            BlockModel *model = &part->models[i];
            model->texIndex = LandManager::Instance()->GetTexIndex(file->GetEntry(index)->name);
            int texIndex = model->texIndex;
            if (texIndex != 0) {
                RwTexDictionarySetCurrent(LandManager::Instance()->GetTexDict(texIndex));
            } else {
                RwTexDictionarySetCurrent(LandManager::Instance()->m_blockDict);
            }
            ModelRequest *request = new ModelRequest;
            request->task = this;
            request->part = part;
            request->index = i;
            m_pending[request->index] = true;
            file->OneFileLoadWorld(index, OnModelLoaded, request);
            started = true;
        }
    }
    part->block = block;
    return started;
}

/* An ordinary function behind LoadModels, by the order of the strings: "_COLI" (USA (GUPE8P)
 * 0x805F1C14) stands in front of "_TEX" (0x805F1C1C). The compiler emits a string for the first
 * function that uses it, last function of the file first, and of the functions the game kept,
 * LoadModels uses "_TEX" before Update uses "_COLI". */
bool LandALoadMananger::LoadCollision(TOneFile *file) {
    int index = file->SearchFileID("_COLI", TOneFile::FIRST_FILE);
    if (index > 0) {
        file->OneFileLoadWorld(index, OnCollisionLoaded, this);
        return true;
    }
    m_part->state = BLOCK_PART_LOADED;
    return false;
}

static void OnModelLoaded(void *result, void *user) {
    ModelRequest *request = static_cast<ModelRequest *>(user);
    BlockModel *model = &request->part->models[request->index];
    model->world = static_cast<RpWorld *>(result);
    if (model->world != NULL) {
        model->handle = TTextureChangeManagerSingleton::Instance()->CreateTextureChangeForWorld(
            model->world, NULL, request->task->m_path, false, NULL);
        ReduceWorldEnvMapCoefficients(model->world);
    }
    request->task->m_pending[request->index] = false;
    for (int i = 0; i < WORLD_COUNT; i++) {
        if (request->task->m_pending[i]) {
            delete request;
            return;
        }
    }
    request->part->state = BLOCK_PART_LOADING_COLLISION;
    request->task->m_state = LandALoadMananger::STATE_START_COLLISION;
    delete request;
}

static void OnCollisionLoaded(void *result, void *user) {
    LandALoadMananger *task = static_cast<LandALoadMananger *>(user);
    task->m_part->collisionWorld = static_cast<RpWorld *>(result);
    task->m_part->state = BLOCK_PART_LOADED;
    task->m_state = LandALoadMananger::STATE_DONE;
}

static void OnTexDictLoaded(void *result, void *user) {
    LandALoadMananger *task = static_cast<LandALoadMananger *>(user);
    LandManager::Instance()->SetTexDict(task->m_texIndex, static_cast<RwTexDictionary *>(result));
    LandManager::Instance()->AddTexRef(task->m_texIndex);
    task->m_state = LandALoadMananger::STATE_FREE_TEXTURE_FILE;
}

BlockPart *LandManager::FindFreePart() {
    for (int i = 0; i < PART_MAX; i++) {
        if (m_parts[i].state == BLOCK_PART_FREE) {
            return &m_parts[i];
        }
    }
    return NULL;
}

BlockPart *LandManager::CreatePart(BlockFile *file, s32 block) {
    if (m_loadingStopped) {
        return NULL;
    }
    BlockPart *part = FindFreePart();
    if (part != NULL) {
        memset(part, 0, sizeof(*part));
        new LandALoadMananger(TaskManager::Instance()->GetTaskRoot(TaskRoot::Landscape), file->name,
                              block, part);
    }
    return part;
}

LandDispManager::LandDispManager(Task *parent, WorldIndex index) : Task(parent) {
    m_name = LandManager::s_worldTable[index].taskName;
    RegisterHandleUser(*this);
    LandManager::s_worldTable[index].disp = this;
    SetUpdateWhilePaused();
    m_index = index;
}

/* The first task also calls the land manager's accessor and discards the result. */
void LandDispManager::Update(float dt) {
    if (m_index == WORLD_N) {
        LandManager::Instance();
    }
    LandManager::Instance()->Render(CameraScreenManager::Instance()->m_camera, m_index);
}

void LandDispManager::CreateAll() {
    /* Matching workaround: the original fetches the land manager again for each of the three stores
     * (calls at USA (GUPE8P) 0x800460A8, 0x800460B4 and 0x8004614C) and loads each stored 0 after
     * the call; a store that is written through the call, as in
     * LandManager::Instance()->m_loadingStopped = false, loads the constant before it. Revisit if
     * the manager's setters are recovered. */
    LandManager *manager = LandManager::Instance();
    manager->m_loadingStopped = false;
    manager = LandManager::Instance();
    manager->m_showCollision = false;
    for (int i = 0; i < WORLD_COUNT; i++) {
        /* One expression, because the original calls GetLevel here (0x800460F8): with the new task
         * in a local, the compiler expands it. */
        s_dispHandles[i] =
            *(new LandDispManager(RenderLevelManager::Instance()->GetLevel(
                                      LandManager::Instance()->s_worldTable[i].level),
                                  static_cast<WorldIndex>(i)))
                 ->GetHandle();
    }
    manager = LandManager::Instance();
    manager->m_fogEnabled = false;
}

void LandDispManager::FinishAll() {
    for (int i = 0; i < WORLD_COUNT; i++) {
        LandDispManager *disp = dynamic_cast<LandDispManager *>(FindHandleUser(s_dispHandles[i]));
        if (disp != NULL) {
            disp->Finish();
        }
    }
}

LandDispManager::~LandDispManager() {}
