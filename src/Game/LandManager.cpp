/* The land manager (UnkManager_8003A840) and its tasks: LandALoadMananger loads a block's archive
 * into a part, and LandDispManager renders a world table entry every frame. The file name comes
 * from the __FILE__ string that the destroy calls pass. Functions are defined in reverse address
 * order because the compiler emits them in reverse definition order.
 *
 * NonMatching: 28 of the 30 functions have the original's instructions.
 * - LoadBlockTextures (USA (GUPE8P) 0x80046B8C) differs in 16 words, registers only: the archive
 *   file is in r31 and dictName and the entry index are in r29, the other way round from the
 *   original.
 * - The manager's destructor (0x800474B4) differs in 7 words. The original loads 0 into the loop
 *   counter and copies it into the table offset and the null it stores; here the offset gets the
 *   0 and the counter loads its own. The counter and the entry address also swap r28 and r27.
 * - In .sdata2, "_TEX" comes before "_COLI"; the original has "_COLI" first. The compiler emits
 *   each string where it is first used in compile order, and here LoadModels, which is compiled
 *   before Update, is the first to use "_TEX".
 * The rest of the data matches the original. The object also holds weak copies that the link
 * takes from other files (HandleUser's vtable, and the instances and guards of other files'
 * singletons), and the destructor records that those singletons' Instance copies use. */
#include "Game/fn_8003A840.h"
#include "Game/Render.h"
#include "Game/TBlockManage.h"
#include "Game/TDestroyManager.h"
#include "Game/UnkArchive_8004CA28.h"
#include "Game/UnkFile_8004CFB0.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80013BC4.h"
#include "Game/UnkManager_80014B90.h"
#include "Game/UnkObject_80014534.h"
#include "Game/UnkRenderManager_800289B0.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/fn_8003815C.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstdio>
#include <dolphin/gx/GXEnum.h>
#include <cstring>

UnkWorldEntry_8051D208 UnkManager_8003A840::s_worldTable[15] = {
    {"_N_", "LandDispManager_N", 0x28, 1, NULL, NULL},
    {"_D_", "LandDispManager_D", 0x28, 1, NULL, NULL},
    {"_OS_", "LandDispManager_OS", 0x2C, 1, NULL, NULL},
    {"_OSL_", "LandDispManager_OSL", 0x2D, 1, NULL, NULL},
    {"_O_", "LandDispManager_O", 0x2C, 1, NULL, NULL},
    {"_OW_", "LandDispManager_OW", 0x3C, 1, NULL, NULL},
    {"_OL_", "LandDispManager_OL", 0x2D, 1, NULL, NULL},
    {"_P_", "LandDispManager_P", 0x80C, 1, NULL, NULL},
    {"_AF_", "LandDispManager_AF", 0x5C, 5, NULL, NULL},
    {"_A_", "LandDispManager_A", 0x5C, 5, NULL, NULL},
    {"_AL_", "LandDispManager_AL", 0x4D, 5, NULL, NULL},
    {"_K_", "LandDispManager_K", 0x9C, 7, NULL, NULL},
    {"_M_", "LandDispManager_M", 0x11C, 7, NULL, NULL},
    {"_G_", "LandDispManager_G", 0x98, 9, NULL, NULL},
    {"_GL_", "LandDispManager_GL", 0x99, 9, NULL, NULL},
};

/* Defined in this file: it lies in the file's .sdata2, after the world table's tags. That the
 * constructor initialises field_0x180C from it is inferred from the value; the compiler gives the
 * constructor its own copy of the literal either way. */
const float lbl_805F1C08 = -7.0f;

/* The name LandALoadMananger gives its tasks (variable name inferred). */
static const char *s_loadName = "LandALoadMananger";

UnkTexDictRef_80573220 UnkManager_8003A840::s_texDicts[10];

/* The handles of the LandDispManager tasks, by world table entry (variable name inferred). */
static UnkHandle_80039ED4 s_dispHandles[15];

/* What LoadModels passes to OnModelLoaded for each model it starts loading (placeholder name;
 * member names inferred). */
struct UnkModelRequest_80046504 {
    /* 0x0 */ LandALoadMananger *task;
    /* 0x4 */ UnkBlockPart_8003A540 *part;
    /* 0x8 */ s32 index;
};
CHECK_SIZEOF(UnkModelRequest_80046504, 0xC);

/* The loader callbacks of LandALoadMananger (names inferred). */
static void OnTexDictLoaded(void *result, void *user);
static void OnCollisionLoaded(void *result, void *user);
static void OnModelLoaded(void *result, void *user);

/* The destroy functions take the file and line of their caller for their diagnostics. The lines
 * passed below are the ones the original's __LINE__ gave (USA (GUPE8P) 0x800473EC, 0x80047484,
 * 0x80047450 and 0x80047358); this file's layout does not reproduce the original's. */

inline UnkBlockPart_8003A540 *UnkManager_8003A840::FindFreePart() {
    for (int i = 0; i < 32; i++) {
        if (m_parts[i].m_state == 0) {
            return &m_parts[i];
        }
    }
    return NULL;
}

inline int UnkManager_8003A840::GetTexIndex(const char *name) {
    const char *digits = strstr(name, "_TEX");
    if (digits != NULL) {
        digits += strlen("_TEX");
        return (digits[0] - '0') * 10 + (digits[1] - '0');
    }
    return 0;
}

inline RwTexDictionary *UnkManager_8003A840::GetTexDict(int index) {
    if (index > 0 && index < 10) {
        return s_texDicts[index].dict;
    }
    return NULL;
}

inline s32 UnkManager_8003A840::GetTexRefCount(int index) {
    return s_texDicts[index].count;
}

inline void UnkManager_8003A840::SetTexDict(int index, RwTexDictionary *dict) {
    s_texDicts[index].dict = dict;
}

inline void UnkManager_8003A840::AddTexRef(int index) {
    s_texDicts[index].count++;
}

inline void UnkManager_8003A840::ReleaseTexDict(int index) {
    if (s_texDicts[index].count != 0) {
        s_texDicts[index].count--;
        if (s_texDicts[index].count == 0) {
            if (s_texDicts[index].dict != NULL) {
                fn_80043A40(s_texDicts[index].dict, __FILE__, 803);
            }
            s_texDicts[index].dict = NULL;
        }
    }
}

inline void UnkManager_8003A840::FreeBlockDict() {
    if (m_blockDict != NULL) {
        fn_80043A40(m_blockDict, __FILE__, 785);
        m_blockDict = NULL;
    }
}

inline bool LandALoadMananger::LoadCollision(UnkFile_8004CFB0 *file) {
    int index = fn_8004C850(file, "_COLI", 2);
    if (index > 0) {
        fn_8004B2F0(file, index, OnCollisionLoaded, this);
        return true;
    }
    m_part->m_state = 5;
    return false;
}

UnkManager_8003A840::UnkManager_8003A840()
    : m_blockDict(NULL), field_0x180C(lbl_805F1C08), field_0x1810(0) {
    memset(m_parts, 0, sizeof(m_parts));
    memset(s_texDicts, 0, sizeof(s_texDicts));
    CreateWorlds();
    m_showCollision = false;
    field_0x180A = 1;
}

UnkManager_8003A840::~UnkManager_8003A840() {
    for (int i = 0; i < 15; i++) {
        if (s_worldTable[i].world != NULL) {
            RpWorldDestroy(s_worldTable[i].world);
            s_worldTable[i].world = NULL;
        }
    }
    FreeAll();
}

void UnkManager_8003A840::FreePart(UnkBlockPart_8003A540 *part) {
    if (part->m_state == 5) {
        for (int i = 0; i < 15; i++) {
            UnkBlockModel_800476D4 *model = &part->m_models[i];
            if (fn_80045A98(model->handle) != NULL) {
                fn_8004F99C(UnkManagerSingleton_80013BC4::Instance(), model->handle);
            }
            if (model->world != NULL) {
                fn_80043A64(model->world, __FILE__, 300);
                model->world = NULL;
            }
            if (model->texIndex != 0) {
                ReleaseTexDict(model->texIndex);
            }
        }
        if (part->world != NULL) {
            fn_80043A64(part->world, __FILE__, 313);
            part->world = NULL;
        }
        part->m_state = 0;
    }
}

void UnkManager_8003A840::FreeAll() {
    for (int i = 0; i < 32; i++) {
        FreePart(&m_parts[i]);
    }
    FreeBlockDict();
}

void UnkManager_8003A840::Render(RwCamera *camera, int index) {
    if (index & 0x200) {
        return;
    }
    TBlockManage *const blocks = lbl_8051CE88[0];
    if (blocks == NULL) {
        return;
    }
    for (int i = 0; i < 32; i++) {
        UnkBlockPart_8003A540 *part = &m_parts[i];
        RpWorld *world;
        /* Matching workaround: compared with false because MWCC swaps the arms of an if/else
         * whose condition is a logical not, which would put the collision world first; the
         * original tests the flag (USA (GUPE8P) 0x800471E4) and falls through to the model's. */
        if (m_showCollision == false) {
            world = part->m_models[index].world;
        } else {
            world = part->world;
        }
        if (part->m_state == 5 && world != NULL &&
            blocks->fn_8003AA30(part->m_block, TBlockManage::INSIDE_CURRENT_ROW)) {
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

/* Flag 0x1 lights the world: it sets rpWORLDNORMALS and rpWORLDLIGHT and passes the world to the
 * render manager (without it the two flags are cleared and no world is passed). The first of
 * 0x40, 0x80, 0x100, 0x800 and 0x400 that is set selects the blending, depth and alpha test
 * states, and otherwise opaque states apply. Flag 0x8 selects linear texture filtering, 0x10
 * turns culling off and 0x4 enables fog when field_0x1809 is set. */
void UnkManager_8003A840::SetRenderState(u32 flags, RpWorld *world) {
    if (world != NULL) {
        RwUInt32 worldFlags = world->flags;
        if (flags & 0x1) {
            world->flags = worldFlags | rpWORLDNORMALS | rpWORLDLIGHT;
            UnkRenderManagerSingleton_800289B0::Instance()->SetWorld(world);
        } else {
            world->flags = worldFlags & ~(rpWORLDNORMALS | rpWORLDLIGHT);
            UnkRenderManagerSingleton_800289B0::Instance()->SetWorld(NULL);
        }
    }
    if (flags & 0x40) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
        RwGameCubeSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        _rwDlRenderStateSetZCompLoc(TRUE);
    } else if (flags & 0x80) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
        RwGameCubeSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        _rwDlRenderStateSetZCompLoc(TRUE);
    } else if (flags & 0x100) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDINVDESTCOLOR);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDZERO);
        RwGameCubeSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        _rwDlRenderStateSetZCompLoc(TRUE);
    } else if (flags & 0x800) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
        RwGameCubeSetAlphaCompare(GX_GREATER, 200, GX_AOP_AND, GX_ALWAYS,
                                  _RwDlStateCache.alphaRef1);
        _rwDlRenderStateSetZCompLoc(FALSE);
    } else if (flags & 0x400) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
        RwGameCubeSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        _rwDlRenderStateSetZCompLoc(TRUE);
    } else {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
        RwGameCubeSetAlphaCompare(GX_GREATER, 1, GX_AOP_AND, GX_ALWAYS, _RwDlStateCache.alphaRef1);
        _rwDlRenderStateSetZCompLoc(FALSE);
    }
    if (flags & 0x8) {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
    } else {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERNAFILTERMODE);
    }
    if (flags & 0x10) {
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
    } else {
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLBACK);
    }
    if (flags & 0x4) {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)field_0x1809);
    } else {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
    }
}

void UnkManager_8003A840::CreateWorlds() {
    for (int i = 0; i < 15; i++) {
        RwBBox box;
        box.inf.x = box.inf.y = box.inf.z = -1e7f;
        box.sup.x = box.sup.y = box.sup.z = 1e7f;
        s_worldTable[i].world = RpWorldCreate(&box);
    }
}

bool UnkManager_8003A840::LoadBlockTextures(const char *path, const char *dictName) {
    if (m_blockDict != NULL) {
        FreeBlockDict();
    }
    RwTexDictionary *dict;
    UnkFile_8004CFB0 *file = new UnkFile_8004CFB0(path, NULL);
    if (file == NULL) {
        dict = NULL;
    } else {
        dict = NULL;
        if (dictName != NULL) {
            dict = fn_8004BF40(file, fn_8004C910(file, dictName), NULL, NULL);
        } else {
            for (int i = 2; i < 15; i++) {
                UnkArchiveEntry_8004CA28 *entry = fn_8004CA28(file, i);
                if (entry == NULL) {
                    break;
                }
                if (strstr(entry->name, ".TXD") != NULL) {
                    dict = fn_8004BF40(file, i, NULL, NULL);
                    break;
                }
            }
        }
        delete file;
    }
    m_blockDict = dict;
    fn_80039618(UnkObjectSingleton_80014534::Instance(), m_blockDict, 6);
    return m_blockDict != NULL;
}

LandALoadMananger::LandALoadMananger(Task *parent, const char *name, int block,
                                     UnkBlockPart_8003A540 *part)
    : Task(parent) {
    m_name = s_loadName;
    sprintf(m_path, "%s/%s_%02d.one", name, name, block);
    strcpy(m_blockName, name);
    m_part = part;
    m_state = 1;
    m_part->m_state = 1;
    m_file = NULL;
    m_texFile = NULL;
    m_entry = 2;
    m_texIndex = 0;
    m_block = block;
    fn_8025D1C4(UnkManagerSingleton_80014B90::Instance(), this, 0, "LandALoadManager");
}

LandALoadMananger::~LandALoadMananger() {
    if (m_file != NULL) {
        delete m_file;
    }
    if (m_texFile != NULL) {
        delete m_texFile;
    }
    fn_8025D144(UnkManagerSingleton_80014B90::Instance(), this);
}

/* The states: 1 starts reading the archive (6), 7 waits for it, 2 checks the cached dictionary
 * of each entry, 3 waits for a dictionary's archive and starts loading the dictionary, which
 * OnTexDictLoaded caches before 5 frees the archive, 8 starts loading the models, which
 * OnModelLoaded counts down to 10, 10 starts loading the collision world, which OnCollisionLoaded
 * stores before 12 finishes the task. 4, 9 and 11 wait for the callbacks. */
void LandALoadMananger::Update(float dt) {
    switch (m_state) {
    case 1:
        m_state = 6;
    case 6:
        m_part->m_state = 2;
        m_file = new UnkFile_8004CFB0(NULL, NULL);
        if (m_file != NULL) {
            if (fn_8004CC6C(m_file, m_path, NULL, NULL, 0, 0)) {
                m_state = 7;
            } else {
                m_part->m_state = 5;
                m_state = 12;
            }
        } else {
            m_state = 12;
        }
        break;
    case 7:
        if (fn_8004CAF8(m_file)) {
            m_state = 2;
        }
        break;
    case 2: {
        UnkArchiveHeader_8004CFB0 *header = m_file->m_header;
        while (m_entry < header->m_entryCount + 2) {
            m_texIndex =
                UnkManager_8003A840::Instance()->GetTexIndex(fn_8004CA28(m_file, m_entry)->name);
            m_entry++;
            if (m_texIndex != 0) {
                if (UnkManager_8003A840::Instance()->GetTexRefCount(m_texIndex) == 0) {
                    m_texFile = new UnkFile_8004CFB0(NULL, NULL);
                    if (m_texFile != NULL) {
                        char path[0x40];
                        //! @bug The format takes the block's name twice, but only one name is
                        //! passed: the index fills the second %s and %02d reads a missing
                        //! argument.
                        sprintf(path, "%s/%s_TEX%02d.one", m_blockName, m_texIndex);
                        if (fn_8004CC6C(m_texFile, path, NULL, NULL, 0, 0)) {
                            m_state = 3;
                            return;
                        }
                        delete m_texFile;
                        m_texFile = NULL;
                    }
                } else {
                    UnkManager_8003A840::Instance()->AddTexRef(m_texIndex);
                }
            }
        }
        m_state = 8;
        break;
    }
    case 3:
        if (fn_8004CAF8(m_texFile)) {
            if (UnkManager_8003A840::Instance()->GetTexDict(m_texIndex) == NULL) {
                fn_8004BF40(m_texFile, 2, OnTexDictLoaded, this);
            }
            m_state = 4;
        }
        break;
    case 5:
        delete m_texFile;
        m_texFile = NULL;
        m_state = 2;
        break;
    case 8:
        if (LoadModels(m_part, m_file, m_block)) {
            m_state = 9;
        } else {
            m_state = 10;
        }
        break;
    case 10:
        if (LoadCollision(m_file)) {
            m_state = 11;
        } else {
            m_state = 12;
        }
        break;
    case 12:
        m_state = 0;
        Finish();
        break;
    }
}

bool LandALoadMananger::LoadModels(UnkBlockPart_8003A540 *part, UnkFile_8004CFB0 *file, int block) {
    bool started = false;
    memset(m_pending, 0, sizeof(m_pending));
    for (int i = 0; i < 15; i++) {
        int index = fn_8004C850(file, UnkManager_8003A840::s_worldTable[i].tag, 2);
        if (index > 0) {
            UnkBlockModel_800476D4 *model = &part->m_models[i];
            model->texIndex =
                UnkManager_8003A840::Instance()->GetTexIndex(fn_8004CA28(file, index)->name);
            int texIndex = model->texIndex;
            if (texIndex != 0) {
                RwTexDictionarySetCurrent(UnkManager_8003A840::Instance()->GetTexDict(texIndex));
            } else {
                RwTexDictionarySetCurrent(UnkManager_8003A840::Instance()->m_blockDict);
            }
            UnkModelRequest_80046504 *request = new UnkModelRequest_80046504;
            request->task = this;
            request->part = part;
            request->index = i;
            m_pending[request->index] = true;
            fn_8004B2F0(file, index, OnModelLoaded, request);
            started = true;
        }
    }
    part->m_block = block;
    return started;
}

static void OnModelLoaded(void *result, void *user) {
    UnkModelRequest_80046504 *request = static_cast<UnkModelRequest_80046504 *>(user);
    UnkBlockModel_800476D4 *model = &request->part->m_models[request->index];
    model->world = static_cast<RpWorld *>(result);
    if (model->world != NULL) {
        model->handle = fn_8004FB78(UnkManagerSingleton_80013BC4::Instance(), model->world, NULL,
                                    request->task->m_path, false, NULL);
        fn_80038120(model->world);
    }
    request->task->m_pending[request->index] = false;
    for (int i = 0; i < 15; i++) {
        if (request->task->m_pending[i]) {
            delete request;
            return;
        }
    }
    request->part->m_state = 4;
    request->task->m_state = 10;
    delete request;
}

static void OnCollisionLoaded(void *result, void *user) {
    LandALoadMananger *task = static_cast<LandALoadMananger *>(user);
    task->m_part->world = static_cast<RpWorld *>(result);
    task->m_part->m_state = 5;
    task->m_state = 12;
}

static void OnTexDictLoaded(void *result, void *user) {
    LandALoadMananger *task = static_cast<LandALoadMananger *>(user);
    UnkManager_8003A840::Instance()->SetTexDict(task->m_texIndex,
                                                static_cast<RwTexDictionary *>(result));
    UnkManager_8003A840::Instance()->AddTexRef(task->m_texIndex);
    task->m_state = 5;
}

UnkBlockPart_8003A540 *UnkManager_8003A840::CreatePart(UnkBlockFile_8003AB68 *data, s32 block) {
    if (field_0x1810) {
        return NULL;
    }
    UnkBlockPart_8003A540 *part = FindFreePart();
    if (part != NULL) {
        memset(part, 0, sizeof(*part));
        new LandALoadMananger(UnkTaskManager_8001C4F8::Instance()->GetLayer(10), data->m_name,
                              block, part);
    }
    return part;
}

LandDispManager::LandDispManager(Task *parent, int index) : Task(parent) {
    m_name = UnkManager_8003A840::s_worldTable[index].taskName;
    fn_80045A64(*this);
    UnkManager_8003A840::s_worldTable[index].disp = this;
    SetUpdateWhilePaused();
    m_index = index;
}

/* The first task also calls the land manager's accessor and discards the result. */
void LandDispManager::Update(float dt) {
    if (m_index == 0) {
        UnkManager_8003A840::Instance();
    }
    UnkManager_8003A840::Instance()->Render(UnkSingleton_8000DCC0::Instance()->field_0x0, m_index);
}

void LandDispManager::CreateAll() {
    /* Matching workaround: the original fetches the land manager again for each of the three stores
     * (calls at USA (GUPE8P) 0x800460A8, 0x800460B4 and 0x8004614C) and loads each stored 0 after
     * the call; a store written through the call (UnkManager_8003A840::Instance()->field_0x1810 =
     * 0) loads the constant before it. Revisit if the manager's setters are recovered. */
    UnkManager_8003A840 *manager = UnkManager_8003A840::Instance();
    manager->field_0x1810 = 0;
    manager = UnkManager_8003A840::Instance();
    manager->m_showCollision = false;
    for (int i = 0; i < 15; i++) {
        /* One expression, because the original calls GetLevel here (0x800460F8): with the new task
         * in a local, the compiler expands it. */
        s_dispHandles[i] =
            *(new LandDispManager(UnkLayerManager_80046178::Instance()->GetLevel(
                                      UnkManager_8003A840::Instance()->s_worldTable[i].layer),
                                  i))
                 ->fn_80039ED4();
    }
    manager = UnkManager_8003A840::Instance();
    manager->field_0x1809 = 0;
}

void LandDispManager::FinishAll() {
    for (int i = 0; i < 15; i++) {
        LandDispManager *disp = dynamic_cast<LandDispManager *>(fn_80045A98(s_dispHandles[i]));
        if (disp != NULL) {
            disp->Finish();
        }
    }
}

LandDispManager::~LandDispManager() {}
