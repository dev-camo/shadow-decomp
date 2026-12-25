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
#include "Game/UnkCameraResource_80011CE8.h"
#include "Game/TOneFile.h"
#include "Game/AllocateMemory.h"
/* The order of these three headers sets the order of the singletons' instance pointers in .sbss
 * (TTextureChangeManager's, InitManager's, then 0x80014534's, as in the original). */
#include "Game/UnkObject_80014534.h"
#include "Game/InitManager.h"
#include "Game/TTextureChangeManager.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/UnkTable_8040E61C.h"
#include "Game/UnkVertexFormats_800144C8.h"
#include "Game/fn_80410630_pack.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/ClumpUtility.h"
#include "rw/rpuvanim.h"
#include "rw/rpworld.h"
#include "rw/rtdict.h"
#include "rw/rwcore.h"

/* The callbacks are defined before the constructor: this file's functions are emitted in reverse
 * order, and the game has them right after the constructor and its string copies (USA
 * 0x80014DAC). */
void fn_80014DE4(void *data) {
    FreeMemory(data);
}

void fn_80014DC4(void *data) {
    FreeMemory(data);
}

void fn_80014DAC(void *user) {
    if (user != NULL) {
        *static_cast<UnkArchiveRead_80014DAC *>(user)->state = 2;
    }
}

ResourceOneFile::ResourceOneFile(const char *name, bool asynchronous) {
    field_0x20.file = 0;
    field_0x20.state = 0;
    field_0x8 = name;
    field_0x4 = 0;
    field_0x1C.Clear();
    if (asynchronous) {
        field_0x1C.Set(0);
    }
}

/* Destroys only the name: the records stay allocated unless UnloadFiles ran first. */
ResourceOneFile::~ResourceOneFile() {}

/* State 0 loads the archive: at once, or (flag 0) by starting a read that fn_80014DAC moves to
 * state 2, where the records are filled. Both paths delete the file object right after they
 * used it; the asynchronous one does so while the read it started is queued, and state 2 later
 * loads from field_0x20.file and deletes it again (behaviour as in the game's code). */
void ResourceOneFile::Read() {
    switch (field_0x4) {
    case 0:
        if (!field_0x1C.Test(0)) {
            TOneFile *file = new TOneFile(field_0x8.c_str(), NULL);
            if (file != NULL) {
                LoadFiles(file);
                delete file;
            }
            field_0x4 = 3;
        } else {
            TOneFile *file = new TOneFile(NULL, NULL);
            if (file != NULL) {
                field_0x20.file = file;
                field_0x20.state = &field_0x4;
                const char *name = field_0x8.c_str();
                if (file->LoadOneFileAsync(name, fn_80014DAC, &field_0x20, 0, 0)) {
                    field_0x4 = 1;
                    fn_8025D1C4(InitManagerSingleton::Instance(), this, 0, "ResourceOneFile");
                } else {
                    field_0x4 = 4;
                }
                delete file;
            } else {
                field_0x4 = 4;
            }
        }
        break;
    case 2:
        if (field_0x20.file != NULL) {
            LoadFiles(field_0x20.file);
            delete field_0x20.file;
            field_0x20.file = NULL;
            field_0x20.state = NULL;
            field_0x4 = 3;
            fn_8025D144(InitManagerSingleton::Instance(), this);
        }
        break;
    case 3:
        break;
    }
}

void ResourceOneFile::UnkSlot2() {
    UnloadFiles();
}

int ResourceOneFile::UnkSlot3() {
    return field_0x4;
}

void *ResourceOneFile::GetData(int index) {
    if (field_0x14 != NULL) {
        if (field_0x14[index - 2].type == UnkResourceOneFileRecord::TYPE_PTB_CCL) {
            return field_0x14[index - 2].table->field_0x14;
        }
        if (field_0x14[index - 2].type == UnkResourceOneFileRecord::TYPE_ADB) {
            return field_0x14[index - 2].node;
        }
        return field_0x14[index - 2].data;
    }
    return NULL;
}

void *ResourceOneFile::GetData(const char *name) {
    for (int i = field_0x18 - 1; i >= 0; i--) {
        if (strcmp(field_0x14[i].name, name) == 0) {
            if (field_0x14[i].type == UnkResourceOneFileRecord::TYPE_PTB_CCL) {
                return field_0x14[i].table->field_0x14;
            }
            if (field_0x14[i].type == UnkResourceOneFileRecord::TYPE_ADB) {
                return field_0x14[i].node;
            }
            return field_0x14[i].data;
        }
    }
    return NULL;
}

int ResourceOneFile::UnkSlot12(const char *name) {
    for (int i = field_0x18 - 1; i >= 0; i--) {
        if (strcmp(field_0x14[i].name, name) == 0) {
            return i + 2;
        }
    }
    return -1;
}

unsigned int ResourceOneFile::GetBoneId(int index) {
    int i = index - 2;
    if (field_0x14 != NULL && field_0x14[i].type == UnkResourceOneFileRecord::TYPE_BON_BOP) {
        return field_0x14[i].boneId;
    }
    return 0;
}

unsigned int ResourceOneFile::GetBoneId(const char *name) {
    for (int i = field_0x18 - 1; i >= 0; i--) {
        if (strcmp(field_0x14[i].name, name) == 0) {
            return field_0x14[i].boneId;
        }
    }
    return 0;
}

unsigned int ResourceOneFile::GetMotionId(int index) {
    int i = index - 2;
    if (field_0x14 != NULL && field_0x14[i].type == UnkResourceOneFileRecord::TYPE_MTN_MTP) {
        return field_0x14[i].motionId;
    }
    return 0;
}

unsigned int ResourceOneFile::GetMotionId(const char *name) {
    for (int i = field_0x18 - 1; i >= 0; i--) {
        if (strcmp(field_0x14[i].name, name) == 0) {
            return field_0x14[i].motionId;
        }
    }
    return 0;
}

void *ResourceOneFile::GetCameraMotion(int index) {
    int i = index - 2;
    if (field_0x14 != NULL && field_0x14[i].data != NULL) {
        return fn_80011CE8(static_cast<UnkCameraResource_80011CE8 *>(field_0x14[i].data), 2);
    }
    return NULL;
}

/* A record with that name but no data does not end the search. */
void *ResourceOneFile::GetCameraMotion(const char *name) {
    for (int i = field_0x18 - 1; i >= 0; i--) {
        if (strcmp(field_0x14[i].name, name) == 0) {
            void *data = field_0x14[i].data;
            if (data != NULL) {
                return fn_80011CE8(static_cast<UnkCameraResource_80011CE8 *>(data), 2);
            }
        }
    }
    return NULL;
}

u32 ResourceOneFile::UnkSlot13(int index) {
    if (field_0x14 != NULL) {
        return field_0x14[index - 2].size;
    }
    return 0;
}

u32 ResourceOneFile::UnkSlot14(const char *name) {
    for (int i = field_0x18 - 1; i >= 0; i--) {
        if (strcmp(field_0x14[i].name, name) == 0) {
            return field_0x14[i].size;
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
    field_0x18 = header->entryCount;
    if (field_0x18 <= 0) {
        return false;
    }
    field_0x14 = new UnkResourceOneFileRecord[field_0x18];

    for (int i = 0; i < field_0x18; i++) {
        index = i + 2;
        entry = file->GetEntry(index);
        if (entry != NULL && nFileName::CheckFileExt(entry->name, ".TXD")) {
            RwTexDictionary *textures = file->OneFileLoadTextureDictionay(index, NULL, NULL);
            if (textures != NULL) {
                RwTexDictionarySetCurrent(textures);
                fn_80039618(UnkObjectSingleton_80014534::Instance(), textures, 6);
                field_0x14[i].data = textures;
                field_0x14[i].type = UnkResourceOneFileRecord::TYPE_TXD;
                field_0x14[i].size = entry->size;
                break;
            }
        }
    }

    for (int i = 0; i < field_0x18; i++) {
        index = i + 2;
        entry = file->GetEntry(index);
        if (entry == NULL) {
            continue;
        }
        memset(field_0x14[i].name, 0, sizeof(field_0x14[i].name));
        strncpy(field_0x14[i].name, entry->name, sizeof(field_0x14[i].name) - 1);

        if (nFileName::CheckFileExt(entry->name, ".DFF")) {
            field_0x14[i].data = file->OneFileLoadClump(index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileRecord::TYPE_DFF;
            field_0x14[i].size = entry->size;
            UnkVertexFormatsSingleton_800144C8::Instance()->AttachToClump(
                static_cast<RpClump *>(field_0x14[i].data), 0);
            ReduceClumpEnvMapCoefficients(static_cast<RpClump *>(field_0x14[i].data));
        } else if (nFileName::CheckFileExt(entry->name, ".BON")) {
            field_0x14[i].data = file->OneFileLoadData(index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileRecord::TYPE_BON_BOP;
            field_0x14[i].boneId =
                fn_804109C4(static_cast<PackEntry *>(field_0x14[i].data), fn_80014DE4);
            field_0x14[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".BOP")) {
            field_0x14[i].data = file->OneFileLoadData(index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileRecord::TYPE_BON_BOP;
            field_0x14[i].boneId = fn_804108F0(field_0x14[i].data, fn_80014DE4);
            field_0x14[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".MTN")) {
            field_0x14[i].data = file->OneFileLoadData(index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileRecord::TYPE_MTN_MTP;
            field_0x14[i].motionId =
                fn_80412BFC(field_0x14[i].data, field_0x14[i].name, fn_80014DC4, 1);
            field_0x14[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".MTP")) {
            field_0x14[i].data = file->OneFileLoadData(index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileRecord::TYPE_MTN_MTP;
            field_0x14[i].motionId = fn_80412B74(field_0x14[i].data, fn_80014DC4, 1);
            field_0x14[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".SPL") ||
                   nFileName::CheckFileExt(entry->name, ".TXD")) {
            /* Only the name is kept; the first .TXD was loaded above. */
        } else if (nFileName::CheckFileExt(entry->name, ".PTB") ||
                   nFileName::CheckFileExt(entry->name, ".CCL")) {
            field_0x14[i].data = file->OneFileLoadData(index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileRecord::TYPE_PTB_CCL;
            field_0x14[i].table = new UnkTable_8040E61C(field_0x14[i].data);
            field_0x14[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".UVA")) {
            RtDict *uvAnimations = file->OneFileLoadUVAnim(index, NULL, NULL);
            RtDictSchemaSetCurrentDict(&lbl_8056D748, uvAnimations);
            field_0x14[i].data = uvAnimations;
            field_0x14[i].type = UnkResourceOneFileRecord::TYPE_UVA;
            field_0x14[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".SNB")) {
            field_0x14[i].data = file->OneFileLoadData(index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileRecord::TYPE_SNB;
            fn_80010648(field_0x14[i].data);
            field_0x14[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".EFD")) {
            field_0x14[i].data = file->OneFileLoadData(index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileRecord::TYPE_EFD;
            field_0x14[i].size = entry->size;
        } else if (nFileName::CheckFileExt(entry->name, ".ADB")) {
            field_0x14[i].data = file->OneFileLoadData(index, NULL, NULL);
            field_0x14[i].node =
                TTextureChangeManagerSingleton::Instance()->EntryAdsFile(field_0x14[i].data);
            field_0x14[i].type = UnkResourceOneFileRecord::TYPE_ADB;
            field_0x14[i].size = entry->size;
        }
    }
    return true;
}

/* Releases every record by its type, texture dictionaries last, then frees the records and nulls
 * the pointer. The count stays, so a second call reads the null pointer (see field_0x14). */
bool ResourceOneFile::UnloadFiles() {
    if (field_0x18 <= 0) {
        return true;
    }

    for (int i = field_0x18 - 1; i >= 0; i--) {
        switch (field_0x14[i].type) {
        case UnkResourceOneFileRecord::TYPE_BON_BOP:
            fn_804107EC(field_0x14[i].boneId);
            break;
        case UnkResourceOneFileRecord::TYPE_MTN_MTP:
            fn_804129D4(field_0x14[i].motionId);
            break;
        case UnkResourceOneFileRecord::TYPE_DFF: {
            RpWorld *world = RpClumpGetWorld(static_cast<RpClump *>(field_0x14[i].data));
            if (world != NULL) {
                RpWorldRemoveClump(world, static_cast<RpClump *>(field_0x14[i].data));
            }
            RpClumpDestroy(static_cast<RpClump *>(field_0x14[i].data));
            break;
        }
        case UnkResourceOneFileRecord::TYPE_TXD:
            continue;
        case UnkResourceOneFileRecord::TYPE_UVA:
            if (field_0x14[i].data != NULL) {
                RtDictDestroy(static_cast<RtDict *>(field_0x14[i].data));
            }
            break;
        case UnkResourceOneFileRecord::TYPE_PTB_CCL:
            if (field_0x14[i].table != NULL) {
                delete field_0x14[i].table;
            }
            FreeMemory(field_0x14[i].data);
            break;
        case UnkResourceOneFileRecord::TYPE_ADB:
            TTextureChangeManagerSingleton::Instance()->fn_8004FE00(field_0x14[i].node);
            break;
        case UnkResourceOneFileRecord::TYPE_SNB:
        case UnkResourceOneFileRecord::TYPE_EFD:
            if (field_0x14[i].data != NULL) {
                FreeMemory(field_0x14[i].data);
            }
            break;
        }
        field_0x14[i].data = NULL;
        field_0x14[i].node = NULL;
        field_0x14[i].table = NULL;
        field_0x14[i].type = UnkResourceOneFileRecord::TYPE_NONE;
        field_0x14[i].size = 0;
    }

    for (int i = field_0x18 - 1; i >= 0; i--) {
        if (field_0x14[i].type == UnkResourceOneFileRecord::TYPE_TXD) {
            fn_802E0600(static_cast<RwTexDictionary *>(field_0x14[i].data));
            field_0x14[i].data = NULL;
            field_0x14[i].table = NULL;
            field_0x14[i].type = UnkResourceOneFileRecord::TYPE_NONE;
            field_0x14[i].size = 0;
        }
    }

    if (field_0x14 != NULL) {
        delete[] field_0x14;
        field_0x14 = NULL;
    }
    return true;
}
