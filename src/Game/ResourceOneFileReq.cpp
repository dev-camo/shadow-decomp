/* ResourceOneFileReq (class name from RTTI; file name inferred from the class; USA (GUPE8P)
 * 0x80069AA0..0x8006C090). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * NonMatching: 71/72 functions have identical instructions in exact original order across all three
 * regions (pinned objdiff-cli 3.8.3 reports 71/72 at 100.00%, 9,468/9,712 code bytes). The
 * remaining function is register-only:
 * - UnkSlot1 (USA 0x8006B090, 244 bytes, 98.93%): r30/r31 swap between the archive pointer and the
 *   array-allocation entry count.
 * Raw section sizes as emitted (original in brackets; all three regions): .text 0x4A4C (0x25F0; 189
 * vs 72 functions, adding 117 weak copies from Chao::CSD::CProject, std::string,
 * UnkManagerSingleton_80013BC4 and Resource that the link discards), .ctors 0x4 (0x4), .rodata
 * 0x2E4 (0x88; extra weak RTTI/template strings), .data 0x16C (0x80; extra weak vtables), .bss
 * 0x70 (0x18; extra weak singleton/destructor records), .sdata 0x50 (0x10; extra weak RTTI
 * records), .sbss 0x11 (0; extra weak singleton guards/pointers), .sdata2 0x9A writable (0xA0
 * read-only; same string literals). */
#include "Game/ResourceOneFileReq.h"
#include "Game/CSD/csdmProject.h"
#include "Game/Singleton.h"
#include "Game/UnkArchive_8004CA28.h"
#include "Game/UnkFile_8004CFB0.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkManager_80013BC4.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/UnkTable_8040E61C.h"
#include "Game/UnkVertexFormats_800144C8.h"
#include "Game/fn_8003815C.h"
#include "Game/fn_8006_resource_list.h"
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

UnkResourceRequestList_80575EE4 lbl_80575EE4;

struct UnkTexNode_8006B7C8 {
    /* 0x0 */ RwTexture *texture;
    /* 0x4 */ UnkTexNode_8006B7C8 *prev;
    /* 0x8 */ UnkTexNode_8006B7C8 *next;
};
CHECK_SIZEOF(UnkTexNode_8006B7C8, 0xC);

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

extern "C" {
RwTexture *fn_8006B7C8(RwTexture *texture, void *data) {
    UnkTexNode_8006B7C8 *head = static_cast<UnkTexNode_8006B7C8 *>(data);
    const char *name = texture->name;
    if (strrchr(name, '.') == NULL && strstr(name, "_tgt") == NULL) {
        UnkTexNode_8006B7C8 *node = new UnkTexNode_8006B7C8;
        node->texture = texture;
        node->prev = head->prev;
        node->next = NULL;
        head->prev = node;
        node->prev->next = node;
    }
    return texture;
}

RpAtomic *fn_8006B638(RpAtomic *atomic, void *data) {
    UnkTexNode_8006B7C8 *head = static_cast<UnkTexNode_8006B7C8 *>(data);
    RpGeometry *geometry = atomic->geometry;
    u32 count = geometry->matList.numMaterials;
    RwTexture *fxTex;
    RpMaterial *material;
    for (u32 i = 0; i < count; i++) {
        material = geometry->matList.materials[i];
        RwTexture *texture = material->texture;
        if (texture != NULL) {
            UnkTexNode_8006B7C8 *it = head->next;
            while (it != NULL) {
                UnkTexNode_8006B7C8 *node = it;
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
            case 2:
                fxTex = RpMatFXMaterialGetEnvMapTexture(material);
                break;
            case 1:
                fxTex = RpMatFXMaterialGetBumpMapTexture(material);
                break;
            case 4:
            case 6:
                fxTex = RpMatFXMaterialGetDualTexture(material);
                break;
            }
            if (fxTex != NULL) {
                UnkTexNode_8006B7C8 *it = head->next;
                while (it != NULL) {
                    UnkTexNode_8006B7C8 *node = it;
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

void fn_8006B618(void *data) {
    fn_80049B34(data);
}

void fn_8006B5F8(void *data) {
    fn_80049B34(data);
}

void fn_8006B5A0(void) {
    lbl_80575EE4.reserve(0x200);
    lbl_80575EE4.clear();
}

void fn_8006B50C(int id, int arg1) {
    UnkResourceRequest_8006B384 req;
    req.field_0x0 = id;
    strcpy(req.field_0xC, "");
    req.field_0x4 = 0;
    req.field_0x8 = arg1;
    UnkResourceRequestList_80575EE4::iterator it =
        std::find(lbl_80575EE4.begin(), lbl_80575EE4.end(), req);
    if (it == lbl_80575EE4.end()) {
        lbl_80575EE4.push_back(req);
    }
}

void fn_8006B474(const char *fileName, int arg1) {
    UnkResourceRequest_8006B384 req;
    req.field_0x0 = 0;
    strcpy(req.field_0xC, fileName);
    req.field_0x4 = 1;
    req.field_0x8 = arg1;
    UnkResourceRequestList_80575EE4::iterator it =
        std::find(lbl_80575EE4.begin(), lbl_80575EE4.end(), req);
    if (it == lbl_80575EE4.end()) {
        lbl_80575EE4.push_back(req);
    }
}
}

ResourceOneFileReq::ResourceOneFileReq(const char *name,
                                       UnkResourceRequestList_80575EE4 *requests) {
    field_0x8 = name;
    field_0x4 = 0;
    field_0x14 = NULL;
    field_0x18 = 0;
    int count = requests->size();
    field_0x1C.reserve(0x200);
    for (int i = 0; i < count; i++) {
        field_0x1C.push_back((*requests)[i]);
    }
}

ResourceOneFileReq::~ResourceOneFileReq() {}

/* Matching workaround: single-use static inline helpers (boundary and names inferred) for
 * LoadFiles' UnkTexNode_8006B7C8 sentinel list. Writing both bodies inline in LoadFiles leaves 10
 * register differences across all three regions: five in the sentinel setup (USA 0x8006A388,
 * 0x8006A39C, 0x8006A3A0, 0x8006A3A4, 0x8006A3AC: r24 instead of r25) and five in the cleanup loop
 * (USA 0x8006ACA8, 0x8006ACB0, 0x8006ACB4, 0x8006ACBC, 0x8006ACC8: r24 instead of r27). Extracting
 * CreateTexList alone fixes the five setup words (99.95%) and extracting DestroyTexList alone fixes
 * the five cleanup words (99.95%); both together match LoadFiles at 100.00%. DestroyTexList
 * requires texList != NULL (guarded at the call site in portable builds). Revisit if another unit
 * reveals the original helper or intrusive-list type used to build and free this sentinel list. */
static inline UnkTexNode_8006B7C8 *CreateTexList(RwTexDictionary *textures) {
    UnkTexNode_8006B7C8 *head = new UnkTexNode_8006B7C8();
    head->texture = NULL;
    head->prev = head;
    head->next = NULL;
    RwTexDictionaryForAllTextures(textures, fn_8006B7C8, head);
    return head;
}

static inline void DestroyTexList(UnkTexNode_8006B7C8 *texList) {
    UnkTexNode_8006B7C8 *it = texList->next;
    while (it != NULL) {
        UnkTexNode_8006B7C8 *node = it;
        fn_802E05CC(it->texture);
        it = it->next;
        delete node;
    }
    delete texList;
}

/* Original leaks the 0x58-byte UnkFile_8004CFB0 when fn_8004CAF8 fails, and also when the archive
 * has no entries (returning early with field_0x4 still 0 so the next call reopens the archive). */
void ResourceOneFileReq::UnkSlot1() {
    UnkFile_8004CFB0 *file;
    switch (field_0x4) {
    case 0:
        file = new UnkFile_8004CFB0(field_0x8.c_str(), NULL);
        if (file != NULL && fn_8004CAF8(file)) {
            field_0x18 = file->m_header->m_entryCount;
            if (field_0x18 <= 0) {
                return;
            }
            field_0x14 = new UnkResourceOneFileReqRecord[field_0x18];
            LoadBinRequests(file);
            LoadFiles(file);
            delete file;
        }
        field_0x4 = 3;
        break;
    case 3:
    case 4:
        break;
    }
}

void ResourceOneFileReq::UnkSlot2() {
    UnloadFiles();
}

int ResourceOneFileReq::UnkSlot3() {
    return field_0x4;
}

void *ResourceOneFileReq::UnkSlot4(int index) {
    if (field_0x14 != NULL) {
        if (field_0x14[index - 2].type == UnkResourceOneFileReqRecord::TYPE_BIN) {
            return field_0x14[index - 2].table->fn_8040E4BC("SCENE");
        }
        if (field_0x14[index - 2].type == UnkResourceOneFileReqRecord::TYPE_PTB_CCL) {
            return field_0x14[index - 2].table->field_0x14;
        }
        if (field_0x14[index - 2].type == UnkResourceOneFileReqRecord::TYPE_ADB) {
            return field_0x14[index - 2].node;
        }
        return field_0x14[index - 2].data;
    }
    return NULL;
}

void *ResourceOneFileReq::UnkSlot5(const char *name) {
    for (int i = 0; i < field_0x18; i++) {
        if (strcmp(field_0x14[i].name, name) == 0) {
            return UnkSlot4(i + 2);
        }
    }
    return NULL;
}

int ResourceOneFileReq::UnkSlot12(const char *name) {
    for (int i = 0; i < field_0x18; i++) {
        if (strcmp(field_0x14[i].name, name) == 0) {
            return i + 2;
        }
    }
    return -1;
}

unsigned int ResourceOneFileReq::UnkSlot6(int index) {
    if (field_0x14 != NULL &&
        field_0x14[index - 2].type == UnkResourceOneFileReqRecord::TYPE_BON_BOP) {
        return field_0x14[index - 2].packId;
    }
    return 0;
}

unsigned int ResourceOneFileReq::UnkSlot7(const char *name) {
    for (int i = field_0x18 - 1; i >= 0; i--) {
        if (strcmp(field_0x14[i].name, name) == 0) {
            return field_0x14[i].packId;
        }
    }
    return 0;
}

unsigned int ResourceOneFileReq::UnkSlot8(int index) {
    if (field_0x14 != NULL &&
        field_0x14[index - 2].type == UnkResourceOneFileReqRecord::TYPE_MTN_MTP) {
        return field_0x14[index - 2].motionId;
    }
    return 0;
}

unsigned int ResourceOneFileReq::UnkSlot9(const char *name) {
    for (int i = field_0x18 - 1; i >= 0; i--) {
        if (strcmp(field_0x14[i].name, name) == 0) {
            return field_0x14[i].motionId;
        }
    }
    return 0;
}

void *ResourceOneFileReq::UnkSlot10(int index) {
    return NULL;
}

void *ResourceOneFileReq::UnkSlot11(const char *name) {
    return NULL;
}

u32 ResourceOneFileReq::UnkSlot13(int index) {
    if (field_0x14 != NULL) {
        return field_0x14[index - 2].size;
    }
    return 0;
}

u32 ResourceOneFileReq::UnkSlot14(const char *name) {
    for (int i = 0; i < field_0x18; i++) {
        if (strcmp(field_0x14[i].name, name) == 0) {
            return UnkSlot13(i + 2);
        }
    }
    return 0;
}

bool ResourceOneFileReq::LoadFiles(UnkFile_8004CFB0 *file) {
    UnkTexNode_8006B7C8 *texList = NULL;
    int index;
    UnkArchiveEntry_8004CA28 *entry;
    for (int i = 0; i < field_0x18; i++) {
        index = i + 2;
        entry = fn_8004CA28(file, index);
        if (entry != NULL && HasExtension(entry->name, ".TXD")) {
            RwTexDictionary *textures = fn_8004BF40(file, index, NULL, NULL);
            if (textures != NULL) {
                RwTexDictionarySetCurrent(textures);
                fn_80038B58(textures, 6);
                strncpy(field_0x14[i].name, entry->name, sizeof(field_0x14[i].name) - 1);
                field_0x14[i].data = textures;
                field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_TXD;
                field_0x14[i].size = entry->field_0x2C;
                texList = CreateTexList(textures);
                break;
            }
        }
    }

    for (UnkResourceRequestList_80575EE4::iterator it = field_0x1C.begin(); it != field_0x1C.end();
         ++it) {
        if (it->field_0x8 == 1) {
            continue;
        }
        int index;
        if (it->field_0x4 & 1) {
            index = fn_8004C910(file, it->field_0xC);
        } else {
            index = it->field_0x0;
        }
        UnkArchiveEntry_8004CA28 *entry = fn_8004CA28(file, index);
        if (entry == NULL) {
            continue;
        }
        int i = index - 2;
        memset(field_0x14[i].name, 0, sizeof(field_0x14[i].name));
        strncpy(field_0x14[i].name, entry->name, sizeof(field_0x14[i].name) - 1);

        if (HasExtension(entry->name, ".DFF")) {
            field_0x14[i].data = fn_8004BB24(file, index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_DFF;
            field_0x14[i].size = entry->field_0x2C;
            if (texList != NULL) {
                RpClumpForAllAtomics(static_cast<RpClump *>(field_0x14[i].data), fn_8006B638,
                                     texList);
            }
            UnkVertexFormatsSingleton_800144C8::Instance()->AttachToClump(
                static_cast<RpClump *>(field_0x14[i].data), 0);
            fn_8003815C(static_cast<RpClump *>(field_0x14[i].data));
        } else if (HasExtension(entry->name, ".RP2")) {
            field_0x14[i].data = fn_8004BB24(file, index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_DFF;
            field_0x14[i].size = entry->field_0x2C;
            fn_8003815C(static_cast<RpClump *>(field_0x14[i].data));
        } else if (HasExtension(entry->name, ".BON")) {
            field_0x14[i].data = fn_8004C358(file, index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_BON_BOP;
            field_0x14[i].packId =
                fn_804109C4(static_cast<PackEntry *>(field_0x14[i].data), fn_8006B618);
            field_0x14[i].size = entry->field_0x2C;
        } else if (HasExtension(entry->name, ".BOP")) {
            field_0x14[i].data = fn_8004C358(file, index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_BON_BOP;
            field_0x14[i].packId = fn_804108F0(field_0x14[i].data, fn_8006B618);
            field_0x14[i].size = entry->field_0x2C;
        } else if (HasExtension(entry->name, ".MTN")) {
            field_0x14[i].data = fn_8004C358(file, index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_MTN_MTP;
            field_0x14[i].motionId =
                fn_80412BFC(field_0x14[i].data, field_0x14[i].name, fn_8006B5F8, 1);
            field_0x14[i].size = entry->field_0x2C;
        } else if (HasExtension(entry->name, ".MTP")) {
            field_0x14[i].data = fn_8004C358(file, index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_MTN_MTP;
            field_0x14[i].motionId = fn_80412B74(field_0x14[i].data, fn_8006B5F8, 1);
            field_0x14[i].size = entry->field_0x2C;
        } else if (HasExtension(entry->name, ".UVA")) {
            RtDict *uvAnimations = fn_8004B70C(file, index, NULL, NULL);
            RtDictSchemaSetCurrentDict(&lbl_8056D748, uvAnimations);
            field_0x14[i].data = uvAnimations;
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_UVA;
            field_0x14[i].size = entry->field_0x2C;
        } else if (HasExtension(entry->name, ".PTB") || HasExtension(entry->name, ".CCL")) {
            field_0x14[i].data = fn_8004C358(file, index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_PTB_CCL;
            field_0x14[i].table = new UnkTable_8040E61C(field_0x14[i].data);
            field_0x14[i].size = entry->field_0x2C;
        } else if (HasExtension(entry->name, ".SPL") || HasExtension(entry->name, ".TXD")) {
            /* Only the name is kept. */
        } else if (HasExtension(entry->name, ".DMA")) {
            field_0x14[i].data = fn_8004ADB0(file, index, NULL, NULL);
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_DMA;
            field_0x14[i].size = entry->field_0x2C;
        } else if (HasExtension(entry->name, ".SNCP") || HasExtension(entry->name, ".GNCP") ||
                   HasExtension(entry->name, ".XNCP")) {
            /* Original assumes the allocation succeeds and calls project->Load unchecked. */
            Chao::CSD::CProject *project = new Chao::CSD::CProject();
            void *buf = fn_8004C358(file, index, NULL, NULL);
            if (buf != NULL) {
                project->Load(buf, entry->field_0x2C, NULL);
                fn_80049B34(buf);
            }
            field_0x14[i].data = project;
            field_0x14[i].size = sizeof(Chao::CSD::CProject);
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_CSD;
        } else if (HasExtension(entry->name, ".ADB")) {
            field_0x14[i].data = fn_8004C358(file, index, NULL, NULL);
            field_0x14[i].node =
                fn_8004FE88(UnkManagerSingleton_80013BC4::Instance(), field_0x14[i].data);
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_ADB;
            field_0x14[i].size = entry->field_0x2C;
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

bool ResourceOneFileReq::LoadBinRequests(UnkFile_8004CFB0 *file) {
    UnkArchiveEntry_8004CA28 *entry;
    for (UnkResourceRequestList_80575EE4::iterator it = field_0x1C.begin(); it != field_0x1C.end();
         ++it) {
        if (it->field_0x8 != 1) {
            continue;
        }
        int index;
        if (it->field_0x4 & 1) {
            index = fn_8004C910(file, it->field_0xC);
        } else {
            index = it->field_0x0;
        }
        entry = fn_8004CA28(file, index);
        if (entry == NULL) {
            continue;
        }
        int i = index - 2;
        strncpy(field_0x14[i].name, entry->name, sizeof(field_0x14[i].name) - 1);
        if (HasExtension(entry->name, ".BIN")) {
            void *buf = fn_80049B90(entry->field_0x2C, 2);
            fn_8004C748(file, index, buf, NULL, NULL);
            field_0x14[i].data = buf;
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_BIN;
            UnkTable_8040E61C *table = new UnkTable_8040E61C(buf);
            field_0x14[i].table = table;
            AddBinDependencies(static_cast<UnkBinTable_80069C7C *>(table->field_0x14), file);
            field_0x14[i].size = entry->field_0x2C;
        }
    }
    return true;
}

bool ResourceOneFileReq::UnloadFiles() {
    if (field_0x18 <= 0) {
        return true;
    }

    for (int i = field_0x18 - 1; i >= 0; i--) {
        switch (field_0x14[i].type) {
        case UnkResourceOneFileReqRecord::TYPE_BON_BOP:
            fn_804107EC(field_0x14[i].packId);
            break;
        case UnkResourceOneFileReqRecord::TYPE_MTN_MTP:
            fn_804129D4(field_0x14[i].motionId);
            break;
        case UnkResourceOneFileReqRecord::TYPE_DFF: {
            RpWorld *world = RpClumpGetWorld(static_cast<RpClump *>(field_0x14[i].data));
            if (world != NULL) {
                RpWorldRemoveClump(world, static_cast<RpClump *>(field_0x14[i].data));
            }
            RpClumpDestroy(static_cast<RpClump *>(field_0x14[i].data));
            break;
        }
        case UnkResourceOneFileReqRecord::TYPE_TXD:
            continue;
        case UnkResourceOneFileReqRecord::TYPE_UVA:
            if (field_0x14[i].data != NULL) {
                RtDictDestroy(static_cast<RtDict *>(field_0x14[i].data));
            }
            break;
        case UnkResourceOneFileReqRecord::TYPE_BIN:
            if (field_0x14[i].table != NULL) {
                delete field_0x14[i].table;
            }
            fn_80049B34(field_0x14[i].data);
            break;
        case UnkResourceOneFileReqRecord::TYPE_PTB_CCL:
            if (field_0x14[i].table != NULL) {
                delete field_0x14[i].table;
            }
            fn_80049B34(field_0x14[i].data);
            break;
        case UnkResourceOneFileReqRecord::TYPE_DMA:
            RpDMorphAnimationDestroy(static_cast<RpDMorphAnimation *>(field_0x14[i].data));
            break;
        case UnkResourceOneFileReqRecord::TYPE_CSD:
            if (field_0x14[i].data != NULL) {
                delete static_cast<Chao::CSD::CProject *>(field_0x14[i].data);
            }
            break;
        case UnkResourceOneFileReqRecord::TYPE_ADB:
            fn_8004FE00(UnkManagerSingleton_80013BC4::Instance(), field_0x14[i].node);
            break;
        }
        field_0x14[i].data = NULL;
        field_0x14[i].node = NULL;
        field_0x14[i].table = NULL;
        field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_NONE;
        field_0x14[i].size = 0;
    }

    for (int i = field_0x18 - 1; i >= 0; i--) {
        if (field_0x14[i].type == UnkResourceOneFileReqRecord::TYPE_TXD) {
            fn_802E0600(static_cast<RwTexDictionary *>(field_0x14[i].data));
            field_0x14[i].data = NULL;
            field_0x14[i].table = NULL;
            field_0x14[i].type = UnkResourceOneFileReqRecord::TYPE_NONE;
            field_0x14[i].size = 0;
        }
    }

    if (field_0x14 != NULL) {
        delete[] field_0x14;
        field_0x14 = NULL;
    }
    return true;
}

void ResourceOneFileReq::AddBinDependencies(UnkBinTable_80069C7C *table, UnkFile_8004CFB0 *file) {
    if (table == NULL || file == NULL) {
        return;
    }
    UnkBinEntry0_80069C7C *e0;
    for (int i = 0; i < table->field_0x4; i++) {
        e0 = &table->field_0x0[i];
        if (e0->field_0x8 != NULL) {
            int idx = fn_8004C910(file, e0->field_0x8);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
        if (e0->field_0xC != NULL) {
            int idx = fn_8004C910(file, e0->field_0xC);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
        if (e0->field_0x4 != NULL) {
            int idx = fn_8004C910(file, e0->field_0x4);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
    }
    for (int i = 0; i < table->field_0x1C; i++) {
        if (table->field_0x18[i].field_0x4 != NULL) {
            int idx = fn_8004C910(file, table->field_0x18[i].field_0x4);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
    }
    UnkBinEntry10_80069C7C *e10;
    for (int i = 0; i < table->field_0x14; i++) {
        e10 = &table->field_0x10[i];
        if (e10->field_0x8 != NULL) {
            int idx = fn_8004C910(file, e10->field_0x8);
            if (idx != -1) {
                AddIndexRequest(idx);
            }
        }
        if (e10->field_0x10 != NULL) {
            int idx = fn_8004C910(file, e10->field_0x10);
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
    UnkResourceRequest_8006B384 req;
    req.field_0x0 = index;
    strcpy(req.field_0xC, "");
    req.field_0x4 = 0;
    req.field_0x8 = 0;
    UnkResourceRequestList_80575EE4::iterator it =
        std::find(field_0x1C.begin(), field_0x1C.end(), req);
    if (it == field_0x1C.end()) {
        field_0x1C.push_back(req);
    }
}
