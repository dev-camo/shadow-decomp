/* The models of a gadget. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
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
#include "Game/MaterialState.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/CLIGHT.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/CharaColliManager.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/MotionControl.h"
#include "rw/rpworld.h"
#include <cstdint>
#include <cstring>

using GadgetBuilder::CollisionSetting;
using GadgetBuilder::GadgetData;
using GadgetBuilder::MaterialSetting;
using GadgetBuilder::ModelPartInfo;
using GadgetBuilder::MotionInfo;

/* InitializeFlags sets flag 3, and nothing reads it (purpose unknown). */
static UnkBitFlags_80014E04 s_flags;

/* The texture dictionary that a part's texture animation needs loaded. */
static const char *s_textureDictionary = "STG_GDT.TXD";

/* What a collision setting selects: the rotate order for CharInfo::m_rotateOrder and the culling
 * group of the collision. The indices are not checked. */
static const RotateOrder s_rotateOrders[] = {ROTATE_ORDER_XYZ, ROTATE_ORDER_YXZ, ROTATE_ORDER_ZXY};
static const int s_cullingGroups[] = {
    CULLING_GROUP_ALL,           CULLING_GROUP_1,      CULLING_GROUP_PLAYER,
    CULLING_GROUP_PLAYER_ATTACK, CULLING_GROUP_BOSS,   CULLING_GROUP_ENEMY,
    CULLING_GROUP_ENEMY_ATTACK,  CULLING_GROUP_GADGET, CULLING_GROUP_8,
    CULLING_GROUP_TRIGGER,       CULLING_GROUP_11,
};

/* The entry of the light table (CLIGHT) for each lightType of a part. */
static const int s_partLightEntries[] = {4, 5, 6, 7, 0, 1, 2, 3, 8, 9, 10, 11, 12, 13, 14, 15};

/* The world for each worldType of a part. The PS2 release (SLUS-21261) keeps these values in single
 * bytes (0x7EA800). */
static const WorldIndex s_partWorlds[] = {WORLD_OL, WORLD_O,  WORLD_OS, WORLD_OW, WORLD_D,
                                          WORLD_A,  WORLD_AF, WORLD_O,  WORLD_K,  WORLD_K,
                                          WORLD_G,  WORLD_GL, WORLD_M,  WORLD_N};

/* The model part supplies a light index (-1 for none) and two borrowed pointers. Use the
 * plugin's word array directly so the pointers fit without aliasing a separate layout.
 * The slot names, PartRenderData and its member values are inferred. */
enum PartRenderSlot { PART_LIGHT_ENTRY, PART_INFO, PART_MATERIAL_STATE };

struct PartRenderData {
    PartRenderData() {
        values[PART_LIGHT_ENTRY] = -1;
        values[PART_INFO] = 0;
        values[PART_MATERIAL_STATE] = 0;
    }

    /* 0x0 */ MCCUserData values;
};
CHECK_SIZEOF(PartRenderData, 0xC);

/* This project adds GetPartState to keep the pointer cast in one place. Zero represents a null
 * pointer on GameCube and supported hosts. RenderPart reads the word again after the saved
 * render callback. */
static inline MaterialState *GetPartState(const std::intptr_t *renderData) {
    return reinterpret_cast<MaterialState *>(renderData[PART_MATERIAL_STATE]);
}

/* Gives the material the colour of the MaterialState that data points to (an RpMaterialCallBack;
 * name inferred). */
static RpMaterial *ApplyMaterialColor(RpMaterial *material, void *data) {
    MaterialState *state = static_cast<MaterialState *>(data);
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

/* Gives the material the alpha that data points to and keeps its other channels (an
 * RpMaterialCallBack; name inferred). The compiler drops the three channels that are written back
 * unchanged, but only after it has chosen the registers: the alpha is in r6 (USA (GUPE8P)
 * 0x801643BC), not in r0. */
static RpMaterial *ApplyMaterialAlpha(RpMaterial *material, void *data) {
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

/* The render callback of a model part (name inferred): selects the part's entry of the light table,
 * gives the materials the colour or the alpha of the part's material state, whichever its flags
 * turn on, and calls the atomic's own render callback. */
static RpAtomic *RenderPart(RpAtomic *atomic) {
    const std::intptr_t *renderData = RpAtomicMCCGetUsrData(atomic);
    if (renderData != 0) {
        if (renderData[PART_LIGHT_ENTRY] != -1) {
            CLIGHT *light = CLIGHT::Instance();
            light->SetCurrentNum(static_cast<s8>(renderData[PART_LIGHT_ENTRY]));
            CLIGHT::Instance()->SetLightCurrent();
        }
        if (GetPartState(renderData) != 0) {
            if (GetPartState(renderData)->flags.Test(MaterialState::FLAG_CAN_FADE)) {
                if (GetPartState(renderData)->flags.Test(MaterialState::FLAG_COLOR)) {
                    if (atomic->geometry != 0) {
                        RpGeometryForAllMaterials(atomic->geometry, ApplyMaterialColor,
                                                  GetPartState(renderData));
                    }
                } else if (GetPartState(renderData)->flags.Test(MaterialState::FLAG_ALPHA)) {
                    u8 alpha = GetPartState(renderData)->fadeColor[0];
                    RpGeometry *geometry = atomic->geometry;
                    if (geometry != 0) {
                        geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
                        RpGeometryForAllMaterials(geometry, ApplyMaterialAlpha, &alpha);
                    }
                } else if (atomic->geometry != 0) {
                    atomic->geometry->flags &= ~rpGEOMETRYMODULATEMATERIALCOLOR;
                }
            } else if (GetPartState(renderData)->flags.Test(MaterialState::FLAG_COLOR)) {
                if (atomic->geometry != 0) {
                    RpGeometryForAllMaterials(atomic->geometry, ApplyMaterialColor,
                                              GetPartState(renderData));
                }
            }
        }
    }
    RpAtomicMCCGetCustomRenderCallBack(atomic)->renderCallBack(atomic);
    if (renderData != 0 && GetPartState(renderData) != 0 &&
        GetPartState(renderData)->flags.Test(MaterialState::FLAG_CAN_FADE) &&
        !GetPartState(renderData)->flags.Test(MaterialState::FLAG_COLOR) && atomic->geometry != 0) {
        atomic->geometry->flags &= ~rpGEOMETRYMODULATEMATERIALCOLOR;
    }
    return atomic;
}

/* Copies the part's user words into the atomic and installs RenderPart ahead of the atomic's own
 * render callback unless already installed (an RpAtomicCallBack, name inferred). */
static RpAtomic *SetAtomicRenderData(RpAtomic *atomic, void *data) {
    RpAtomicMCCSetUsrData(atomic, data, sizeof(MCCUserData));
    OBJ_CUSTOMRENDER customRender;
    //! @bug customRender.data is left unset and its stack word is copied as it is; RenderPart never
    //! reads it. Builds without SHADOW_MATCHING clear it.
#ifndef SHADOW_MATCHING
    customRender.data = 0;
#endif
    customRender.renderCallBack = atomic->renderCallBack;
    if (customRender.renderCallBack == RenderPart) {
        return atomic;
    }
    RpAtomicMCCSetCustomRenderCallBack(atomic, &customRender);
    RpAtomicSetRenderCallBack(atomic, RenderPart);
    return atomic;
}

/* Makes the MaterialState that data points to the atomic's (an RpAtomicCallBack; name inferred). */
static RpAtomic *SetAtomicMaterialState(RpAtomic *atomic, void *data) {
    std::intptr_t *renderData = RpAtomicMCCGetUsrData(atomic);
    if (renderData != 0) {
        MaterialState *state = static_cast<MaterialState *>(data);
        renderData[PART_MATERIAL_STATE] = reinterpret_cast<std::intptr_t>(state);
    }
    return atomic;
}

/* Stores the MaterialSetting that data points to and its colour in the atomic's material state and
 * turns the use of the colour on (an RpAtomicCallBack; name inferred). */
static RpAtomic *EnableAtomicMaterialSetting(RpAtomic *atomic, void *data) {
    const MaterialSetting *setting = static_cast<const MaterialSetting *>(data);
    const std::intptr_t *renderData = RpAtomicMCCGetUsrData(atomic);
    if (renderData != 0 && GetPartState(renderData) != 0) {
        if (setting != 0) {
            MaterialState *state = GetPartState(renderData);
            state->setting = setting;
            state->SetColor(setting->color);
        }
        GetPartState(renderData)->flags.Set(MaterialState::FLAG_COLOR);
    }
    return atomic;
}

/* Takes the atomic's material state away, before the part deletes it (an RpAtomicCallBack; name
 * inferred). */
static RpAtomic *ClearAtomicMaterialState(RpAtomic *atomic, void *data) {
    std::intptr_t *renderData = RpAtomicMCCGetUsrData(atomic);
    if (renderData != 0) {
        renderData[PART_MATERIAL_STATE] = 0;
    }
    return atomic;
}

/* Turns the use of the colour of the atomic's material state off (an RpAtomicCallBack; name
 * inferred). */
static RpAtomic *DisableAtomicMaterialSetting(RpAtomic *atomic, void *data) {
    const std::intptr_t *renderData = RpAtomicMCCGetUsrData(atomic);
    if (renderData != 0 && GetPartState(renderData) != 0) {
        GetPartState(renderData)->flags.Reset(MaterialState::FLAG_COLOR);
    }
    return atomic;
}

GadgetModelInfo::GadgetModelInfo(ResourceKey key, int index) {
    m_resourceKey = key;
    m_gadgetData =
        static_cast<GadgetData *>(ResourceManager::Instance()->GetData(m_resourceKey, index));
    Initialize();
}

GadgetModelInfo::GadgetModelInfo(ResourceKey key, const char *fileName) {
    m_resourceKey = key;
    m_gadgetData =
        static_cast<GadgetData *>(ResourceManager::Instance()->GetData(m_resourceKey, fileName));
    Initialize();
}

void GadgetModelInfo::Initialize() {
    m_modelIndex = 0;
    m_partCount = 0;
    m_modelInfo = 0;
    m_noCallbackTime = 0.0f;
    m_flags.Clear();
    m_blinkTime = 0.0f;
    m_opacity = 1.0f;
    m_fadeSpeed = 0.15f;
    m_partCount = m_gadgetData->partCount;
    m_parts.clear();
    m_motions.clear();
    m_collisions.clear();
}

GadgetModelInfo::~GadgetModelInfo() {
    DisableAllMaterialSettings();
    DisableAllCollisionSettings();
    ReleaseAllMotions();
    DeleteAllModels();
}

void GadgetModelInfo::Attach() {
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); it++) {
        if (it->partInfo->flags & ModelPartInfo::CLUMP_HAS_WORLD) {
            RpWorld *world =
                LandManager::Instance()->GetWorld(GetWorldIndex(GetClumpWorldParm(it->clump)));
            SetClumpWorld(world, it->clump);
        } else {
            RpWorld *world =
                LandManager::Instance()->GetWorld(s_partWorlds[it->partInfo->worldType]);
            SetClumpWorld(world, it->clump);
        }
    }
}

void GadgetModelInfo::AttachToWorld(WorldIndex index) {
    RpWorld *world = LandManager::Instance()->GetWorld(index);
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); it++) {
        SetClumpWorld(world, it->clump);
    }
}

/* The parent is the first part with the parent's name that has a frame with the parent frame's
 * id. */
void GadgetModelInfo::AttachChild() {
    for (std::list<PartEntry>::iterator child = m_parts.begin(); child != m_parts.end(); child++) {
        if (child->partInfo->flags & ModelPartInfo::HAS_PARENT) {
            for (std::list<PartEntry>::iterator parent = m_parts.begin(); parent != m_parts.end();
                 parent++) {
                if (strcmp(parent->partInfo->name, child->partInfo->parentName) == 0) {
                    RwFrame *frame = nRenderWare::SearchFrameFromFrameID(
                        parent->frame, child->partInfo->parentFrameId);
                    if (frame != 0) {
                        RwFrameAddChild(frame, child->frame);
                        break;
                    }
                }
            }
        }
    }
}

void GadgetModelInfo::Detach() {
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); it++) {
        RpWorld *world = RpClumpGetWorld(it->clump);
        if (world != 0) {
            RpWorldRemoveClump(world, it->clump);
        }
    }
}

void GadgetModelInfo::DetachChild() {
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); it++) {
        if ((it->partInfo->flags & ModelPartInfo::HAS_PARENT) && it->frame->object.parent != 0) {
            RwFrameRemoveChild(it->frame);
        }
    }
}

void GadgetModelInfo::SetMatrix(const Matrix34 *matrix) {
    RwMatrix transform;
    ToRwMatrix(&transform, *matrix);
    RwMatrixUpdate(&transform);

    /* A part follows its parent when it has one, and its motion when it has one of those. */
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        if (!(it->partInfo->flags & ModelPartInfo::HAS_PARENT) &&
            !(it->flags & PartEntry::HAS_MOTION)) {
            RwFrameTransform(it->frame, it->baseMatrix, rwCOMBINEREPLACE);
            RwFrameTransform(it->frame, &transform, rwCOMBINEPOSTCONCAT);
        }
    }

    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        Matrix34 motionMatrix;
        RwMatrixToMotionMatrix(&motionMatrix, &transform);
        stMtnSetMatrix(it->playWork.get(), &motionMatrix);
    }
}

void GadgetModelInfo::Update(float dt) {
    if (!m_flags.Test(FLAG_NO_CALLBACKS_FOR_TIME) && !m_flags.Test(FLAG_NO_CALLBACKS)) {
        ColliDetectArgs args;
        for (std::list<CollisionEntry>::iterator it = m_collisions.begin();
             it != m_collisions.end(); ++it) {
            SonicteamUSA::System::Collision::CollisionResultList *hits = it->collision->GetHits();
            if (hits != 0 && hits->Size() > 0) {
                if (!(it->flags & CollisionEntry::TOUCHING)) {
                    if (!m_collisionStartCallback.IsEmpty()) {
                        args.m_hits = hits;
                        args.m_model = this;
                        m_collisionStartCallback(args);
                    }
                    it->flags |= CollisionEntry::TOUCHING;
                }
                if (!m_collisionCallback.IsEmpty()) {
                    args.m_hits = hits;
                    args.m_model = this;
                    m_collisionCallback(args);
                }
            } else if (it->flags & CollisionEntry::TOUCHING) {
                if (!m_collisionEndCallback.IsEmpty()) {
                    args.m_hits = 0;
                    args.m_model = this;
                    m_collisionEndCallback(args);
                }
                it->flags &= ~CollisionEntry::TOUCHING;
            }
        }
    }

    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (!(it->flags & MotionEntry::PAUSED)) {
            if (!(it->flags & MotionEntry::NOT_ADVANCED)) {
                stMtnUpdatePlayWork(it->playWork.get());
            }
            it->motionBinding->Update();
        }
    }
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        if (it->partInfo->flags & ModelPartInfo::HAS_PARENT) {
            RwFrameUpdateObjects(it->frame);
        }
    }

    if (m_flags.Test(FLAG_NO_CALLBACKS_FOR_TIME)) {
        if (m_noCallbackTime > 0.0f) {
            m_noCallbackTime -= dt;
        } else {
            m_flags.Reset(FLAG_NO_CALLBACKS_FOR_TIME);
        }
    }

    if (m_flags.Test(FLAG_BLINK)) {
        if (m_flags.Test(FLAG_HIDDEN)) {
            Show();
        } else {
            Hide();
        }
    } else if (m_flags.Test(FLAG_BLINK_FOR_TIME)) {
        m_blinkTime -= dt;
        if (m_blinkTime <= 0.0f) {
            m_blinkTime = 0.0f;
            StopBlink();
        } else if (m_flags.Test(FLAG_HIDDEN)) {
            Show();
        } else {
            Hide();
        }
    }

    if (m_flags.Test(FLAG_FADE)) {
        if (m_flags.Test(FLAG_FADE_IN)) {
            m_opacity += 0.98f * m_fadeSpeed;
            if (m_opacity < 1.0f) {
                SetOpacity(m_opacity);
            } else {
                m_opacity = 1.0f;
                ResetOpacity();
                m_flags.Reset(FLAG_FADE);
                m_flags.Reset(FLAG_FADE_IN);
            }
        } else if (m_flags.Test(FLAG_FADE_OUT)) {
            m_opacity -= 0.98f * m_fadeSpeed;
            if (m_opacity < 0.0f) {
                m_opacity = 0.0f;
                SetOpacity(m_opacity);
                m_flags.Reset(FLAG_FADE);
                m_flags.Reset(FLAG_FADE_OUT);
                m_flags.Set(FLAG_FADED_OUT);
            } else {
                SetOpacity(m_opacity);
            }
        }
    }
}

void GadgetModelInfo::UpdateMotion() {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (!(it->flags & MotionEntry::NOT_ADVANCED)) {
            stMtnUpdatePlayWork(it->playWork.get());
        }
        it->motionBinding->Update();
    }
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        if (it->partInfo->flags & ModelPartInfo::HAS_PARENT) {
            RwFrameUpdateObjects(it->frame);
        }
    }
}

bool GadgetModelInfo::HasModel(int id) {
    GadgetData *gadgetData = m_gadgetData;
    if (gadgetData != 0) {
        for (int i = 0; i < gadgetData->modelCount; i++) {
            if (id == gadgetData->models[i].id) {
                return true;
            }
        }
    }
    return false;
}

GadgetModelInfo::PartEntry::PartEntry()
    : clump(0), frame(0), uvAnimFile(0), partInfo(0), baseMatrix(0), flags(0), materialState(0),
      field_0x20(0) {}

bool GadgetModelInfo::CreateModelSub(int index, bool canFade) {
    if (index > m_gadgetData->modelCount - 1) {
        return false;
    }
    m_modelIndex = index;
    m_modelInfo = &m_gadgetData->models[m_modelIndex];

    PartEntry part;
    ResourceManager *resources = ResourceManager::Instance();
    for (int i = 0; i < m_modelInfo->partCount; i++) {
        part.partInfo = &m_gadgetData->parts[m_modelInfo->parts[i].index];
        part.clump =
            static_cast<RpClump *>(resources->GetData(m_resourceKey, part.partInfo->clumpFile));
        if (part.partInfo->uvAnimFile != 0) {
            part.uvAnimFile = part.partInfo->uvAnimFile;
            UnkRegistry_8010A458::Instance()->Register(part.partInfo->uvAnimFile, part.clump);
        } else {
            part.uvAnimFile = 0;
        }
        part.textureChangeHandle.Reset();
        RwTexDictionary *textures;
        if (part.partInfo->textureAnimFile != 0 &&
            (textures = static_cast<RwTexDictionary *>(
                 resources->GetData(m_resourceKey, s_textureDictionary))) != 0) {
            RwTexDictionarySetCurrent(textures);
            UnkManagerNode_80013BC4 *node = static_cast<UnkManagerNode_80013BC4 *>(
                resources->GetData(m_resourceKey, part.partInfo->textureAnimFile));
            part.textureChangeHandle = TTextureChangeManagerSingleton::Instance()->fn_8004F9E8(
                part.clump, node, part.partInfo->textureAnimFile, true, 0);
        }
        part.clump = RpClumpClone(part.clump);
        part.frame = static_cast<RwFrame *>(part.clump->object.parent);
        part.flags = 0;
        part.baseMatrix = new RwMatrix;
        part.materialState = new MaterialState;
        if (canFade) {
            part.materialState->flags.Set(MaterialState::FLAG_CAN_FADE);
        }
        ApplyClumpObjParm(part.clump);

        PartRenderData renderData;
        renderData.values[PART_INFO] = reinterpret_cast<std::intptr_t>(part.partInfo);
        renderData.values[PART_LIGHT_ENTRY] = s_partLightEntries[part.partInfo->lightType];
        RpClumpForAllAtomics(part.clump, SetAtomicRenderData, renderData.values);
        RpClumpForAllAtomics(part.clump, SetAtomicMaterialState, part.materialState);

        const ModelPartInfo *partInfo = part.partInfo;
        RwMatrixRotate(part.baseMatrix, &s_zAxis, partInfo->angleZ, rwCOMBINEREPLACE);
        RwMatrixRotate(part.baseMatrix, &s_xAxis, partInfo->angleX, rwCOMBINEPOSTCONCAT);
        RwMatrixRotate(part.baseMatrix, &s_yAxis, partInfo->angleY, rwCOMBINEPOSTCONCAT);
        RwMatrixTranslate(part.baseMatrix, &partInfo->position, rwCOMBINEPOSTCONCAT);
        m_parts.push_back(part);
    }
    Attach();
    AttachChild();
    return true;
}

bool GadgetModelInfo::CreateModel(int id, bool canFade) {
    for (int i = 0; i < m_gadgetData->modelCount; i++) {
        if (id == m_gadgetData->models[i].id) {
            return CreateModelSub(i, canFade);
        }
    }
    return false;
}

bool GadgetModelInfo::CreateModel(const char *name, bool canFade) {
    if (name == 0) {
        return false;
    }
    for (int i = 0; i < m_gadgetData->modelCount; i++) {
        if (strcmp(m_gadgetData->models[i].name, name) == 0) {
            return CreateModelSub(i, canFade);
        }
    }
    return false;
}

/* The three Release functions are inline: the PS2 release (SLUS-21261) has no copy of them and
 * expands them where they are called (0x2E51C0, 0x2E3E40, 0x2E26C0). The GameCube releases keep
 * copies of this one and of CollisionEntry's (USA (GUPE8P) 0x80162944 and 0x8016193C). */
inline void GadgetModelInfo::PartEntry::Release() {
    if (field_0x20 != 0) {
        delete field_0x20;
        field_0x20 = 0;
    }
    if (baseMatrix != 0) {
        delete baseMatrix;
        baseMatrix = 0;
    }
    if (materialState != 0) {
        delete materialState;
        materialState = 0;
    }
    clump = 0;
    frame = 0;
    uvAnimFile = 0;
    textureChangeHandle.Reset();
    partInfo = 0;
    flags = 0;
}

void GadgetModelInfo::DeleteAllModels() {
    DetachChild();
    Detach();
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        if (it->uvAnimFile != 0) {
            UnkRegistry_8010A458::Instance()->Unregister(it->uvAnimFile);
        }
        if (it->clump != 0) {
            RpClumpForAllAtomics(it->clump, ClearAtomicMaterialState, 0);
            RpWorld *world = RpClumpGetWorld(it->clump);
            if (world != 0) {
                RpWorldRemoveClump(world, it->clump);
            }
            RpClumpDestroy(it->clump);
        }
        it->Release();
    }
    m_parts.clear();
    m_flags.Reset(FLAG_HIDDEN);
}

void GadgetModelInfo::Hide() {
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        if (it->clump != 0) {
            objRpClumpForAllAtomicsToHide(it->clump);
        }
    }
    m_flags.Set(FLAG_HIDDEN);
}

void GadgetModelInfo::Show() {
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        if (it->clump != 0) {
            objRpClumpForAllAtomicsToRender(it->clump);
        }
    }
    m_flags.Reset(FLAG_HIDDEN);
}

bool GadgetModelInfo::IsHidden() {
    return m_flags.Test(FLAG_HIDDEN);
}

const char *GadgetModelInfo::GetModelName() {
    if (m_modelInfo != 0) {
        return m_modelInfo->name;
    }
    return 0;
}

void GadgetModelInfo::StartBlink(float time) {
    if (time < 0.0f) {
        m_blinkTime = 0.0f;
        m_flags.Set(FLAG_BLINK);
    } else {
        m_blinkTime = time;
        m_flags.Set(FLAG_BLINK_FOR_TIME);
    }
}

void GadgetModelInfo::StopBlink() {
    m_flags.Reset(FLAG_BLINK);
    m_flags.Reset(FLAG_BLINK_FOR_TIME);
    Show();
}

int GadgetModelInfo::ChangeModel(int index, bool canFade) {
    //! @bug The limit is the number of parts instead of the number of models. In a file with more
    //! parts than models, like CONTAINERUNBREAK.BIN (four parts, three models), the index can stay
    //! too high, and then there is no model afterwards.
    if (index < 0) {
        index = m_partCount - 1;
    }
    if (index > m_partCount - 1) {
        index = 0;
    }
    DeleteAllModels();
    CreateModelSub(index, canFade);
    return index;
}

bool GadgetModelInfo::EnableMaterialSettingSub(int index) {
    const MaterialSetting *setting = &m_gadgetData->materialSettings[index];
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        if (strcmp(setting->partName, it->partInfo->name) == 0) {
            if (setting->mode == MaterialSetting::MODE_MATERIAL) {
                RwRGBAReal color;
                color.alpha = setting->color.alpha / 255.0f;
                color.red = setting->color.red / 255.0f;
                color.green = setting->color.green / 255.0f;
                color.blue = setting->color.blue / 255.0f;
                objRpClumpForAllMaterialsToChangeMaterialColor(it->clump, &color);
                return true;
            }
            if (setting->mode == MaterialSetting::MODE_RENDER) {
                objRpClumpForAllGeometrysToModulateMaterialColor(it->clump);
                RpClumpForAllAtomics(it->clump, EnableAtomicMaterialSetting,
                                     const_cast<MaterialSetting *>(setting));
                return true;
            }
        }
    }
    return false;
}

bool GadgetModelInfo::EnableMaterialSetting(int id) {
    for (int i = 0; i < m_gadgetData->materialSettingCount; i++) {
        if (id == m_gadgetData->materialSettings[i].id) {
            return EnableMaterialSettingSub(i);
        }
    }
    return false;
}

bool GadgetModelInfo::EnableMaterialSetting(const char *name) {
    if (name == 0) {
        return false;
    }
    for (int i = 0; i < m_gadgetData->materialSettingCount; i++) {
        if (strcmp(m_gadgetData->materialSettings[i].name, name) == 0) {
            return EnableMaterialSettingSub(i);
        }
    }
    return false;
}

void GadgetModelInfo::DisableAllMaterialSettings() {
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        RpClumpForAllAtomics(it->clump, DisableAtomicMaterialSetting, 0);
    }
}

MaterialState *GadgetModelInfo::GetMaterialState(int id) {
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        const MaterialSetting *setting = it->materialState->setting;
        bool found = setting != 0 ? id == setting->id : false;
        if (found) {
            return it->materialState;
        }
    }
    return 0;
}

MaterialState *GadgetModelInfo::GetMaterialState(const char *name) {
    if (name == 0) {
        return 0;
    }
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        const MaterialSetting *setting = it->materialState->setting;
        bool found = setting != 0 ? strcmp(setting->name, name) == 0 : false;
        if (found) {
            return it->materialState;
        }
    }
    return 0;
}

bool GadgetModelInfo::EnableCollisionSettingSub(int index, boost::weak_ptr<CharInfo> info) {
    if (m_gadgetData->collisionSettingCount <= 0) {
        return false;
    }
    if (index < 0 || index >= m_gadgetData->collisionSettingCount) {
        return false;
    }

    const CollisionSetting *setting = &m_gadgetData->collisionSettings[index];
    void *collisionData = ResourceManager::Instance()->GetData(m_resourceKey, setting->fileName);
    if (collisionData != 0) {
        CollisionEntry entry;
        entry.name = setting->name;
        entry.collision = CharaColliManagerSingleton::Instance()->Create(
            info, collisionData, s_cullingGroups[setting->cullingGroup], 0);
        entry.setting = setting;
        m_collisions.push_back(entry);

        boost::shared_ptr<CharInfo> owner = info.lock();
        if (owner.get() != 0) {
            owner->m_rotateOrder = s_rotateOrders[setting->rotateOrder];
        }
        return true;
    }
    return false;
}

bool GadgetModelInfo::EnableCollisionSetting(int id, const boost::weak_ptr<CharInfo> &info) {
    if (info.expired()) {
        return false;
    }
    for (int i = 0; i < m_gadgetData->collisionSettingCount; i++) {
        if (id == m_gadgetData->collisionSettings[i].id) {
            return EnableCollisionSettingSub(i, info);
        }
    }
    return false;
}

bool GadgetModelInfo::EnableCollisionSetting(const char *name,
                                             const boost::weak_ptr<CharInfo> &info) {
    if (name == 0 || info.expired()) {
        return false;
    }
    for (int i = 0; i < m_gadgetData->collisionSettingCount; i++) {
        if (strcmp(m_gadgetData->collisionSettings[i].name, name) == 0) {
            return EnableCollisionSettingSub(i, info);
        }
    }
    return false;
}

bool GadgetModelInfo::EnableCollisionSetting(int index, boost::weak_ptr<CharInfo> info,
                                             _stMtnPlayWork *motion) {
    const CollisionSetting *setting = &m_gadgetData->collisionSettings[index];
    void *collisionData = ResourceManager::Instance()->GetData(m_resourceKey, setting->fileName);
    if (collisionData != 0) {
        CollisionEntry entry;
        entry.name = setting->name;
        entry.collision = CharaColliManagerSingleton::Instance()->CreateGeneralBone(
            info, collisionData, motion, s_cullingGroups[setting->cullingGroup], 0);
        entry.setting = setting;
        m_collisions.push_back(entry);

        boost::shared_ptr<CharInfo> owner = info.lock();
        if (owner.get() != 0) {
            owner->m_rotateOrder = s_rotateOrders[setting->rotateOrder];
        }
        return true;
    }
    return false;
}

bool GadgetModelInfo::EnableCollisionSetting(int id, const boost::weak_ptr<CharInfo> &info,
                                             int motionId) {
    _stMtnPlayWork *motion = 0;
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (motionId == it->motionInfo->id) {
            motion = it->playWork.get();
        }
    }
    if (motion == 0) {
        return false;
    }
    for (int i = 0; i < m_gadgetData->collisionSettingCount; i++) {
        if (id == m_gadgetData->collisionSettings[i].id) {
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
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (strcmp(it->motionInfo->name, motionName) == 0) {
            motion = it->playWork.get();
        }
    }
    if (motion == 0) {
        return false;
    }
    for (int i = 0; i < m_gadgetData->collisionSettingCount; i++) {
        if (strcmp(m_gadgetData->collisionSettings[i].name, name) == 0) {
            return EnableCollisionSetting(i, info, motion);
        }
    }
    return false;
}

bool GadgetModelInfo::DisableCollisionSetting(int id) {
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (id == it->setting->id) {
            it->Release();
            m_collisions.erase(it);
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::DisableCollisionSetting(const char *name) {
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            it->Release();
            m_collisions.erase(it);
            return true;
        }
    }
    return false;
}

inline void GadgetModelInfo::CollisionEntry::Release() {
    if (collision.get() != 0) {
        CharaColliManagerSingleton::Instance()->Release(&collision);
    }
    name = 0;
    flags = 0;
    setting = 0;
}

void GadgetModelInfo::DisableAllCollisionSettings() {
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        it->Release();
    }
    m_collisions.clear();
}

void GadgetModelInfo::SetCollisionSize(int id, int selector, float x, float y, float z) {
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (id == it->setting->id) {
            it->collision->SetSize(x, selector, y, z);
        }
    }
}

void GadgetModelInfo::SetCollisionOffset(int id, const Vector3 *offset, int selector) {
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (id == it->setting->id) {
            it->collision->UnkSlot17(offset, selector);
        }
    }
}

void *GadgetModelInfo::GetCollisionData(int id) {
    for (int i = 0; i < m_gadgetData->collisionSettingCount; i++) {
        const CollisionSetting *setting = &m_gadgetData->collisionSettings[i];
        if (id == setting->id) {
            return ResourceManager::Instance()->GetData(m_resourceKey, setting->fileName);
        }
    }
    return 0;
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
GadgetModelInfo::GetCollision(int id) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> collision;
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (id == it->setting->id) {
            collision = it->collision;
            return collision;
        }
    }
    return collision;
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
GadgetModelInfo::GetCollision(const char *name) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> collision;
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            collision = it->collision;
            return collision;
        }
    }
    return collision;
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
GadgetModelInfo::CreateAttack(int id) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack;
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (id == it->setting->id) {
            attack = CharaColliManagerSingleton::Instance()->CreateAttack(it->collision);
            return attack;
        }
    }
    return attack;
}

boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
GadgetModelInfo::CreateAttack(const char *name) {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack;
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            attack = CharaColliManagerSingleton::Instance()->CreateAttack(it->collision);
            return attack;
        }
    }
    return attack;
}

void GadgetModelInfo::DisableCollisionCallbacks(float time) {
    m_noCallbackTime = time;
    m_flags.Set(FLAG_NO_CALLBACKS_FOR_TIME);
}

void GadgetModelInfo::DisableCollisionCallbacks() {
    m_flags.Set(FLAG_NO_CALLBACKS);
}

void GadgetModelInfo::EnableCollisionCallbacks() {
    m_flags.Reset(FLAG_NO_CALLBACKS);
}

void GadgetModelInfo::DisableCollision(int id, int selector) {
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (id == it->setting->id) {
            it->collision->UnkSlot2(selector);
        }
    }
}

void GadgetModelInfo::DisableCollision(const char *name, int selector) {
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            it->collision->UnkSlot2(selector);
        }
    }
}

void GadgetModelInfo::EnableCollision(int id, int selector) {
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (id == it->setting->id) {
            it->collision->UnkSlot1(selector);
        }
    }
}

void GadgetModelInfo::EnableCollision(const char *name, int selector) {
    for (std::list<CollisionEntry>::iterator it = m_collisions.begin(); it != m_collisions.end();
         ++it) {
        if (strcmp(it->name, name) == 0) {
            it->collision->UnkSlot1(selector);
        }
    }
}

void GadgetModelInfo::DrawDebug() {}

GadgetModelInfo::MotionEntry::MotionEntry()
    : name(0), motionBinding(0), boneId(0), motionId(0), motionInfo(0), flags(0) {}

bool GadgetModelInfo::SetupMotionSub(int index) {
    const MotionInfo *motionInfo = &m_gadgetData->motions[index];
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        if (strcmp(motionInfo->partName, it->partInfo->name) == 0) {
            if (it->flags & PartEntry::HAS_MOTION) {
                return false;
            }

            unsigned int boneId = PackFindEntryIdByName(motionInfo->boneName);
            const char *extension = strchr(motionInfo->motionFile, '.');
            bool isMotionPack;
            if (extension != 0 && strncmp(extension, ".MTP", 4) == 0) {
                isMotionPack = true;
            } else {
                isMotionPack = false;
            }
            unsigned int motionId;
            if (isMotionPack) {
                motionId =
                    ResourceManager::Instance()->GetMotionId(m_resourceKey, motionInfo->motionFile);
            } else {
                motionId = MotionResourceFindIdByName(motionInfo->motionName);
            }

            _stMtnPlayWork *playWork = stMtnCreatePlayWork(boneId, 1);
            MotionBinding *motionBinding = new MotionBinding(it->clump, playWork);

            MotionEntry motion;
            motion.name = motionInfo->name;
            motion.playWork = boost::shared_ptr<_stMtnPlayWork>(playWork, stMtnDestroyPlayWork);
            motion.boneId = boneId;
            motion.motionId = motionId;
            motion.motionBinding = motionBinding;
            motion.motionInfo = motionInfo;
            m_motions.push_back(motion);
            it->flags |= PartEntry::HAS_MOTION;
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::SetupMotion(int id) {
    for (int i = 0; i < m_gadgetData->motionCount; i++) {
        if (id == m_gadgetData->motions[i].id) {
            return SetupMotionSub(i);
        }
    }
    return false;
}

bool GadgetModelInfo::SetupMotion(const char *name) {
    if (name == 0) {
        return false;
    }
    for (int i = 0; i < m_gadgetData->motionCount; i++) {
        if (strcmp(m_gadgetData->motions[i].name, name) == 0) {
            return SetupMotionSub(i);
        }
    }
    return false;
}

bool GadgetModelInfo::RequestMotion(int id) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (id == it->motionInfo->id) {
            stMtnRequestSingleMotion(it->playWork.get(), static_cast<u16>(it->motionId));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::RequestMotion(int id, int number) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (id == it->motionInfo->id) {
            stMtnRequestSingleMotion(it->playWork.get(),
                                     static_cast<u16>(number + it->motionId - 1));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::RequestMotion(const char *name) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (strcmp(it->name, name) == 0) {
            stMtnRequestSingleMotion(it->playWork.get(), static_cast<u16>(it->motionId));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::RequestMotion(const char *name, int number) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (strcmp(it->name, name) == 0) {
            stMtnRequestSingleMotion(it->playWork.get(),
                                     static_cast<u16>(number + it->motionId - 1));
            return true;
        }
    }
    return false;
}

bool GadgetModelInfo::RequestMotionAtEnd(int id, int number) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (id == it->motionInfo->id) {
            u16 motionId = number + it->motionId - 1;
            stMtnRequestSingleMotion(it->playWork.get(), motionId);
            MotionRange range;
            MotionResourceGetRange(&range, motionId);
            stMtnRequestCurrentFrame(it->playWork.get(), 0, range.endFrame);
            return true;
        }
    }
    return false;
}

void GadgetModelInfo::EnableMotionLoop(int id) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (id == it->motionInfo->id) {
            stMtnControlWorkFlag(it->playWork.get(), 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_SET);
        }
    }
}

void GadgetModelInfo::EnableMotionLoop(const char *name) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (strcmp(it->name, name) == 0) {
            stMtnControlWorkFlag(it->playWork.get(), 0, ST_MTN_FLG_LOOP, ST_MTN_FLAG_CTRL_SET);
        }
    }
}

/* Matching workaround: this function is inferred, because no release has a copy of it. The calls of
 * the list iterator's operator-> ahead of this code (USA (GUPE8P) 0x8016058C and 0x80160714) show
 * it: such a call stays when its result is the object of an inline call, and it is expanded when
 * the statements are written in the loop. Revisit if a copy turns up. */
inline void GadgetModelInfo::MotionEntry::Release() {
    name = 0;
    if (motionBinding != 0) {
        delete motionBinding;
        motionBinding = 0;
    }
    boneId = 0;
    motionId = 0;
    motionInfo = 0;
    flags = 0;
}

void GadgetModelInfo::ReleaseMotion(int id) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (id == it->motionInfo->id) {
            for (std::list<PartEntry>::iterator part = m_parts.begin(); part != m_parts.end();
                 ++part) {
                if (strcmp(it->motionInfo->partName, part->partInfo->name) == 0) {
                    part->flags &= ~PartEntry::HAS_MOTION;
                    break;
                }
            }
            it->Release();
            m_motions.erase(it);
            return;
        }
    }
}

void GadgetModelInfo::ReleaseAllMotions() {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        for (std::list<PartEntry>::iterator part = m_parts.begin(); part != m_parts.end(); ++part) {
            if (strcmp(it->motionInfo->partName, part->partInfo->name) == 0) {
                part->flags &= ~PartEntry::HAS_MOTION;
                break;
            }
        }
        it->Release();
    }
    m_motions.clear();
}

void GadgetModelInfo::PauseMotion(int id) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (id == it->motionInfo->id) {
            it->flags |= MotionEntry::PAUSED;
            return;
        }
    }
}

void GadgetModelInfo::PauseMotion(const char *name) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (strcmp(it->name, name) == 0) {
            it->flags |= MotionEntry::PAUSED;
            return;
        }
    }
}

void GadgetModelInfo::ResumeMotion(int id) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (id == it->motionInfo->id) {
            it->flags &= ~MotionEntry::PAUSED;
            return;
        }
    }
}

boost::weak_ptr<_stMtnPlayWork> GadgetModelInfo::GetMotionPlayWork(int id) {
    boost::weak_ptr<_stMtnPlayWork> playWork;
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (id == it->motionInfo->id) {
            playWork = boost::weak_ptr<_stMtnPlayWork>(it->playWork);
            return playWork;
        }
    }
    return playWork;
}

boost::weak_ptr<_stMtnPlayWork> GadgetModelInfo::GetMotionPlayWork(const char *name) {
    boost::weak_ptr<_stMtnPlayWork> playWork;
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (strcmp(it->name, name) == 0) {
            playWork = boost::weak_ptr<_stMtnPlayWork>(it->playWork);
            return playWork;
        }
    }
    return playWork;
}

s32 GadgetModelInfo::GetMotionID(const char *name) {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        if (strcmp(it->name, name) == 0) {
            return it->motionId;
        }
    }
    return 0;
}

bool GadgetModelInfo::IsMotionEnd(int id) {
    boost::weak_ptr<_stMtnPlayWork> playWork = GetMotionPlayWork(id);
    if (!playWork.expired()) {
        boost::shared_ptr<_stMtnPlayWork> locked = playWork.lock();
        if (locked.get() != 0) {
            /* Flag 3: the motion has reached its end (MOTION_PLAYER_FLAG_400000). */
            return stMtnControlWorkFlag(locked.get(), 0, 3, ST_MTN_FLAG_CTRL_READ);
        }
    }
    return false;
}

void GadgetModelInfo::EnableMotionYMove() {
    for (std::list<MotionEntry>::iterator it = m_motions.begin(); it != m_motions.end(); ++it) {
        stMtnControlWorkFlag(it->playWork.get(), 0, ST_MTN_FLG_Y_MOVE, ST_MTN_FLAG_CTRL_SET);
    }
}

int GadgetModelInfo::GetModelCount() {
    if (m_gadgetData != 0) {
        return m_gadgetData->modelCount;
    }
    return 0;
}

void GadgetModelInfo::SetOpacity(float opacity) {
    if (!m_flags.Test(FLAG_TRANSPARENT)) {
        Detach();
        AttachToWorld(WORLD_AL);
        int alpha = 255.0f * opacity;
        for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
            if (it->materialState != 0) {
                it->materialState->SetAlpha(alpha);
                it->materialState->EnableAlpha();
            }
        }
        m_flags.Set(FLAG_TRANSPARENT);
    } else {
        int alpha = 255.0f * opacity;
        for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
            if (it->materialState != 0) {
                it->materialState->SetAlpha(alpha);
            }
        }
    }
}

void GadgetModelInfo::ResetOpacity() {
    if (m_flags.Test(FLAG_TRANSPARENT)) {
        for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
            if (it->materialState != 0) {
                it->materialState->DisableAlpha();
            }
        }
        Detach();
        Attach();
        m_flags.Reset(FLAG_TRANSPARENT);
    }
}

void GadgetModelInfo::FadeOut(float speed) {
    m_flags.Set(FLAG_FADE);
    m_flags.Set(FLAG_FADE_OUT);
    m_flags.Reset(FLAG_FADED_OUT);
    if (speed > 0.0f) {
        m_fadeSpeed = speed;
    } else {
        m_fadeSpeed = 0.15f;
    }
}

void GadgetModelInfo::FadeIn(float speed) {
    m_flags.Set(FLAG_FADE);
    m_flags.Set(FLAG_FADE_IN);
    m_opacity = 0.0f;
    if (speed > 0.0f) {
        m_fadeSpeed = speed;
    } else {
        m_fadeSpeed = 0.15f;
    }
}

bool GadgetModelInfo::IsFadedOut() {
    return m_flags.Test(FLAG_FADED_OUT);
}

/* Matching workaround: stands in for a function that the linker removed. The copies of end and
 * begin of the list of collisions (USA (GUPE8P) 0x8015FB84 to 0x8015FBF7) stand behind the copies
 * of the same functions of the list of parts, which ForAllParts uses, and ForAllParts does not use
 * the collisions. The compiler puts an inline function's copy behind the first function that calls
 * it, and it generates a file's last function first, so there was a function here that walked the
 * collisions. The PS2 release (SLUS-21261) has the copies at the same place (0x2E1960 to 0x2E19B7).
 * What the function did with a collision is not known. Revisit if a build that keeps it turns
 * up. */
void UnkDeadStripped_8015FB84(GadgetModelInfo *model) {
    for (std::list<GadgetModelInfo::CollisionEntry>::iterator it = model->m_collisions.begin();
         it != model->m_collisions.end(); ++it) {
    }
}

void GadgetModelInfo::ForAllParts(GadgetModelPart *(*callback)(GadgetModelPart *part,
                                                               void *userData),
                                  void *userData) {
    for (std::list<PartEntry>::iterator it = m_parts.begin(); it != m_parts.end(); ++it) {
        GadgetModelPart part;
        part.clump = it->clump;
        part.name = it->partInfo->name;
        part.id = it->partInfo->id;
        if (callback(&part, userData) == 0) {
            break;
        }
    }
}

void GadgetModelInfo::InitializeFlags() {
    s_flags.Clear();
    s_flags.Set(3);
}

boost::shared_ptr<GadgetModelInfo> CreateGadgetModelInfo(ResourceKey key, int index) {
    boost::shared_ptr<GadgetModelInfo> model(new GadgetModelInfo(key, index));
    return model;
}

boost::shared_ptr<GadgetModelInfo> CreateGadgetModelInfo(ResourceKey key, const char *fileName) {
    boost::shared_ptr<GadgetModelInfo> model(new GadgetModelInfo(key, fileName));
    return model;
}

ModelPartInfo *GadgetModelInfo::GetPartInfo(int id) {
    GadgetData *gadgetData = m_gadgetData;
    if (gadgetData != 0) {
        for (int i = 0; i < gadgetData->partCount; i++) {
            if (id == gadgetData->parts[i].id) {
                return &gadgetData->parts[i];
            }
        }
    }
    return 0;
}
