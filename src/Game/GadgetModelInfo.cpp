/* GadgetModelInfo (class name from RTTI): the model of a gadget, with its parts, motions and
 * collision probes. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). Function names are placeholders unless
 * stated. */
/* Matching workaround: <string> comes ahead of GadgetModelInfo.h, which includes <list>. The
 * compiler generates the members of class templates in the order in which the templates are
 * declared, and the original has the message of std::string's constructor (USA (GUPE8P) 0x804C2AA8)
 * ahead of the one of the lists' allocators (0x804C2ACC). Revisit if the original include order is
 * found. */
#include <string>

#include "Game/GadgetModelInfo.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/ClumpUtility.h"
#include "Game/MotionBinding.h"
#include "Game/MotionUtility.h"
#include "Game/LandManager.h"
#include "Game/SetClumpWorld.h"
#include "Game/ToRwMatrix.h"
#include "Game/ClumpAttribute.h"
#include "Game/HandleUser.h"
#include "Game/TTextureChangeManager.h"
#include "Game/FrameRotationAxes.h"
#include "Game/RpAtomicMCC.h"
#include "Game/UnkModelAtomicState.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/CLIGHT.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/MotionControl.h"
#include "rw/rpworld.h"
#include <cstring>

using GadgetBuilder::CollisionSetting;
using GadgetBuilder::GadgetData;
using GadgetBuilder::MaterialSetting;
using GadgetBuilder::ModelPartInfo;
using GadgetBuilder::MotionInfo;

/* Flags that only fn_8015FA48 touches (clears, then sets bit 3); nothing in this file reads them
 * (purpose unknown, placeholder name). */
static UnkBitFlags_80014E04 lbl_805EF210;

/* The texture dictionary that a part's texture animation needs loaded. */
static const char *s_textureDictionary = "STG_GDT.TXD";

/* The values for the rotate orders and the culling groups of the probe table's entries: the order
 * that the attach methods store in the owner's character info, and the group they pass to the probe
 * factory. The indices are not checked. */
static const int s_rotateOrders[] = {0, 1, 2};
static const int s_cullingGroups[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 11};

/* The entry of the light table (CLIGHT) of each part kind (the word at 0x34 of a part's entry). */
static const int s_partLightEntries[] = {4, 5, 6, 7, 0, 1, 2, 3, 8, 9, 10, 11, 12, 13, 14, 15};

/* The world of each part group (the word at 0x30 of a part's entry). The PS2 release (SLUS-21261)
 * keeps these values in single bytes (0x7EA800). */
static const WorldIndex s_groupWorlds[] = {WORLD_OL, WORLD_O,  WORLD_OS, WORLD_OW, WORLD_D,
                                           WORLD_A,  WORLD_AF, WORLD_O,  WORLD_K,  WORLD_K,
                                           WORLD_G,  WORLD_GL, WORLD_M,  WORLD_N};

/* The three words a model part keeps in the game data of each of its atomics (placeholder name):
 * the entry of the light table that the part's render callback selects (-1 for none), the part's
 * resource entry and its colour state. The plugin keeps three 32-bit words (RpAtomicMCCSetUsrData
 * copies them, the stream callbacks save them); this view names them. Two of them are pointers, so
 * the view only fits targets with 32-bit pointers: a 64-bit port needs the plugin to keep these
 * members itself. */
struct UnkModelAtomicParams {
    UnkModelAtomicParams() : lightEntry(-1), entry(0), state(0) {}

    /* 0x0 */ int lightEntry;
    /* 0x4 */ const ModelPartInfo *entry;
    /* 0x8 */ UnkModelAtomicState *state;
};
CHECK_SIZEOF(UnkModelAtomicParams, 0xC);

/* Sets the material's colour to the part's colour state (an RpMaterialCallBack; behaviour from
 * its body). The state keeps the alpha first. */
static RpMaterial *fn_801643C8(RpMaterial *material, void *data) {
    UnkModelAtomicState *state = static_cast<UnkModelAtomicState *>(data);
    if (state != 0) {
        RwRGBA color;
        color.alpha = state->color[0];
        color.red = state->color[1];
        color.green = state->color[2];
        color.blue = state->color[3];
        material->color = color;
    }
    return material;
}

/* Sets the material's alpha to the byte data points to and keeps its other channels (an
 * RpMaterialCallBack; behaviour from its body). The compiler drops the three channels that are
 * written back unchanged, but only after it has chosen the registers: the alpha is in r6 (USA
 * (GUPE8P) 0x801643BC), not in r0. */
static RpMaterial *fn_801643B4(RpMaterial *material, void *data) {
    const u8 *alpha = static_cast<const u8 *>(data);
    if (alpha != 0) {
        const RwRGBA *oldColor = &material->color;
        RwRGBA color;
        color.alpha = *alpha;
        color.red = oldColor->red;
        color.green = oldColor->green;
        color.blue = oldColor->blue;
        material->color = color;
    }
    return material;
}

/* The render callback of a model part: selects the part's entry of the light table and, by bits 0
 * to 2 of the part's colour state, applies its colour or its alpha to the materials before calling
 * the atomic's own render callback (behaviour from its body). */
static RpAtomic *fn_801641EC(RpAtomic *atomic) {
    UnkModelAtomicParams *params =
        reinterpret_cast<UnkModelAtomicParams *>(RpAtomicMCCGetUsrData(atomic));
    if (params != 0) {
        if (params->lightEntry != -1) {
            CLIGHT *light = CLIGHT::Instance();
            light->SetCurrentNum(params->lightEntry);
            CLIGHT::Instance()->SetLightCurrent();
        }
        if (params->state != 0) {
            if (params->state->flags.Test(2)) {
                if (params->state->flags.Test(0)) {
                    if (atomic->geometry != 0) {
                        RpGeometryForAllMaterials(atomic->geometry, fn_801643C8, params->state);
                    }
                } else if (params->state->flags.Test(1)) {
                    u8 alpha = params->state->field_0xC[0];
                    RpGeometry *geometry = atomic->geometry;
                    if (geometry != 0) {
                        geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
                        RpGeometryForAllMaterials(geometry, fn_801643B4, &alpha);
                    }
                } else if (atomic->geometry != 0) {
                    atomic->geometry->flags &= ~rpGEOMETRYMODULATEMATERIALCOLOR;
                }
            } else if (params->state->flags.Test(0)) {
                if (atomic->geometry != 0) {
                    RpGeometryForAllMaterials(atomic->geometry, fn_801643C8, params->state);
                }
            }
        }
    }
    RpAtomicMCCGetCustomRenderCallBack(atomic)->renderCallBack(atomic);
    if (params != 0 && params->state != 0 && params->state->flags.Test(2) &&
        !params->state->flags.Test(0) && atomic->geometry != 0) {
        atomic->geometry->flags &= ~rpGEOMETRYMODULATEMATERIALCOLOR;
    }
    return atomic;
}

/* Copies the part's three words into the atomic's game data and puts the part's render callback
 * in front of the atomic's own, unless it is already there (an RpAtomicCallBack for
 * RpClumpForAllAtomics; behaviour from its body). */
static RpAtomic *fn_80164168(RpAtomic *atomic, void *data) {
    RpAtomicMCCSetUsrData(atomic, data, sizeof(UnkModelAtomicParams));
    OBJ_CUSTOMRENDER customRender;
    //! @bug customRender.data is left unset and its stack word is copied as it is; fn_801641EC
    //! never reads it. Builds without SHADOW_MATCHING clear it.
#ifndef SHADOW_MATCHING
    customRender.data = 0;
#endif
    customRender.renderCallBack = atomic->renderCallBack;
    if (customRender.renderCallBack == fn_801641EC) {
        return atomic;
    }
    RpAtomicMCCSetCustomRenderCallBack(atomic, &customRender);
    RpAtomicSetRenderCallBack(atomic, fn_801641EC);
    return atomic;
}

/* Stores the part's colour state in the atomic's game data (an RpAtomicCallBack for
 * RpClumpForAllAtomics; behaviour from its body). */
static RpAtomic *fn_80164128(RpAtomic *atomic, void *data) {
    UnkModelAtomicParams *params =
        reinterpret_cast<UnkModelAtomicParams *>(RpAtomicMCCGetUsrData(atomic));
    if (params != 0) {
        params->state = static_cast<UnkModelAtomicState *>(data);
    }
    return atomic;
}

/* Points the atomic's colour state at the atomic entry data and copies the entry's colour, then
 * sets bit 0 of the state's flags (an RpAtomicCallBack; behaviour from its body). */
static RpAtomic *fn_801640A4(RpAtomic *atomic, void *data) {
    const MaterialSetting *entry = static_cast<const MaterialSetting *>(data);
    UnkModelAtomicParams *params =
        reinterpret_cast<UnkModelAtomicParams *>(RpAtomicMCCGetUsrData(atomic));
    if (params != 0 && params->state != 0) {
        if (entry != 0) {
            UnkModelAtomicState *state = params->state;
            state->entry = entry;
            state->SetColor(entry->color);
        }
        params->state->flags.Set(0);
    }
    return atomic;
}

/* Detaches the atomic's colour state (an RpAtomicCallBack; behaviour from its body). */
static RpAtomic *fn_80164064(RpAtomic *atomic, void *data) {
    UnkModelAtomicParams *params =
        reinterpret_cast<UnkModelAtomicParams *>(RpAtomicMCCGetUsrData(atomic));
    if (params != 0) {
        params->state = 0;
    }
    return atomic;
}

/* Clears bit 0 of the part's colour state flags (an RpAtomicCallBack; behaviour from its body). */
static RpAtomic *fn_80164014(RpAtomic *atomic, void *data) {
    UnkModelAtomicParams *params =
        reinterpret_cast<UnkModelAtomicParams *>(RpAtomicMCCGetUsrData(atomic));
    if (params != 0 && params->state != 0) {
        params->state->flags.Reset(0);
    }
    return atomic;
}

GadgetModelInfo::GadgetModelInfo(ResourceKey key, int id) {
    field_0x70 = key;
    field_0x30 = static_cast<GadgetData *>(ResourceManager::Instance()->GetData(field_0x70, id));
    fn_80163D8C();
}

GadgetModelInfo::GadgetModelInfo(ResourceKey key, const char *fileName) {
    field_0x70 = key;
    field_0x30 =
        static_cast<GadgetData *>(ResourceManager::Instance()->GetData(field_0x70, fileName));
    fn_80163D8C();
}

void GadgetModelInfo::fn_80163D8C() {
    field_0x28 = 0;
    field_0x2C = 0;
    field_0x34 = 0;
    field_0x38 = 0.0f;
    field_0x3C.Clear();
    field_0x40 = 0.0f;
    field_0x44 = 1.0f;
    field_0x48 = 0.15f;
    field_0x2C = field_0x30->partCount;
    field_0x4C.clear();
    field_0x58.clear();
    field_0x64.clear();
}

/* Detaches the clumps' callbacks, the motions and the probes, and releases the parts, before the
 * members are destroyed. */
GadgetModelInfo::~GadgetModelInfo() {
    fn_8016232C();
    fn_80161880();
    fn_801604FC();
    fn_80162804();
}

/* Puts the clump of each part in its world: the world the clump's own data selects when bit 1 of
 * the word at 0x38 of its entry is set, otherwise the world of the entry's group (behaviour from
 * its body). */
void GadgetModelInfo::Attach() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         it++) {
        if (it->field_0x10->flags & ModelPartInfo::CLUMP_HAS_WORLD) {
            RpWorld *world =
                LandManager::Instance()->GetWorld(GetWorldIndex(GetClumpWorldParm(it->field_0x0)));
            SetClumpWorld(world, (*it).field_0x0);
        } else {
            RpWorld *world =
                LandManager::Instance()->GetWorld(s_groupWorlds[it->field_0x10->worldType]);
            SetClumpWorld(world, (*it).field_0x0);
        }
    }
}

void GadgetModelInfo::AttachToWorld(WorldIndex index) {
    RpWorld *world = LandManager::Instance()->GetWorld(index);
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         it++) {
        SetClumpWorld(world, (*it).field_0x0);
    }
}

/* Attaches each part whose entry has bit 0 of the word at 0x38 set to its parent: the frame with
 * the entry's parent frame id under a part whose entry's name equals the entry's parent name. The
 * first such part that has the frame is taken (behaviour from its body). */
void GadgetModelInfo::AttachChild() {
    for (std::list<UnkModelPartData>::iterator child = field_0x4C.begin();
         child != field_0x4C.end(); child++) {
        if (child->field_0x10->flags & ModelPartInfo::HAS_PARENT) {
            for (std::list<UnkModelPartData>::iterator parent = field_0x4C.begin();
                 parent != field_0x4C.end(); parent++) {
                if (strcmp(parent->field_0x10->name, child->field_0x10->parentName) == 0) {
                    RwFrame *frame = nRenderWare::SearchFrameFromFrameID(
                        parent->field_0x4, child->field_0x10->parentFrameId);
                    if (frame != 0) {
                        RwFrameAddChild(frame, child->field_0x4);
                        break;
                    }
                }
            }
        }
    }
}

/* Removes each part's clump from the world it is in. */
void GadgetModelInfo::fn_801635D8() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         it++) {
        RpWorld *world = RpClumpGetWorld(it->field_0x0);
        if (world != 0) {
            RpWorldRemoveClump(world, it->field_0x0);
        }
    }
}

/* Detaches each part attached to a parent (bit 0 of the word at 0x38 of its entry) from it. */
void GadgetModelInfo::fn_80163534() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         it++) {
        if ((it->field_0x10->flags & ModelPartInfo::HAS_PARENT) &&
            it->field_0x4->object.parent != 0) {
            RwFrameRemoveChild(it->field_0x4);
        }
    }
}

void GadgetModelInfo::fn_801633DC(const Matrix34 *matrix) {
    RwMatrix transform;
    ToRwMatrix(&transform, *matrix);
    RwMatrixUpdate(&transform);

    /* Places each part that is not attached to a parent and not held (bit 0 of its flags): its
     * base matrix, then the model matrix after it. */
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (!(it->field_0x10->flags & ModelPartInfo::HAS_PARENT) && !(it->field_0x18 & 1)) {
            RwFrameTransform(it->field_0x4, it->field_0x14, rwCOMBINEREPLACE);
            RwFrameTransform(it->field_0x4, &transform, rwCOMBINEPOSTCONCAT);
        }
    }

    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        Matrix34 motionMatrix;
        RwMatrixToMotionMatrix(&motionMatrix, &transform);
        stMtnSetMatrix(it->field_0x4.get(), &motionMatrix);
    }
}

void GadgetModelInfo::fn_80162FB0(float dt) {
    /* Reports the probes' contacts unless collisions are switched off (flags 0 and 1): the 0x10
     * callback when a probe starts touching, the 0x4 callback every frame it touches and the 0x1C
     * callback when it stops (bit 0 of the probe record's last word holds the touching state). */
    if (!field_0x3C.Test(0) && !field_0x3C.Test(1)) {
        ColliDetectArgs args;
        for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
             ++it) {
            SonicteamUSA::System::Collision::CollisionResultList *hits = it->probe->GetHits();
            if (hits != 0 && hits->Size() > 0) {
                if (!(it->field_0x10 & 1)) {
                    if (!field_0x10.IsEmpty()) {
                        args.m_hits = hits;
                        args.field_0x4 = this;
                        field_0x10(args);
                    }
                    it->field_0x10 |= 1;
                }
                if (!m_collisionCallback.IsEmpty()) {
                    args.m_hits = hits;
                    args.field_0x4 = this;
                    m_collisionCallback(args);
                }
            } else if (it->field_0x10 & 1) {
                if (!field_0x1C.IsEmpty()) {
                    args.m_hits = 0;
                    args.field_0x4 = this;
                    field_0x1C(args);
                }
                it->field_0x10 &= ~1;
            }
        }
    }

    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (!(it->field_0x1C & 1)) {
            if (!(it->field_0x1C & 2)) {
                stMtnUpdatePlayWork(it->field_0x4.get());
            }
            it->motionBinding->Update();
        }
    }
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (it->field_0x10->flags & ModelPartInfo::HAS_PARENT) {
            RwFrameUpdateObjects(it->field_0x4);
        }
    }

    if (field_0x3C.Test(0)) {
        if (field_0x38 > 0.0f) {
            field_0x38 -= dt;
        } else {
            field_0x3C.Reset(0);
        }
    }

    if (field_0x3C.Test(5)) {
        if (field_0x3C.Test(2)) {
            fn_8016271C();
        } else {
            fn_80162790();
        }
    } else if (field_0x3C.Test(4)) {
        field_0x40 -= dt;
        if (field_0x40 <= 0.0f) {
            field_0x40 = 0.0f;
            fn_80162644();
        } else if (field_0x3C.Test(2)) {
            fn_8016271C();
        } else {
            fn_80162790();
        }
    }

    /* Fades the model in (flag 9) or out (flag 8) by 0.98 of the step at 0x48 per frame. */
    if (field_0x3C.Test(7)) {
        if (field_0x3C.Test(9)) {
            field_0x44 += 0.98f * field_0x48;
            if (field_0x44 < 1.0f) {
                fn_8015FDD8(this, field_0x44);
            } else {
                field_0x44 = 1.0f;
                fn_8015FD10(this);
                field_0x3C.Reset(7);
                field_0x3C.Reset(9);
            }
        } else if (field_0x3C.Test(8)) {
            field_0x44 -= 0.98f * field_0x48;
            if (field_0x44 < 0.0f) {
                field_0x44 = 0.0f;
                fn_8015FDD8(this, field_0x44);
                field_0x3C.Reset(7);
                field_0x3C.Reset(8);
                field_0x3C.Set(10);
            } else {
                fn_8015FDD8(this, field_0x44);
            }
        }
    }
}

void GadgetModelInfo::fn_80162EF4() {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (!(it->field_0x1C & 2)) {
            stMtnUpdatePlayWork(it->field_0x4.get());
        }
        it->motionBinding->Update();
    }
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (it->field_0x10->flags & ModelPartInfo::HAS_PARENT) {
            RwFrameUpdateObjects(it->field_0x4);
        }
    }
}

bool GadgetModelInfo::fn_80162EA8(int arg0) {
    GadgetData *resource = field_0x30;
    if (resource != 0) {
        for (int i = 0; i < resource->modelCount; i++) {
            if (arg0 == resource->models[i].id) {
                return true;
            }
        }
    }
    return false;
}

UnkModelPartData::UnkModelPartData()
    : field_0x0(0), field_0x4(0), field_0x8(0), field_0x10(0), field_0x14(0), field_0x18(0),
      field_0x1C(0), field_0x20(0) {}

bool GadgetModelInfo::CreateModelSub(int index, bool arg1) {
    if (index > field_0x30->modelCount - 1) {
        return false;
    }
    field_0x28 = index;
    field_0x34 = &field_0x30->models[field_0x28];

    UnkModelPartData part;
    ResourceManager *resources = ResourceManager::Instance();
    for (int i = 0; i < field_0x34->partCount; i++) {
        part.field_0x10 = &field_0x30->parts[field_0x34->parts[i].index];
        part.field_0x0 =
            static_cast<RpClump *>(resources->GetData(field_0x70, part.field_0x10->clumpFile));
        if (part.field_0x10->uvAnimFile != 0) {
            part.field_0x8 = part.field_0x10->uvAnimFile;
            UnkRegistry_8010A458::Instance()->fn_801EB660(std::string(part.field_0x10->uvAnimFile),
                                                          part.field_0x0);
        } else {
            part.field_0x8 = 0;
        }
        part.field_0xC.Reset();
        RwTexDictionary *textures;
        if (part.field_0x10->textureAnimFile != 0 &&
            (textures = static_cast<RwTexDictionary *>(
                 resources->GetData(field_0x70, s_textureDictionary))) != 0) {
            RwTexDictionarySetCurrent(textures);
            UnkManagerNode_80013BC4 *node = static_cast<UnkManagerNode_80013BC4 *>(
                resources->GetData(field_0x70, part.field_0x10->textureAnimFile));
            part.field_0xC = TTextureChangeManagerSingleton::Instance()->fn_8004F9E8(
                part.field_0x0, node, part.field_0x10->textureAnimFile, true, 0);
        }
        part.field_0x0 = RpClumpClone(part.field_0x0);
        part.field_0x4 = static_cast<RwFrame *>(part.field_0x0->object.parent);
        part.field_0x18 = 0;
        part.field_0x14 = new RwMatrix;
        part.field_0x1C = new UnkModelAtomicState;
        if (arg1) {
            part.field_0x1C->flags.Set(2);
        }
        ApplyClumpObjParm(part.field_0x0);

        UnkModelAtomicParams params;
        params.entry = part.field_0x10;
        params.lightEntry = s_partLightEntries[part.field_0x10->lightType];
        RpClumpForAllAtomics(part.field_0x0, fn_80164168, &params);
        RpClumpForAllAtomics(part.field_0x0, fn_80164128, part.field_0x1C);

        const ModelPartInfo *entry = part.field_0x10;
        RwMatrixRotate(part.field_0x14, &s_zAxis, entry->angleZ, rwCOMBINEREPLACE);
        RwMatrixRotate(part.field_0x14, &s_xAxis, entry->angleX, rwCOMBINEPOSTCONCAT);
        RwMatrixRotate(part.field_0x14, &s_yAxis, entry->angleY, rwCOMBINEPOSTCONCAT);
        RwMatrixTranslate(part.field_0x14, &entry->position, rwCOMBINEPOSTCONCAT);
        field_0x4C.push_back(part);
    }
    Attach();
    AttachChild();
    return true;
}

bool GadgetModelInfo::CreateModel(int arg0, bool arg1) {
    for (int i = 0; i < field_0x30->modelCount; i++) {
        if (arg0 == field_0x30->models[i].id) {
            return CreateModelSub(i, arg1);
        }
    }
    return false;
}

bool GadgetModelInfo::CreateModel(const char *name, bool arg1) {
    if (name == 0) {
        return false;
    }
    for (int i = 0; i < field_0x30->modelCount; i++) {
        if (strcmp(field_0x30->models[i].name, name) == 0) {
            return CreateModelSub(i, arg1);
        }
    }
    return false;
}

void UnkModelPartData::fn_80162944() {
    if (field_0x20 != 0) {
        delete field_0x20;
        field_0x20 = 0;
    }
    if (field_0x14 != 0) {
        delete field_0x14;
        field_0x14 = 0;
    }
    if (field_0x1C != 0) {
        delete field_0x1C;
        field_0x1C = 0;
    }
    field_0x0 = 0;
    field_0x4 = 0;
    field_0x8 = 0;
    field_0xC.Reset();
    field_0x10 = 0;
    field_0x18 = 0;
}

/* Releases the model's parts and their registry references (behaviour inferred). */
void GadgetModelInfo::fn_80162804() {
    fn_80163534();
    fn_801635D8();
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (it->field_0x8 != 0) {
            UnkRegistry_8010A458::Instance()->fn_801EB550(std::string(it->field_0x8));
        }
        if (it->field_0x0 != 0) {
            RpClumpForAllAtomics(it->field_0x0, fn_80164064, 0);
            RpWorld *world = RpClumpGetWorld(it->field_0x0);
            if (world != 0) {
                RpWorldRemoveClump(world, it->field_0x0);
            }
            RpClumpDestroy(it->field_0x0);
        }
        it->fn_80162944();
    }
    field_0x4C.clear();
    field_0x3C.Reset(2);
}

void GadgetModelInfo::fn_80162790() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (it->field_0x0 != 0) {
            objRpClumpForAllAtomicsToHide(it->field_0x0);
        }
    }
    field_0x3C.Set(2);
}

void GadgetModelInfo::fn_8016271C() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (it->field_0x0 != 0) {
            objRpClumpForAllAtomicsToRender(it->field_0x0);
        }
    }
    field_0x3C.Reset(2);
}

bool GadgetModelInfo::fn_801626F4() {
    return field_0x3C.Test(2);
}

const char *fn_801626D8(GadgetModelInfo *model) {
    if (model->field_0x34 != 0) {
        return model->field_0x34->name;
    }
    return 0;
}

void GadgetModelInfo::fn_8016268C(float arg0) {
    if (arg0 < 0.0f) {
        field_0x40 = 0.0f;
        field_0x3C.Set(5);
    } else {
        field_0x40 = arg0;
        field_0x3C.Set(4);
    }
}

/* Ends the timed state of flags 4 and 5 (behaviour from its body). */
void GadgetModelInfo::fn_80162644() {
    field_0x3C.Reset(5);
    field_0x3C.Reset(4);
    fn_8016271C();
}

int GadgetModelInfo::fn_801625D8(int arg0, bool arg1) {
    if (arg0 < 0) {
        arg0 = field_0x2C - 1;
    }
    if (arg0 > field_0x2C - 1) {
        arg0 = 0;
    }
    fn_80162804();
    CreateModelSub(arg0, arg1);
    return arg0;
}

bool GadgetModelInfo::EnableMaterialSettingSub(int index) {
    const MaterialSetting *entry = &field_0x30->materialSettings[index];
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (strcmp(entry->partName, it->field_0x10->name) == 0) {
            if (entry->mode == MaterialSetting::MODE_MATERIAL) {
                /* The entry's colour bytes (alpha first) as fractions of 255. */
                RwRGBAReal color;
                color.alpha = entry->color.alpha / 255.0f;
                color.red = entry->color.red / 255.0f;
                color.green = entry->color.green / 255.0f;
                color.blue = entry->color.blue / 255.0f;
                objRpClumpForAllMaterialsToChangeMaterialColor(it->field_0x0, &color);
                return true;
            }
            if (entry->mode == MaterialSetting::MODE_RENDER) {
                objRpClumpForAllGeometrysToModulateMaterialColor(it->field_0x0);
                RpClumpForAllAtomics(it->field_0x0, fn_801640A4,
                                     const_cast<MaterialSetting *>(entry));
                return true;
            }
        }
    }
    return false;
}

bool GadgetModelInfo::EnableMaterialSetting(int arg0) {
    for (int i = 0; i < field_0x30->materialSettingCount; i++) {
        if (arg0 == field_0x30->materialSettings[i].id) {
            return EnableMaterialSettingSub(i);
        }
    }
    return false;
}

bool GadgetModelInfo::EnableMaterialSetting(const char *name) {
    if (name == 0) {
        return false;
    }
    for (int i = 0; i < field_0x30->materialSettingCount; i++) {
        if (strcmp(field_0x30->materialSettings[i].name, name) == 0) {
            return EnableMaterialSettingSub(i);
        }
    }
    return false;
}

void GadgetModelInfo::fn_8016232C() {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        RpClumpForAllAtomics(it->field_0x0, fn_80164014, 0);
    }
}

UnkModelAtomicState *GadgetModelInfo::fn_80162298(int arg0) {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        UnkModelAtomicState *state = it->field_0x1C;
        bool found = state->entry != 0 ? arg0 == state->entry->id : false;
        if (found) {
            return state;
        }
    }
    return 0;
}

UnkModelAtomicState *GadgetModelInfo::fn_801621F0(const char *name) {
    if (name == 0) {
        return 0;
    }
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        UnkModelAtomicState *state = it->field_0x1C;
        bool found = state->entry != 0 ? strcmp(state->entry->name, name) == 0 : false;
        if (found) {
            return it->field_0x1C;
        }
    }
    return 0;
}

bool GadgetModelInfo::EnableCollisionSettingSub(int index, boost::weak_ptr<CharInfo> info) {
    if (field_0x30->collisionSettingCount <= 0) {
        return false;
    }
    if (index < 0 || index >= field_0x30->collisionSettingCount) {
        return false;
    }

    const CollisionSetting *entry = &field_0x30->collisionSettings[index];
    void *collision = ResourceManager::Instance()->GetData(field_0x70, entry->fileName);
    if (collision != 0) {
        UnkModelProbeData probe;
        probe.name = entry->name;
        probe.probe = WorldSingleton::Instance()->fn_800C81F4(
            info, collision, s_cullingGroups[entry->cullingGroup], 0);
        probe.resource = entry;
        field_0x64.push_back(probe);

        boost::shared_ptr<CharInfo> owner = info.lock();
        if (owner.get() != 0) {
            owner->m_rotateOrder = s_rotateOrders[entry->rotateOrder];
        }
        return true;
    }
    return false;
}

bool GadgetModelInfo::EnableCollisionSetting(int arg0, const boost::weak_ptr<CharInfo> &info) {
    if (info.expired()) {
        return false;
    }
    for (int i = 0; i < field_0x30->collisionSettingCount; i++) {
        if (arg0 == field_0x30->collisionSettings[i].id) {
            return EnableCollisionSettingSub(i, info);
        }
    }
    return false;
}

bool GadgetModelInfo::EnableCollisionSetting(const char *nodeName,
                                             const boost::weak_ptr<CharInfo> &info) {
    if (nodeName == 0 || info.expired()) {
        return false;
    }
    for (int i = 0; i < field_0x30->collisionSettingCount; i++) {
        if (strcmp(field_0x30->collisionSettings[i].name, nodeName) == 0) {
            return EnableCollisionSettingSub(i, info);
        }
    }
    return false;
}

bool GadgetModelInfo::EnableCollisionSetting(int index, boost::weak_ptr<CharInfo> info,
                                             _stMtnPlayWork *motion) {
    const CollisionSetting *entry = &field_0x30->collisionSettings[index];
    void *collision = ResourceManager::Instance()->GetData(field_0x70, entry->fileName);
    if (collision != 0) {
        UnkModelProbeData probe;
        probe.name = entry->name;
        probe.probe = WorldSingleton::Instance()->fn_800C7F7C(
            info, collision, motion, s_cullingGroups[entry->cullingGroup], 0);
        probe.resource = entry;
        field_0x64.push_back(probe);

        boost::shared_ptr<CharInfo> owner = info.lock();
        if (owner.get() != 0) {
            owner->m_rotateOrder = s_rotateOrders[entry->rotateOrder];
        }
        return true;
    }
    return false;
}

bool GadgetModelInfo::EnableCollisionSetting(int arg0, const boost::weak_ptr<CharInfo> &info,
                                             int arg2) {
    _stMtnPlayWork *motion = 0;
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg2 == it->field_0x18->id) {
            motion = it->field_0x4.get();
        }
    }
    if (motion == 0) {
        return false;
    }
    for (int i = 0; i < field_0x30->collisionSettingCount; i++) {
        if (arg0 == field_0x30->collisionSettings[i].id) {
            return EnableCollisionSetting(i, info, motion);
        }
    }
    return false;
}

bool GadgetModelInfo::EnableCollisionSetting(const char *name,
                                             const boost::weak_ptr<CharInfo> &info,
                                             const char *motionName) {
    if (name == 0 || motionName == 0) {
        return false;
    }
    _stMtnPlayWork *motion = 0;
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (strcmp(it->field_0x18->name, motionName) == 0) {
            motion = it->field_0x4.get();
        }
    }
    if (motion == 0) {
        return false;
    }
    for (int i = 0; i < field_0x30->collisionSettingCount; i++) {
        if (strcmp(field_0x30->collisionSettings[i].name, name) == 0) {
            return EnableCollisionSetting(i, info, motion);
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80161A24(int arg0) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            it->fn_8016193C();
            field_0x64.erase(it);
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::fn_8016198C(const char *name) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            it->fn_8016193C();
            field_0x64.erase(it);
            return true;
        }
    }
    return false;
}

void UnkModelProbeData::fn_8016193C() {
    if (probe.get() != 0) {
        WorldSingleton::Instance()->fn_800C78B0(&probe);
    }
    name = 0;
    field_0x10 = 0;
    resource = 0;
}

/* Hands every probe back to the world and empties the probe list. */
void GadgetModelInfo::fn_80161880() {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        it->fn_8016193C();
    }
    field_0x64.clear();
}

void GadgetModelInfo::fn_801617D0(int arg0, int arg1, float arg2, float arg3, float arg4) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            it->probe->SetSize(arg2, arg1, arg3, arg4);
        }
    }
}

void GadgetModelInfo::fn_80161740(int arg0, const Vector3 *vector, int selector) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            it->probe->UnkSlot17(vector, selector);
        }
    }
}

void *fn_801616CC(GadgetModelInfo *model, int id) {
    for (int i = 0; i < model->field_0x30->collisionSettingCount; i++) {
        const CollisionSetting *entry = &model->field_0x30->collisionSettings[i];
        if (id == entry->id) {
            return ResourceManager::Instance()->GetData(model->field_0x70, entry->fileName);
        }
    }
    return 0;
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
GadgetModelInfo::fn_80161614(int arg0) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe;
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            probe = it->probe;
            return probe;
        }
    }
    return probe;
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
GadgetModelInfo::fn_80161518(const char *name) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe;
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            probe = it->probe;
            return probe;
        }
    }
    return probe;
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
GadgetModelInfo::fn_80161428(int arg0) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack;
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            attack = WorldSingleton::Instance()->fn_800C4374(it->probe);
            return attack;
        }
    }
    return attack;
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
GadgetModelInfo::fn_80161334(const char *name) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack;
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            attack = WorldSingleton::Instance()->fn_800C4374(it->probe);
            return attack;
        }
    }
    return attack;
}

void GadgetModelInfo::fn_80161308(float arg0) {
    field_0x38 = arg0;
    field_0x3C.Set(0);
}

void GadgetModelInfo::fn_801612E0() {
    field_0x3C.Set(1);
}

void GadgetModelInfo::fn_801612B8() {
    field_0x3C.Reset(1);
}

void GadgetModelInfo::fn_80161230(int arg0, int arg1) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            it->probe->UnkSlot2(arg1);
        }
    }
}

void GadgetModelInfo::fn_801611A4(const char *name, int arg1) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            it->probe->UnkSlot2(arg1);
        }
    }
}

void GadgetModelInfo::fn_8016111C(int arg0, int arg1) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (arg0 == it->resource->id) {
            it->probe->UnkSlot1(arg1);
        }
    }
}

void GadgetModelInfo::fn_80161090(const char *name, int arg1) {
    for (std::list<UnkModelProbeData>::iterator it = field_0x64.begin(); it != field_0x64.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            it->probe->UnkSlot1(arg1);
        }
    }
}

void GadgetModelInfo::fn_8016108C() {}

UnkModelMotionData::UnkModelMotionData()
    : field_0x0(0), motionBinding(0), field_0x10(0), motionId(0), field_0x18(0), field_0x1C(0) {}

bool GadgetModelInfo::SetupMotionSub(int index) {
    const MotionInfo *resource = &field_0x30->motions[index];
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        if (strcmp(resource->partName, it->field_0x10->name) == 0) {
            /* One motion per part: bit 0 of the part's flags marks a part that has one. */
            if (it->field_0x18 & 1) {
                return false;
            }

            unsigned int id = fn_804106C0(resource->boneName);
            const char *extension = strchr(resource->motionFile, '.');
            bool isMotionPack;
            if (extension != 0 && strncmp(extension, ".MTP", 4) == 0) {
                isMotionPack = true;
            } else {
                isMotionPack = false;
            }
            unsigned int motionId;
            if (isMotionPack) {
                motionId =
                    ResourceManager::Instance()->GetMotionId(field_0x70, resource->motionFile);
            } else {
                motionId = fn_80412738(resource->motionName);
            }

            _stMtnPlayWork *control = stMtnCreatePlayWork(id, 1);
            MotionBinding *motionBinding = new MotionBinding(it->field_0x0, control);

            UnkModelMotionData motion;
            motion.field_0x0 = resource->name;
            motion.field_0x4 = boost::shared_ptr<_stMtnPlayWork>(control, stMtnDestroyPlayWork);
            motion.field_0x10 = id;
            motion.motionId = motionId;
            motion.motionBinding = motionBinding;
            motion.field_0x18 = resource;
            field_0x58.push_back(motion);
            it->field_0x18 |= 1;
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::SetupMotion(int arg0) {
    for (int i = 0; i < field_0x30->motionCount; i++) {
        if (arg0 == field_0x30->motions[i].id) {
            return SetupMotionSub(i);
        }
    }
    return false;
}

bool GadgetModelInfo::SetupMotion(const char *name) {
    if (name == 0) {
        return false;
    }
    for (int i = 0; i < field_0x30->motionCount; i++) {
        if (strcmp(field_0x30->motions[i].name, name) == 0) {
            return SetupMotionSub(i);
        }
    }
    return false;
}

/* Requests a model motion selected by the resource entry's identifier (behaviour inferred). */
bool GadgetModelInfo::fn_80160B18(int arg0) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        UnkModelMotionData &entry = *it;
        if (arg0 == entry.field_0x18->id) {
            stMtnRequestSingleMotion(entry.field_0x4.get(), static_cast<u16>(entry.motionId));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80160A84(int arg0, int arg1) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        UnkModelMotionData &entry = *it;
        if (arg0 == entry.field_0x18->id) {
            stMtnRequestSingleMotion(entry.field_0x4.get(),
                                     static_cast<u16>(arg1 + entry.motionId - 1));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::fn_801609F8(const char *name) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        UnkModelMotionData &entry = *it;
        if (strcmp(entry.field_0x0, name) == 0) {
            stMtnRequestSingleMotion(entry.field_0x4.get(), static_cast<u16>(entry.motionId));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::fn_80160960(const char *name, int arg1) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        UnkModelMotionData &entry = *it;
        if (strcmp(entry.field_0x0, name) == 0) {
            stMtnRequestSingleMotion(entry.field_0x4.get(),
                                     static_cast<u16>(arg1 + entry.motionId - 1));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::fn_801608AC(int arg0, int arg1) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        UnkModelMotionData &entry = *it;
        if (arg0 == entry.field_0x18->id) {
            u16 motion = arg1 + entry.motionId - 1;
            stMtnRequestSingleMotion(entry.field_0x4.get(), motion);
            MotionRange range;
            fn_804125F4(&range, motion);
            stMtnRequestCurrentFrame(entry.field_0x4.get(), 0, range.endFrame);
            return true;
        }
    }
    return false;
}

void GadgetModelInfo::fn_8016082C(int arg0) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg0 == it->field_0x18->id) {
            stMtnControlWorkFlag(it->field_0x4.get(), 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_SET);
        }
    }
}

void GadgetModelInfo::fn_801607A8(const char *name) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (strcmp(it->field_0x0, name) == 0) {
            stMtnControlWorkFlag(it->field_0x4.get(), 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_SET);
        }
    }
}

/* Clears a motion record and deletes its motion binding (name inferred). Matching workaround: the
 * original calls the list iterator's operator* out of line here, which happens when the record is
 * passed through an inline function; written inline in the loop, the dereference is inlined.
 * fn_80160670 shows the same out-of-line call. Revisit if an out-of-line copy of this helper or a
 * member with this body turns up. */
static inline void releaseMotion(UnkModelMotionData &motion) {
    motion.field_0x0 = 0;
    if (motion.motionBinding != 0) {
        delete motion.motionBinding;
        motion.motionBinding = 0;
    }
    motion.field_0x10 = 0;
    motion.motionId = 0;
    motion.field_0x18 = 0;
    motion.field_0x1C = 0;
}

/* Destroys the motion with id arg0 as fn_801604FC does for every motion, and removes it from the
 * motion list. */
void GadgetModelInfo::fn_80160670(int arg0) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg0 == it->field_0x18->id) {
            for (std::list<UnkModelPartData>::iterator part = field_0x4C.begin();
                 part != field_0x4C.end(); ++part) {
                if (strcmp(it->field_0x18->partName, part->field_0x10->name) == 0) {
                    part->field_0x18 &= ~1;
                    break;
                }
            }
            releaseMotion(*it);
            field_0x58.erase(it);
            return;
        }
    }
}

/* Destroys every motion: clears bit 0 of the flags of the part the motion plays on, releases the
 * motion record and empties the motion list. */
void GadgetModelInfo::fn_801604FC() {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        for (std::list<UnkModelPartData>::iterator part = field_0x4C.begin();
             part != field_0x4C.end(); ++part) {
            if (strcmp(it->field_0x18->partName, part->field_0x10->name) == 0) {
                part->field_0x18 &= ~1;
                break;
            }
        }
        releaseMotion(*it);
    }
    field_0x58.clear();
}

void GadgetModelInfo::fn_80160480(int arg0) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg0 == it->field_0x18->id) {
            it->field_0x1C |= 1;
            return;
        }
    }
}

void GadgetModelInfo::fn_80160400(const char *name) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (strcmp(it->field_0x0, name) == 0) {
            it->field_0x1C |= 1;
            return;
        }
    }
}

void GadgetModelInfo::fn_80160384(int arg0) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg0 == it->field_0x18->id) {
            it->field_0x1C &= ~1;
            return;
        }
    }
}

boost::weak_ptr<_stMtnPlayWork> GadgetModelInfo::fn_801602B4(int arg0) {
    boost::weak_ptr<_stMtnPlayWork> control;
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (arg0 == it->field_0x18->id) {
            control = boost::weak_ptr<_stMtnPlayWork>(it->field_0x4);
            return control;
        }
    }
    return control;
}

boost::weak_ptr<_stMtnPlayWork> GadgetModelInfo::fn_801601A0(const char *name) {
    boost::weak_ptr<_stMtnPlayWork> control;
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (strcmp(it->field_0x0, name) == 0) {
            control = boost::weak_ptr<_stMtnPlayWork>(it->field_0x4);
            return control;
        }
    }
    return control;
}

s32 GadgetModelInfo::GetMotionID(const char *name) {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        if (strcmp(it->field_0x0, name) == 0) {
            return it->motionId;
        }
    }
    return 0;
}

bool GadgetModelInfo::fn_80160040(int arg0) {
    boost::weak_ptr<_stMtnPlayWork> control = fn_801602B4(arg0);
    if (!control.expired()) {
        boost::shared_ptr<_stMtnPlayWork> locked = control.lock();
        if (locked.get() != 0) {
            return stMtnControlWorkFlag(locked.get(), 0, 3, ST_MTN_FLAG_CTRL_READ);
        }
    }
    return false;
}

void GadgetModelInfo::fn_8015FF60() {
    for (std::list<UnkModelMotionData>::iterator it = field_0x58.begin(); it != field_0x58.end();
         ++it) {
        stMtnControlWorkFlag(it->field_0x4.get(), 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
    }
}

int fn_8015FF44(GadgetModelInfo *model) {
    if (model->field_0x30 != 0) {
        return model->field_0x30->modelCount;
    }
    return 0;
}

/* Starts or updates a fade (flag 6): on the first call the parts leave their worlds and move into
 * the world WORLD_AL, then every part with a colour state gets bit 1 of its flags and the alpha
 * 255 * fraction (truncated as an int, then stored in the alpha byte). */
void fn_8015FDD8(GadgetModelInfo *model, float fraction) {
    if (!model->field_0x3C.Test(6)) {
        model->fn_801635D8();
        model->AttachToWorld(WORLD_AL);
        int alpha = 255.0f * fraction;
        for (std::list<UnkModelPartData>::iterator it = model->field_0x4C.begin();
             it != model->field_0x4C.end(); ++it) {
            if (it->field_0x1C != 0) {
                (*it).field_0x1C->SetAlpha(alpha);
                (*it).field_0x1C->EnableAlpha();
            }
        }
        model->field_0x3C.Set(6);
    } else {
        int alpha = 255.0f * fraction;
        for (std::list<UnkModelPartData>::iterator it = model->field_0x4C.begin();
             it != model->field_0x4C.end(); ++it) {
            if (it->field_0x1C != 0) {
                (*it).field_0x1C->SetAlpha(alpha);
            }
        }
    }
}

/* Ends a fade: clears bit 1 of every colour state's flags, puts the parts back into their own
 * worlds and clears flag 6. */
void fn_8015FD10(GadgetModelInfo *model) {
    if (model->field_0x3C.Test(6)) {
        for (std::list<UnkModelPartData>::iterator it = model->field_0x4C.begin();
             it != model->field_0x4C.end(); ++it) {
            if (it->field_0x1C != 0) {
                (*it).field_0x1C->DisableAlpha();
            }
        }
        model->fn_801635D8();
        model->Attach();
        model->field_0x3C.Reset(6);
    }
}

void GadgetModelInfo::fn_8015FC94(float arg0) {
    field_0x3C.Set(7);
    field_0x3C.Set(8);
    field_0x3C.Reset(10);
    if (arg0 > 0.0f) {
        field_0x48 = arg0;
    } else {
        field_0x48 = 0.15f;
    }
}

void GadgetModelInfo::fn_8015FC20(float arg0) {
    field_0x3C.Set(7);
    field_0x3C.Set(9);
    field_0x44 = 0.0f;
    if (arg0 > 0.0f) {
        field_0x48 = arg0;
    } else {
        field_0x48 = 0.15f;
    }
}

bool GadgetModelInfo::fn_8015FBF8() {
    return field_0x3C.Test(10);
}

/* Matching workaround: stands in for a function that the linker removed. The copies of end and
 * begin of the probe list (USA (GUPE8P) 0x8015FB84 to 0x8015FBF7) stand behind fn_8015FA78's copies
 * of the same functions of the part list, and fn_8015FA78 does not use the probe list. The compiler
 * puts an inline function's copy behind the first function that calls it, and it generates a file's
 * last function first, so there was a function here that walked the probes. The PS2 release
 * (SLUS-21261) has the copies at the same place (0x2E1960 to 0x2E19B7). What the function did with
 * a probe is not known. Revisit if a build that keeps it turns up. */
void UnkDeadStripped_8015FB84(GadgetModelInfo *model) {
    for (std::list<UnkModelProbeData>::iterator it = model->field_0x64.begin();
         it != model->field_0x64.end(); ++it) {
    }
}

void GadgetModelInfo::fn_8015FA78(UnkModelPart_8015FA78 *(*callback)(UnkModelPart_8015FA78 *part,
                                                                     void *userData),
                                  void *userData) {
    for (std::list<UnkModelPartData>::iterator it = field_0x4C.begin(); it != field_0x4C.end();
         ++it) {
        UnkModelPart_8015FA78 part;
        part.clump = it->field_0x0;
        part.name = it->field_0x10->name;
        part.field_0x8 = it->field_0x10->id;
        if (callback(&part, userData) == 0) {
            break;
        }
    }
}

void fn_8015FA48(void) {
    lbl_805EF210.Clear();
    lbl_805EF210.Set(3);
}

boost::shared_ptr<GadgetModelInfo> fn_8015F9D8(ResourceKey key, int id) {
    boost::shared_ptr<GadgetModelInfo> model(new GadgetModelInfo(key, id));
    return model;
}

boost::shared_ptr<GadgetModelInfo> fn_8015F800(ResourceKey key, const char *fileName) {
    boost::shared_ptr<GadgetModelInfo> model(new GadgetModelInfo(key, fileName));
    return model;
}

ModelPartInfo *GadgetModelInfo::fn_8015F7BC(int arg0) {
    GadgetData *resource = field_0x30;
    if (resource != 0) {
        for (int i = 0; i < resource->partCount; i++) {
            if (arg0 == resource->parts[i].id) {
                return &resource->parts[i];
            }
        }
    }
    return 0;
}
