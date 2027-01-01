/* ResourceOneFileReq (class name from RTTI; file name inferred from the class; USA (GUPE8P)
 * 0x80069AA0..0x8006C090). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Resource/ResourceOneFileReq.h"
#include "Game/CSD/csdmProject.h"
#include "Game/System/Singleton.h"
#include "Game/System/FileName.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/System/OneFile.h"
#include "Game/System/Memory.h"
#include "Game/System/TextureChangeManager.h"
#include "Game/System/RasterCache.h"
#include "Game/System/RelocatableFile.h"
#include "Game/System/VertexFormats.h"
#include "Game/System/ClumpUtility.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Motion/MotionBone.h"
#include "Game/Motion/MotionPack.h"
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

/* The callbacks' names are inferred. */

/* Adds texture to the end of the list data, unless its name has a '.' or "_tgt" in it. */
static RwTexture *AddUnusedTexture(RwTexture *texture, void *data) {
    TextureNode *head = static_cast<TextureNode *>(data);
    const char *name = texture->name;
    if (!strrchr(name, '.') && !strstr(name, "_tgt")) {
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
        if (texture) {
            TextureNode *it = head->next;
            while (it) {
                TextureNode *node = it;
                it = it->next;
                if (texture == node->texture) {
                    node->prev->next = it;
                    if (node->next) {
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
            if (fxTex) {
                TextureNode *it = head->next;
                while (it) {
                    TextureNode *node = it;
                    it = it->next;
                    if (fxTex == node->texture) {
                        node->prev->next = it;
                        if (node->next) {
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
    /* Not written as it == g_resourceRequests.end(): the PS2 release (SLUS-21261) calls the
     * iterators' == and inverts its result (0x3169C4), as the library's != does. */
    if (!(it != g_resourceRequests.end())) {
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
    /* The negated != as in RequestResourceByIndex. */
    if (!(it != g_resourceRequests.end())) {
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
    while (it) {
        TextureNode *node = it;
        RasterCacheRemoveTexture(it->texture);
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
        if (file && file->Exist()) {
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
    if (m_records) {
        if (m_records[index - TOneFile::FIRST_FILE].type == Record::TYPE_BIN) {
            return m_records[index - TOneFile::FIRST_FILE].relocatableFile->Find("SCENE");
        }
        if (m_records[index - TOneFile::FIRST_FILE].type == Record::TYPE_PTB_CCL) {
            return m_records[index - TOneFile::FIRST_FILE].relocatableFile->m_data;
        }
        if (m_records[index - TOneFile::FIRST_FILE].type == Record::TYPE_ADB) {
            return m_records[index - TOneFile::FIRST_FILE].node;
        }
        return m_records[index - TOneFile::FIRST_FILE].data;
    }
    return NULL;
}

void *ResourceOneFileReq::GetData(const char *name) {
    for (int i = 0; i < m_recordCount; i++) {
        if (strcmp(m_records[i].name, name) == 0) {
            return GetData(i + TOneFile::FIRST_FILE);
        }
    }
    return NULL;
}

int ResourceOneFileReq::GetIndex(const char *name) {
    for (int i = 0; i < m_recordCount; i++) {
        if (strcmp(m_records[i].name, name) == 0) {
            return i + TOneFile::FIRST_FILE;
        }
    }
    return -1;
}

unsigned int ResourceOneFileReq::GetBoneId(int index) {
    if (m_records && m_records[index - TOneFile::FIRST_FILE].type == Record::TYPE_BON_BOP) {
        return m_records[index - TOneFile::FIRST_FILE].boneId;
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
    if (m_records && m_records[index - TOneFile::FIRST_FILE].type == Record::TYPE_MTN_MTP) {
        return m_records[index - TOneFile::FIRST_FILE].motionId;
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

KeyFrameMotion *ResourceOneFileReq::GetCameraMotion(int index) {
    return NULL;
}

KeyFrameMotion *ResourceOneFileReq::GetCameraMotion(const char *name) {
    return NULL;
}

u32 ResourceOneFileReq::GetDataSize(int index) {
    if (m_records) {
        return m_records[index - TOneFile::FIRST_FILE].size;
    }
    return 0;
}

u32 ResourceOneFileReq::GetDataSize(const char *name) {
    for (int i = 0; i < m_recordCount; i++) {
        if (strcmp(m_records[i].name, name) == 0) {
            return GetDataSize(i + TOneFile::FIRST_FILE);
        }
    }
    return 0;
}

bool ResourceOneFileReq::LoadFiles(TOneFile *file) {
    TextureNode *texList = NULL;
    int index;
    OneFileEntry *entry;
    for (int i = 0; i < m_recordCount; i++) {
        index = i + TOneFile::FIRST_FILE;
        entry = file->GetEntry(index);
        if (entry && nFileName::CheckFileExt(entry->name, ".TXD")) {
            RwTexDictionary *textures = file->OneFileLoadTextureDictionay(index, NULL, NULL);
            if (textures) {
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
        if (!entry) {
            continue;
        }
        int i = index - TOneFile::FIRST_FILE;
        memset(m_records[i].name, 0, sizeof(m_records[i].name));
        strncpy(m_records[i].name, entry->name, sizeof(m_records[i].name) - 1);

        if (nFileName::CheckFileExt(entry->name, ".DFF")) {
            m_records[i].data = file->OneFileLoadClump(index, NULL, NULL);
            m_records[i].type = Record::TYPE_DFF;
            m_records[i].size = entry->size;
            if (texList) {
                RpClumpForAllAtomics(static_cast<RpClump *>(m_records[i].data), RemoveUsedTextures,
                                     texList);
            }
            VertexFormatsSingleton::Instance()->AttachToClump(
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
                BoneLoadData(static_cast<BoneData *>(m_records[i].data), FreeBoneData);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".BOP")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_BON_BOP;
            m_records[i].boneId = BoneLoadPack(m_records[i].data, FreeBoneData);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".MTN")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_MTN_MTP;
            m_records[i].motionId =
                MotionLoadData(m_records[i].data, m_records[i].name, FreeMotionData, 1);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".MTP")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_MTN_MTP;
            m_records[i].motionId = MotionLoadPack(m_records[i].data, FreeMotionData, 1);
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
            m_records[i].relocatableFile = new RelocatableFile(m_records[i].data);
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
            if (buf) {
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
    if (texList)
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
        if (!entry) {
            continue;
        }
        int i = index - TOneFile::FIRST_FILE;
        strncpy(m_records[i].name, entry->name, sizeof(m_records[i].name) - 1);
        if (nFileName::CheckFileExt(entry->name, ".BIN")) {
            void *buf = AllocateMemory(entry->size, HEAP_ETC);
            file->OpenData(index, buf, NULL, NULL);
            m_records[i].data = buf;
            m_records[i].type = Record::TYPE_BIN;
            RelocatableFile *relocatableFile = new RelocatableFile(buf);
            m_records[i].relocatableFile = relocatableFile;
            AddBinDependencies(static_cast<GadgetBuilder::GadgetData *>(relocatableFile->m_data),
                               file);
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
            BoneUnload(m_records[i].boneId);
            break;
        case Record::TYPE_MTN_MTP:
            MotionUnload(m_records[i].motionId);
            break;
        case Record::TYPE_DFF: {
            RpWorld *world = RpClumpGetWorld(static_cast<RpClump *>(m_records[i].data));
            if (world) {
                RpWorldRemoveClump(world, static_cast<RpClump *>(m_records[i].data));
            }
            RpClumpDestroy(static_cast<RpClump *>(m_records[i].data));
            break;
        }
        case Record::TYPE_TXD:
            continue;
        case Record::TYPE_UVA:
            if (m_records[i].data) {
                RtDictDestroy(static_cast<RtDict *>(m_records[i].data));
            }
            break;
        case Record::TYPE_BIN:
            if (m_records[i].relocatableFile) {
                delete m_records[i].relocatableFile;
            }
            FreeMemory(m_records[i].data);
            break;
        case Record::TYPE_PTB_CCL:
            if (m_records[i].relocatableFile) {
                delete m_records[i].relocatableFile;
            }
            FreeMemory(m_records[i].data);
            break;
        case Record::TYPE_DMA:
            RpDMorphAnimationDestroy(static_cast<RpDMorphAnimation *>(m_records[i].data));
            break;
        case Record::TYPE_CSD:
            if (m_records[i].data) {
                delete static_cast<Chao::CSD::CProject *>(m_records[i].data);
            }
            break;
        case Record::TYPE_ADB:
            TTextureChangeManagerSingleton::Instance()->ReleaseAdsFile(m_records[i].node);
            break;
        }
        m_records[i].data = NULL;
        m_records[i].node = NULL;
        m_records[i].relocatableFile = NULL;
        m_records[i].type = Record::TYPE_NONE;
        m_records[i].size = 0;
    }

    for (int i = m_recordCount - 1; i >= 0; i--) {
        if (m_records[i].type == Record::TYPE_TXD) {
            RasterCacheDestroyTexDictionary(static_cast<RwTexDictionary *>(m_records[i].data));
            m_records[i].data = NULL;
            m_records[i].relocatableFile = NULL;
            m_records[i].type = Record::TYPE_NONE;
            m_records[i].size = 0;
        }
    }

    if (m_records) {
        delete[] m_records;
        m_records = NULL;
    }
    return true;
}

void ResourceOneFileReq::AddBinDependencies(GadgetBuilder::GadgetData *gadgetData, TOneFile *file) {
    if (!gadgetData || !file) {
        return;
    }
    GadgetBuilder::ModelPartInfo *partInfo;
    for (int i = 0; i < gadgetData->partCount; i++) {
        partInfo = &gadgetData->parts[i];
        if (partInfo->uvAnimFile) {
            int idx = file->CheckFileID(partInfo->uvAnimFile);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
        if (partInfo->textureAnimFile) {
            int idx = file->CheckFileID(partInfo->textureAnimFile);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
        if (partInfo->clumpFile) {
            int idx = file->CheckFileID(partInfo->clumpFile);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
    }
    for (int i = 0; i < gadgetData->collisionSettingCount; i++) {
        if (gadgetData->collisionSettings[i].fileName) {
            int idx = file->CheckFileID(gadgetData->collisionSettings[i].fileName);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
    }
    GadgetBuilder::MotionInfo *motionInfo;
    for (int i = 0; i < gadgetData->motionCount; i++) {
        motionInfo = &gadgetData->motions[i];
        if (motionInfo->boneFile) {
            int idx = file->CheckFileID(motionInfo->boneFile);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
        if (motionInfo->motionFile) {
            int idx = file->CheckFileID(motionInfo->motionFile);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
    }
    GadgetBuilder::ModelInfo *modelInfo;
    for (int i = 0; i < gadgetData->modelCount; i++) {
        modelInfo = &gadgetData->models[i];
        for (int j = 0; j < modelInfo->partCount; j++) {
            modelInfo->parts[j].index = -1;
            for (int k = 0; k < gadgetData->partCount; k++) {
                if (strcmp(modelInfo->parts[j].name, gadgetData->parts[k].name) == 0) {
                    modelInfo->parts[j].index = k;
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
    /* The negated != as in RequestResourceByIndex. */
    if (!(it != m_requests.end())) {
        m_requests.push_back(req);
    }
}
