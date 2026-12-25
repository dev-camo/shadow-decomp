/* ResourceOneFileReq (class name from RTTI; file name inferred from the class; USA (GUPE8P)
 * 0x80069AA0..0x8006C090). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/ResourceOneFileReq.h"
#include "Game/CSD/csdmProject.h"
#include "Game/Singleton.h"
#include "Game/FileName.h"
#include "Game/TOneFile.h"
#include "Game/AllocateMemory.h"
#include "Game/TTextureChangeManager.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/UnkTable_8040E61C.h"
#include "Game/UnkVertexFormats_800144C8.h"
#include "Game/ClumpUtility.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_80410630_pack.h"
#include "Game/fn_80411714_resource_groups.h"
#include "rw/rpdmorph.h"
#include "rw/rpmatfx.h"
#include "rw/rpuvanim.h"
#include "rw/rpworld.h"
#include "rw/rtdict.h"
#include "rw/rwcore.h"
#include <algorithm>
#include <cstring>

ResourceRequestList g_resourceRequests;

/* A texture of the archive's dictionary that no clump has used yet: an entry of the list that
 * LoadFiles keeps (names inferred). The list's head is an entry without a texture, and its prev is
 * the last entry. */
struct TextureNode {
    /* 0x0 */ RwTexture *texture;
    /* 0x4 */ TextureNode *prev;
    /* 0x8 */ TextureNode *next;
};
CHECK_SIZEOF(TextureNode, 0xC);

struct UnkBinEntry0_80069C7C {
    /* 0x00 */ const char *field_0x0;
    /* 0x04 */ const char *field_0x4;
    /* 0x08 */ const char *field_0x8;
    /* 0x0C */ const char *field_0xC;
    /* 0x10 */ u8 field_0x10[0x30];
};
CHECK_SIZEOF(UnkBinEntry0_80069C7C, 0x40);

struct UnkBinSubRef_80069C7C {
    /* 0x0 */ const char *name;
    /* 0x4 */ int index;
};
CHECK_SIZEOF(UnkBinSubRef_80069C7C, 0x8);

struct UnkBinEntry8_80069C7C {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ UnkBinSubRef_80069C7C *refs;
    /* 0x8 */ u32 field_0x8;
    /* 0xC */ int count;
};
CHECK_SIZEOF(UnkBinEntry8_80069C7C, 0x10);

struct UnkBinEntry10_80069C7C {
    /* 0x00 */ u8 field_0x0[0x8];
    /* 0x08 */ const char *field_0x8;
    /* 0x0C */ u32 field_0xC;
    /* 0x10 */ const char *field_0x10;
    /* 0x14 */ u8 field_0x14[0x8];
};
CHECK_SIZEOF(UnkBinEntry10_80069C7C, 0x1C);

struct UnkBinEntry18_80069C7C {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ const char *field_0x4;
    /* 0x08 */ u8 field_0x8[0x10];
};
CHECK_SIZEOF(UnkBinEntry18_80069C7C, 0x18);

struct UnkBinTable_80069C7C {
    /* 0x00 */ UnkBinEntry0_80069C7C *field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ UnkBinEntry8_80069C7C *field_0x8;
    /* 0x0C */ int field_0xC;
    /* 0x10 */ UnkBinEntry10_80069C7C *field_0x10;
    /* 0x14 */ int field_0x14;
    /* 0x18 */ UnkBinEntry18_80069C7C *field_0x18;
    /* 0x1C */ int field_0x1C;
};
CHECK_SIZEOF(UnkBinTable_80069C7C, 0x20);

/* The callbacks' names are inferred. */

/* Adds texture to the end of the list data, unless its name has a '.' or "_tgt" in it. */
static RwTexture *AddUnusedTexture(RwTexture *texture, void *data) {
    TextureNode *head = static_cast<TextureNode *>(data);
    const char *name = texture->name;
    if (strrchr(name, '.') == NULL && strstr(name, "_tgt") == NULL) {
        TextureNode *node = new TextureNode;
        node->texture = texture;
        node->prev = head->prev;
        node->next = NULL;
        head->prev = node;
        node->prev->next = node;
    }
    return texture;
}

/* Takes the textures of the atomic's materials and of their effects out of the list data. */
static RpAtomic *RemoveUsedTextures(RpAtomic *atomic, void *data) {
    TextureNode *head = static_cast<TextureNode *>(data);
    RpGeometry *geometry = atomic->geometry;
    u32 count = geometry->matList.numMaterials;
    RwTexture *fxTex;
    RpMaterial *material;
    for (u32 i = 0; i < count; i++) {
        material = geometry->matList.materials[i];
        RwTexture *texture = material->texture;
        if (texture != NULL) {
            TextureNode *it = head->next;
            while (it != NULL) {
                TextureNode *node = it;
                it = it->next;
                if (texture == node->texture) {
                    node->prev->next = it;
                    if (node->next != NULL) {
                        node->next->prev = node->prev;
                    } else {
                        head->prev = node->prev;
                    }
                    delete node;
                    break;
                }
            }
        }
        if (RpMatFXAtomicQueryEffects(atomic)) {
            fxTex = NULL;
            switch (RpMatFXMaterialGetEffects(material)) {
            case rpMATFXEFFECTENVMAP:
                fxTex = RpMatFXMaterialGetEnvMapTexture(material);
                break;
            case rpMATFXEFFECTBUMPMAP:
                fxTex = RpMatFXMaterialGetBumpMapTexture(material);
                break;
            case rpMATFXEFFECTDUAL:
            case rpMATFXEFFECTDUALUVTRANSFORM:
                fxTex = RpMatFXMaterialGetDualTexture(material);
                break;
            }
            if (fxTex != NULL) {
                TextureNode *it = head->next;
                while (it != NULL) {
                    TextureNode *node = it;
                    it = it->next;
                    if (fxTex == node->texture) {
                        node->prev->next = it;
                        if (node->next != NULL) {
                            node->next->prev = node->prev;
                        } else {
                            head->prev = node->prev;
                        }
                        delete node;
                        break;
                    }
                }
            }
        }
    }
    return atomic;
}

static void FreeBoneData(void *data) {
    FreeMemory(data);
}

static void FreeMotionData(void *data) {
    FreeMemory(data);
}

void ClearResourceRequests() {
    g_resourceRequests.reserve(0x200);
    g_resourceRequests.clear();
}

void RequestResourceByIndex(int index, ResourceRequestKind kind) {
    ResourceRequest req;
    req.index = index;
    strcpy(req.name, "");
    req.flags = 0;
    req.kind = kind;
    ResourceRequestList::iterator it =
        std::find(g_resourceRequests.begin(), g_resourceRequests.end(), req);
    if (it == g_resourceRequests.end()) {
        g_resourceRequests.push_back(req);
    }
}

void RequestResource(const char *fileName, ResourceRequestKind kind) {
    ResourceRequest req;
    req.index = 0;
    strcpy(req.name, fileName);
    req.flags = ResourceRequest::FLAG_BY_NAME;
    req.kind = kind;
    ResourceRequestList::iterator it =
        std::find(g_resourceRequests.begin(), g_resourceRequests.end(), req);
    if (it == g_resourceRequests.end()) {
        g_resourceRequests.push_back(req);
    }
}

ResourceOneFileReq::ResourceOneFileReq(const char *name, ResourceRequestList *requests) {
    m_fileName = name;
    m_state = LOAD_NOT_STARTED;
    m_records = NULL;
    m_recordCount = 0;
    int count = requests->size();
    m_requests.reserve(0x200);
    for (int i = 0; i < count; i++) {
        m_requests.push_back((*requests)[i]);
    }
}

ResourceOneFileReq::~ResourceOneFileReq() {}

/* Matching workaround: single-use static inline helpers (boundary and names inferred) for
 * LoadFiles' TextureNode sentinel list. Writing both bodies inline in LoadFiles leaves 10
 * register differences across all three regions: five in the sentinel setup (USA 0x8006A388,
 * 0x8006A39C, 0x8006A3A0, 0x8006A3A4, 0x8006A3AC: r24 instead of r25) and five in the cleanup loop
 * (USA 0x8006ACA8, 0x8006ACB0, 0x8006ACB4, 0x8006ACBC, 0x8006ACC8: r24 instead of r27). Extracting
 * CreateTexList alone fixes the five setup words (99.95%) and extracting DestroyTexList alone fixes
 * the five cleanup words (99.95%); both together match LoadFiles at 100.00%. DestroyTexList
 * requires texList != NULL (guarded at the call site in portable builds). Revisit if another unit
 * reveals the original helper or intrusive-list type used to build and free this sentinel list. */
static inline TextureNode *CreateTexList(RwTexDictionary *textures) {
    TextureNode *head = new TextureNode();
    head->texture = NULL;
    head->prev = head;
    head->next = NULL;
    RwTexDictionaryForAllTextures(textures, AddUnusedTexture, head);
    return head;
}

static inline void DestroyTexList(TextureNode *texList) {
    TextureNode *it = texList->next;
    while (it != NULL) {
        TextureNode *node = it;
        fn_802E05CC(it->texture);
        it = it->next;
        delete node;
    }
    delete texList;
}

/* Original leaks the 0x58-byte TOneFile when TOneFile::Exist fails, and also when the archive has
 * no entries (returning early with m_state still LOAD_NOT_STARTED, so the next call reopens the
 * archive). */
void ResourceOneFileReq::Read() {
    TOneFile *file;
    switch (m_state) {
    case LOAD_NOT_STARTED:
        file = new TOneFile(m_fileName.c_str(), NULL);
        if (file != NULL && file->Exist()) {
            m_recordCount = file->GetHeader()->entryCount;
            if (m_recordCount <= 0) {
                return;
            }
            m_records = new Record[m_recordCount];
            LoadBinRequests(file);
            LoadFiles(file);
            delete file;
        }
        m_state = LOAD_FINISHED;
        break;
    case LOAD_FINISHED:
    case LOAD_FAILED:
        break;
    }
}

void ResourceOneFileReq::Release() {
    UnloadFiles();
}

Resource::LoadState ResourceOneFileReq::GetLoadState() {
    return m_state;
}

void *ResourceOneFileReq::GetData(int index) {
    if (m_records != NULL) {
        if (m_records[index - 2].type == Record::TYPE_BIN) {
            return m_records[index - 2].table->fn_8040E4BC("SCENE");
        }
        if (m_records[index - 2].type == Record::TYPE_PTB_CCL) {
            return m_records[index - 2].table->field_0x14;
        }
        if (m_records[index - 2].type == Record::TYPE_ADB) {
            return m_records[index - 2].node;
        }
        return m_records[index - 2].data;
    }
    return NULL;
}

void *ResourceOneFileReq::GetData(const char *name) {
    for (int i = 0; i < m_recordCount; i++) {
        if (strcmp(m_records[i].name, name) == 0) {
            return GetData(i + 2);
        }
    }
    return NULL;
}

int ResourceOneFileReq::GetIndex(const char *name) {
    for (int i = 0; i < m_recordCount; i++) {
        if (strcmp(m_records[i].name, name) == 0) {
            return i + 2;
        }
    }
    return -1;
}

unsigned int ResourceOneFileReq::GetBoneId(int index) {
    if (m_records != NULL && m_records[index - 2].type == Record::TYPE_BON_BOP) {
        return m_records[index - 2].boneId;
    }
    return 0;
}

unsigned int ResourceOneFileReq::GetBoneId(const char *name) {
    for (int i = m_recordCount - 1; i >= 0; i--) {
        if (strcmp(m_records[i].name, name) == 0) {
            return m_records[i].boneId;
        }
    }
    return 0;
}

unsigned int ResourceOneFileReq::GetMotionId(int index) {
    if (m_records != NULL && m_records[index - 2].type == Record::TYPE_MTN_MTP) {
        return m_records[index - 2].motionId;
    }
    return 0;
}

unsigned int ResourceOneFileReq::GetMotionId(const char *name) {
    for (int i = m_recordCount - 1; i >= 0; i--) {
        if (strcmp(m_records[i].name, name) == 0) {
            return m_records[i].motionId;
        }
    }
    return 0;
}

void *ResourceOneFileReq::GetCameraMotion(int index) {
    return NULL;
}

void *ResourceOneFileReq::GetCameraMotion(const char *name) {
    return NULL;
}

u32 ResourceOneFileReq::GetDataSize(int index) {
    if (m_records != NULL) {
        return m_records[index - 2].size;
    }
    return 0;
}

u32 ResourceOneFileReq::GetDataSize(const char *name) {
    for (int i = 0; i < m_recordCount; i++) {
        if (strcmp(m_records[i].name, name) == 0) {
            return GetDataSize(i + 2);
        }
    }
    return 0;
}

bool ResourceOneFileReq::LoadFiles(TOneFile *file) {
    TextureNode *texList = NULL;
    int index;
    OneFileEntry *entry;
    for (int i = 0; i < m_recordCount; i++) {
        index = i + 2;
        entry = file->GetEntry(index);
        if (entry != NULL && nFileName::CheckFileExt(entry->name, ".TXD")) {
            RwTexDictionary *textures = file->OneFileLoadTextureDictionay(index, NULL, NULL);
            if (textures != NULL) {
                RwTexDictionarySetCurrent(textures);
                objChangeTextureFilterMode(textures, rwFILTERLINEARMIPLINEAR);
                strncpy(m_records[i].name, entry->name, sizeof(m_records[i].name) - 1);
                m_records[i].data = textures;
                m_records[i].type = Record::TYPE_TXD;
                m_records[i].size = entry->size;
                texList = CreateTexList(textures);
                break;
            }
        }
    }

    for (ResourceRequestList::iterator it = m_requests.begin(); it != m_requests.end(); ++it) {
        if (it->kind == REQUEST_BIN) {
            continue;
        }
        int index;
        if (it->flags & ResourceRequest::FLAG_BY_NAME) {
            index = file->CheckFileID(it->name);
        } else {
            index = it->index;
        }
        OneFileEntry *entry = file->GetEntry(index);
        if (entry == NULL) {
            continue;
        }
        int i = index - 2;
        memset(m_records[i].name, 0, sizeof(m_records[i].name));
        strncpy(m_records[i].name, entry->name, sizeof(m_records[i].name) - 1);

        if (nFileName::CheckFileExt(entry->name, ".DFF")) {
            m_records[i].data = file->OneFileLoadClump(index, NULL, NULL);
            m_records[i].type = Record::TYPE_DFF;
            m_records[i].size = entry->size;
            if (texList != NULL) {
                RpClumpForAllAtomics(static_cast<RpClump *>(m_records[i].data), RemoveUsedTextures,
                                     texList);
            }
            UnkVertexFormatsSingleton_800144C8::Instance()->AttachToClump(
                static_cast<RpClump *>(m_records[i].data), 0);
            ReduceClumpEnvMapCoefficients(static_cast<RpClump *>(m_records[i].data));
        } else if (nFileName::CheckFileExt(entry->name, ".RP2")) {
            m_records[i].data = file->OneFileLoadClump(index, NULL, NULL);
            m_records[i].type = Record::TYPE_DFF;
            m_records[i].size = entry->size;
            ReduceClumpEnvMapCoefficients(static_cast<RpClump *>(m_records[i].data));
        } else if (nFileName::CheckFileExt(entry->name, ".BON")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_BON_BOP;
            m_records[i].boneId =
                fn_804109C4(static_cast<PackEntry *>(m_records[i].data), FreeBoneData);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".BOP")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_BON_BOP;
            m_records[i].boneId = fn_804108F0(m_records[i].data, FreeBoneData);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".MTN")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_MTN_MTP;
            m_records[i].motionId =
                fn_80412BFC(m_records[i].data, m_records[i].name, FreeMotionData, 1);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".MTP")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_MTN_MTP;
            m_records[i].motionId = fn_80412B74(m_records[i].data, FreeMotionData, 1);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".UVA")) {
            RtDict *uvAnimations = file->OneFileLoadUVAnim(index, NULL, NULL);
            RtDictSchemaSetCurrentDict(&lbl_8056D748, uvAnimations);
            m_records[i].data = uvAnimations;
            m_records[i].type = Record::TYPE_UVA;
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".PTB") ||
                   nFileName::CheckFileExt(entry->name, ".CCL")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_PTB_CCL;
            m_records[i].table = new UnkTable_8040E61C(m_records[i].data);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".SPL") ||
                   nFileName::CheckFileExt(entry->name, ".TXD")) {
            /* Only the name is kept. */
        } else if (nFileName::CheckFileExt(entry->name, ".DMA")) {
            m_records[i].data = file->OneFileLoadDeltaMorph(index, NULL, NULL);
            m_records[i].type = Record::TYPE_DMA;
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".SNCP") ||
                   nFileName::CheckFileExt(entry->name, ".GNCP") ||
                   nFileName::CheckFileExt(entry->name, ".XNCP")) {
            /* Original assumes the allocation succeeds and calls project->Load unchecked. */
            Chao::CSD::CProject *project = new Chao::CSD::CProject();
            void *buf = file->OneFileLoadData(index, NULL, NULL);
            if (buf != NULL) {
                project->Load(buf, entry->size, NULL);
                FreeMemory(buf);
            }
            m_records[i].data = project;
            m_records[i].size = sizeof(Chao::CSD::CProject);
            m_records[i].type = Record::TYPE_CSD;
        } else if (nFileName::CheckFileExt(entry->name, ".ADB")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].node =
                TTextureChangeManagerSingleton::Instance()->EntryAdsFile(m_records[i].data);
            m_records[i].type = Record::TYPE_ADB;
            m_records[i].size = entry->size;
        }
    }

    /* Original reads texList->next unchecked (assumes the first scan loaded a .TXD). Guarded in
     * portable builds. */
#ifndef SHADOW_MATCHING
    if (texList != NULL)
#endif
    {
        DestroyTexList(texList);
    }
    return true;
}

bool ResourceOneFileReq::LoadBinRequests(TOneFile *file) {
    OneFileEntry *entry;
    for (ResourceRequestList::iterator it = m_requests.begin(); it != m_requests.end(); ++it) {
        if (it->kind != REQUEST_BIN) {
            continue;
        }
        int index;
        if (it->flags & ResourceRequest::FLAG_BY_NAME) {
            index = file->CheckFileID(it->name);
        } else {
            index = it->index;
        }
        entry = file->GetEntry(index);
        if (entry == NULL) {
            continue;
        }
        int i = index - 2;
        strncpy(m_records[i].name, entry->name, sizeof(m_records[i].name) - 1);
        if (nFileName::CheckFileExt(entry->name, ".BIN")) {
            void *buf = AllocateMemory(entry->size, HEAP_ETC);
            file->OpenData(index, buf, NULL, NULL);
            m_records[i].data = buf;
            m_records[i].type = Record::TYPE_BIN;
            UnkTable_8040E61C *table = new UnkTable_8040E61C(buf);
            m_records[i].table = table;
            AddBinDependencies(static_cast<UnkBinTable_80069C7C *>(table->field_0x14), file);
            m_records[i].size = entry->size;
        }
    }
    return true;
}

bool ResourceOneFileReq::UnloadFiles() {
    if (m_recordCount <= 0) {
        return true;
    }

    for (int i = m_recordCount - 1; i >= 0; i--) {
        switch (m_records[i].type) {
        case Record::TYPE_BON_BOP:
            fn_804107EC(m_records[i].boneId);
            break;
        case Record::TYPE_MTN_MTP:
            fn_804129D4(m_records[i].motionId);
            break;
        case Record::TYPE_DFF: {
            RpWorld *world = RpClumpGetWorld(static_cast<RpClump *>(m_records[i].data));
            if (world != NULL) {
                RpWorldRemoveClump(world, static_cast<RpClump *>(m_records[i].data));
            }
            RpClumpDestroy(static_cast<RpClump *>(m_records[i].data));
            break;
        }
        case Record::TYPE_TXD:
            continue;
        case Record::TYPE_UVA:
            if (m_records[i].data != NULL) {
                RtDictDestroy(static_cast<RtDict *>(m_records[i].data));
            }
            break;
        case Record::TYPE_BIN:
            if (m_records[i].table != NULL) {
                delete m_records[i].table;
            }
            FreeMemory(m_records[i].data);
            break;
        case Record::TYPE_PTB_CCL:
            if (m_records[i].table != NULL) {
                delete m_records[i].table;
            }
            FreeMemory(m_records[i].data);
            break;
        case Record::TYPE_DMA:
            RpDMorphAnimationDestroy(static_cast<RpDMorphAnimation *>(m_records[i].data));
            break;
        case Record::TYPE_CSD:
            if (m_records[i].data != NULL) {
                delete static_cast<Chao::CSD::CProject *>(m_records[i].data);
            }
            break;
        case Record::TYPE_ADB:
            TTextureChangeManagerSingleton::Instance()->ReleaseAdsFile(m_records[i].node);
            break;
        }
        m_records[i].data = NULL;
        m_records[i].node = NULL;
        m_records[i].table = NULL;
        m_records[i].type = Record::TYPE_NONE;
        m_records[i].size = 0;
    }

    for (int i = m_recordCount - 1; i >= 0; i--) {
        if (m_records[i].type == Record::TYPE_TXD) {
            fn_802E0600(static_cast<RwTexDictionary *>(m_records[i].data));
            m_records[i].data = NULL;
            m_records[i].table = NULL;
            m_records[i].type = Record::TYPE_NONE;
            m_records[i].size = 0;
        }
    }

    if (m_records != NULL) {
        delete[] m_records;
        m_records = NULL;
    }
    return true;
}

void ResourceOneFileReq::AddBinDependencies(UnkBinTable_80069C7C *table, TOneFile *file) {
    if (table == NULL || file == NULL) {
        return;
    }
    UnkBinEntry0_80069C7C *e0;
    for (int i = 0; i < table->field_0x4; i++) {
        e0 = &table->field_0x0[i];
        if (e0->field_0x8 != NULL) {
            int idx = file->CheckFileID(e0->field_0x8);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
        if (e0->field_0xC != NULL) {
            int idx = file->CheckFileID(e0->field_0xC);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
        if (e0->field_0x4 != NULL) {
            int idx = file->CheckFileID(e0->field_0x4);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
    }
    for (int i = 0; i < table->field_0x1C; i++) {
        if (table->field_0x18[i].field_0x4 != NULL) {
            int idx = file->CheckFileID(table->field_0x18[i].field_0x4);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
    }
    UnkBinEntry10_80069C7C *e10;
    for (int i = 0; i < table->field_0x14; i++) {
        e10 = &table->field_0x10[i];
        if (e10->field_0x8 != NULL) {
            int idx = file->CheckFileID(e10->field_0x8);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
        if (e10->field_0x10 != NULL) {
            int idx = file->CheckFileID(e10->field_0x10);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
    }
    UnkBinEntry8_80069C7C *e8;
    for (int i = 0; i < table->field_0xC; i++) {
        e8 = &table->field_0x8[i];
        for (int j = 0; j < e8->count; j++) {
            e8->refs[j].index = -1;
            for (int k = 0; k < table->field_0x4; k++) {
                if (strcmp(e8->refs[j].name, table->field_0x0[k].field_0x0) == 0) {
                    e8->refs[j].index = k;
                    break;
                }
            }
        }
    }
}

void ResourceOneFileReq::AddIndexRequest(int index) {
    ResourceRequest req;
    req.index = index;
    strcpy(req.name, "");
    req.flags = 0;
    req.kind = REQUEST_FILE;
    ResourceRequestList::iterator it = std::find(m_requests.begin(), m_requests.end(), req);
    if (it == m_requests.end()) {
        m_requests.push_back(req);
    }
}
