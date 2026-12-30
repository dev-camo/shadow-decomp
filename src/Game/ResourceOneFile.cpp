/* ResourceOneFile is named by RTTI; the original source filename is unknown. The resource loads
 * every file of one .one archive and keeps a record for each (Game/ResourceOneFile.h).
 *
 * The functions are defined in the reverse of their order in the game (the game's compiler emits
 * a file's functions last-defined first). The four Singleton accessors and the record constructor
 * are weak copies that follow the function that first uses them. */
#include "Game/ResourceOneFile.h"
#include <cstring>
#include "Game/Singleton.h"
#include "Game/FileName.h"
#include "Game/KeyFrameFile.h"
#include "Game/KeyFrameMotion.h"
#include "Game/TOneFile.h"
#include "Game/AllocateMemory.h"
/* The order of these three headers sets the order of the singletons' instance pointers in .sbss
 * (TTextureChangeManager's, InitManager's, then TextureManager's, as in the original). */
#include "Game/TextureManager.h"
#include "Game/InitManager.h"
#include "Game/TTextureChangeManager.h"
#include "Game/RasterCache.h"
#include "Game/RelocatableFile.h"
#include "Game/VertexFormats.h"
#include "Game/fn_80410630_pack.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/ClumpUtility.h"
#include "rw/rpuvanim.h"
#include "rw/rpworld.h"
#include "rw/rtdict.h"
#include "rw/rwcore.h"

/* The callbacks (names inferred). They are defined before the constructor: this file's functions
 * are emitted in reverse order, and the game has them right after the constructor and its string
 * copies (USA (GUPE8P) 0x80014DAC). */
static void FreeBoneData(void *data) {
    FreeMemory(data);
}

static void FreeMotionData(void *data) {
    FreeMemory(data);
}

static void OnArchiveRead(void *user) {
    if (user != NULL) {
        *static_cast<ResourceOneFile::ReadParam *>(user)->state = Resource::LOAD_READ;
    }
}

ResourceOneFile::ResourceOneFile(const char *name, bool asynchronous) {
    m_readParam.file = NULL;
    m_readParam.state = NULL;
    m_fileName = name;
    m_state = LOAD_NOT_STARTED;
    m_flags.Clear();
    if (asynchronous) {
        m_flags.Set(FLAG_ASYNCHRONOUS);
    }
}

/* Destroys only the name: the records stay allocated unless UnloadFiles ran first. */
ResourceOneFile::~ResourceOneFile() {}

/* LOAD_NOT_STARTED loads the archive: at once, or (FLAG_ASYNCHRONOUS) by starting a read that
 * OnArchiveRead moves to LOAD_READ, where the records are filled. Both paths delete the file object
 * right after they used it; the asynchronous one does so while the read it started is queued, and
 * LOAD_READ later loads from m_readParam.file and deletes it again (behaviour as in the game's
 * code). */
void ResourceOneFile::Read() {
    switch (m_state) {
    case LOAD_NOT_STARTED:
        if (!m_flags.Test(FLAG_ASYNCHRONOUS)) {
            TOneFile *file = new TOneFile(m_fileName.c_str(), NULL);
            if (file != NULL) {
                LoadFiles(file);
                delete file;
            }
            m_state = LOAD_FINISHED;
        } else {
            TOneFile *file = new TOneFile(NULL, NULL);
            if (file != NULL) {
                m_readParam.file = file;
                m_readParam.state = &m_state;
                const char *name = m_fileName.c_str();
                if (file->LoadOneFileAsync(name, OnArchiveRead, &m_readParam, 0, 0)) {
                    m_state = LOAD_READING;
                    InitManagerSingleton::Instance()->Register(this, 0, "ResourceOneFile");
                } else {
                    m_state = LOAD_FAILED;
                }
                delete file;
            } else {
                m_state = LOAD_FAILED;
            }
        }
        break;
    case LOAD_READING:
        break;
    case LOAD_READ:
        if (m_readParam.file != NULL) {
            LoadFiles(m_readParam.file);
            delete m_readParam.file;
            m_readParam.file = NULL;
            m_readParam.state = NULL;
            m_state = LOAD_FINISHED;
            InitManagerSingleton::Instance()->Unregister(this);
        }
        break;
    case LOAD_FINISHED:
    case LOAD_FAILED:
        break;
    }
}

void ResourceOneFile::Release() {
    UnloadFiles();
}

Resource::LoadState ResourceOneFile::GetLoadState() {
    return m_state;
}

void *ResourceOneFile::GetData(int index) {
    if (m_records != NULL) {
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

void *ResourceOneFile::GetData(const char *name) {
    for (int i = m_recordCount - 1; i >= 0; i--) {
        if (strcmp(m_records[i].name, name) == 0) {
            if (m_records[i].type == Record::TYPE_PTB_CCL) {
                return m_records[i].relocatableFile->m_data;
            }
            if (m_records[i].type == Record::TYPE_ADB) {
                return m_records[i].node;
            }
            return m_records[i].data;
        }
    }
    return NULL;
}

int ResourceOneFile::GetIndex(const char *name) {
    for (int i = m_recordCount - 1; i >= 0; i--) {
        if (strcmp(m_records[i].name, name) == 0) {
            return i + TOneFile::FIRST_FILE;
        }
    }
    return -1;
}

unsigned int ResourceOneFile::GetBoneId(int index) {
    int i = index - TOneFile::FIRST_FILE;
    if (m_records != NULL && m_records[i].type == Record::TYPE_BON_BOP) {
        return m_records[i].boneId;
    }
    return 0;
}

unsigned int ResourceOneFile::GetBoneId(const char *name) {
    for (int i = m_recordCount - 1; i >= 0; i--) {
        if (strcmp(m_records[i].name, name) == 0) {
            return m_records[i].boneId;
        }
    }
    return 0;
}

unsigned int ResourceOneFile::GetMotionId(int index) {
    int i = index - TOneFile::FIRST_FILE;
    if (m_records != NULL && m_records[i].type == Record::TYPE_MTN_MTP) {
        return m_records[i].motionId;
    }
    return 0;
}

unsigned int ResourceOneFile::GetMotionId(const char *name) {
    for (int i = m_recordCount - 1; i >= 0; i--) {
        if (strcmp(m_records[i].name, name) == 0) {
            return m_records[i].motionId;
        }
    }
    return 0;
}

KeyFrameMotion *ResourceOneFile::GetCameraMotion(int index) {
    int i = index - TOneFile::FIRST_FILE;
    if (m_records != NULL && m_records[i].data != NULL) {
        return GetKeyFrameMotion(static_cast<KeyFrameFile *>(m_records[i].data),
                                 KeyFrameMotion::TYPE_CAMERA);
    }
    return NULL;
}

/* A record with that name but no data does not end the search. */
KeyFrameMotion *ResourceOneFile::GetCameraMotion(const char *name) {
    for (int i = m_recordCount - 1; i >= 0; i--) {
        if (strcmp(m_records[i].name, name) == 0) {
            void *data = m_records[i].data;
            if (data != NULL) {
                return GetKeyFrameMotion(static_cast<KeyFrameFile *>(data),
                                         KeyFrameMotion::TYPE_CAMERA);
            }
        }
    }
    return NULL;
}

u32 ResourceOneFile::GetDataSize(int index) {
    if (m_records != NULL) {
        return m_records[index - TOneFile::FIRST_FILE].size;
    }
    return 0;
}

u32 ResourceOneFile::GetDataSize(const char *name) {
    for (int i = m_recordCount - 1; i >= 0; i--) {
        if (strcmp(m_records[i].name, name) == 0) {
            return m_records[i].size;
        }
    }
    return 0;
}

/* Allocates one record for each entry of file. The first scan loads .TXD entries in order until
 * one loads, makes its textures current and fills that record's data, type and size. The second
 * scan names every record and fills the others by the extensions of the entries' names; .SPL
 * entries and the other .TXD entries keep only their name. Returns false, before allocating,
 * when file is not loaded or has no entries. file must not be null. */
bool ResourceOneFile::LoadFiles(TOneFile *file) {
    OneFileHeader *header = file->GetHeader();
    int index;
    OneFileEntry *entry;
    if (!file->Exist()) {
        return false;
    }
    m_recordCount = header->entryCount;
    if (m_recordCount <= 0) {
        return false;
    }
    m_records = new Record[m_recordCount];

    for (int i = 0; i < m_recordCount; i++) {
        index = i + TOneFile::FIRST_FILE;
        entry = file->GetEntry(index);
        if (entry != NULL && nFileName::CheckFileExt(entry->name, ".TXD")) {
            RwTexDictionary *textures = file->OneFileLoadTextureDictionay(index, NULL, NULL);
            if (textures != NULL) {
                RwTexDictionarySetCurrent(textures);
                TextureManagerSingleton::Instance()->ChangeTextureFilterMode(
                    textures, rwFILTERLINEARMIPLINEAR);
                m_records[i].data = textures;
                m_records[i].type = Record::TYPE_TXD;
                m_records[i].size = entry->size;
                break;
            }
        }
    }

    for (int i = 0; i < m_recordCount; i++) {
        index = i + TOneFile::FIRST_FILE;
        entry = file->GetEntry(index);
        if (entry == NULL) {
            continue;
        }
        memset(m_records[i].name, 0, sizeof(m_records[i].name));
        strncpy(m_records[i].name, entry->name, sizeof(m_records[i].name) - 1);

        if (nFileName::CheckFileExt(entry->name, ".DFF")) {
            m_records[i].data = file->OneFileLoadClump(index, NULL, NULL);
            m_records[i].type = Record::TYPE_DFF;
            m_records[i].size = entry->size;
            VertexFormatsSingleton::Instance()->AttachToClump(
                static_cast<RpClump *>(m_records[i].data), 0);
            ReduceClumpEnvMapCoefficients(static_cast<RpClump *>(m_records[i].data));
        } else if (nFileName::CheckFileExt(entry->name, ".BON")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_BON_BOP;
            m_records[i].boneId =
                PackLoadEntry(static_cast<PackEntry *>(m_records[i].data), FreeBoneData);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".BOP")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_BON_BOP;
            m_records[i].boneId = PackLoadFile(m_records[i].data, FreeBoneData);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".MTN")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_MTN_MTP;
            m_records[i].motionId =
                MotionResourceLoadItem(m_records[i].data, m_records[i].name, FreeMotionData, 1);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".MTP")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_MTN_MTP;
            m_records[i].motionId = MotionResourceLoadGroup(m_records[i].data, FreeMotionData, 1);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".SPL") ||
                   nFileName::CheckFileExt(entry->name, ".TXD")) {
            /* Only the name is kept; the first .TXD was loaded above. */
        } else if (nFileName::CheckFileExt(entry->name, ".PTB") ||
                   nFileName::CheckFileExt(entry->name, ".CCL")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_PTB_CCL;
            m_records[i].relocatableFile = new RelocatableFile(m_records[i].data);
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".UVA")) {
            RtDict *uvAnimations = file->OneFileLoadUVAnim(index, NULL, NULL);
            RtDictSchemaSetCurrentDict(&lbl_8056D748, uvAnimations);
            m_records[i].data = uvAnimations;
            m_records[i].type = Record::TYPE_UVA;
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".SNB")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_SNB;
            PrepareKeyFrameFile(static_cast<KeyFrameFile *>(m_records[i].data));
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".EFD")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].type = Record::TYPE_EFD;
            m_records[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".ADB")) {
            m_records[i].data = file->OneFileLoadData(index, NULL, NULL);
            m_records[i].node =
                TTextureChangeManagerSingleton::Instance()->EntryAdsFile(m_records[i].data);
            m_records[i].type = Record::TYPE_ADB;
            m_records[i].size = entry->size;
        }
    }
    return true;
}

/* Releases every record by its type, texture dictionaries last, then frees the records and nulls
 * the pointer. The count stays, so a second call reads the null pointer (see m_records). */
bool ResourceOneFile::UnloadFiles() {
    if (m_recordCount <= 0) {
        return true;
    }

    for (int i = m_recordCount - 1; i >= 0; i--) {
        switch (m_records[i].type) {
        case Record::TYPE_BON_BOP:
            PackUnload(m_records[i].boneId);
            break;
        case Record::TYPE_MTN_MTP:
            MotionResourceUnloadGroup(m_records[i].motionId);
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
        case Record::TYPE_PTB_CCL:
            if (m_records[i].relocatableFile != NULL) {
                delete m_records[i].relocatableFile;
            }
            FreeMemory(m_records[i].data);
            break;
        case Record::TYPE_ADB:
            TTextureChangeManagerSingleton::Instance()->ReleaseAdsFile(m_records[i].node);
            break;
        case Record::TYPE_SNB:
        case Record::TYPE_EFD:
            if (m_records[i].data != NULL) {
                FreeMemory(m_records[i].data);
            }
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

    if (m_records != NULL) {
        delete[] m_records;
        m_records = NULL;
    }
    return true;
}
