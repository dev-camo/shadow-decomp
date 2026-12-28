/* Functions for the clumps, frames and textures of the game's models (USA (GUPE8P)
 * 0x80038120..0x80039528; file name inferred). An unstripped PS2 binary of Sonic Heroes has most of
 * them: the names that begin with obj, SearchFrameFromFrameID with its callback,
 * GetChildFrameHierarchy, pSkipAtomic and pSkipFrame are from there, unless a comment here or in
 * the header says that a name is inferred. All other names are inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/RpAtomicMCC.h"
#include "Game/CLIGHT.h"
#include "Game/CameraScreenManager.h"
#include "Game/MaterialParam.h"
#include "Game/ClumpUtility.h"
#include "rw/rphanim.h"
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"
#include "rw/rpuvanim.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstddef>
#include <cstdint>

using SonicteamUSA::System::Camera::CameraScreenManager;

const int g_atomicFlagRenderLocked = 0x8;

/* Placed in this file by inference: the unit's only read-only data lies between the data of
 * Game/CharaColliBase.cpp and Game/BitTable.cpp, and this file's colour callbacks are the ones that
 * leave negative components unchanged. */
const RwRGBAReal g_defaultColor = {-1.0f, -1.0f, -1.0f, -1.0f};

/* The atomic after which objCallbackGetAtomic looks for the next one. */
static RpAtomic *pSkipAtomic;
/* The frame after which objCallbackGetFrame looks for the next child. */
static RwFrame *pSkipFrame;
/* The bone index that objRpAtomicCallbackSetAtomicFlagToHide2 and
 * objRpAtomicCallbackSetAtomicFlagToRender2 look for. Sonic Heroes, where only the first of them
 * exists, calls its variable idBoneToHide; this name is inferred. */
static RwUInt8 s_boneIndex;
/* The environment map coefficient that ApplyMaterialParamWithEnvMap saves for
 * RestoreMaterialWithEnvMap, -1.0f when none. */
static RwReal s_envMapCoefficient;
/* The number of material colours that SaveMaterialColor has saved and RestoreMaterialColor has
 * restored. */
static RwUInt32 s_savedColorCount;
/* The factor that ScaleEnvMapCoefficient applies to the environment map coefficients. */
static RwReal s_envMapScale;

/* The material colours that the colour render callbacks change, saved for after the drawing. */
static RwRGBA s_savedColors[16];

/* Sets the components of the material colour whose value in *data is not negative, scaled from
 * 0..1 to 0..255. Values above 1 are not clamped: each byte keeps the low 8 bits of the 32-bit
 * integer, which assumes that the scaled value fits in an RwInt32. */
static RpMaterial *objRpMaterialCallbackToChangeMaterialColor(RpMaterial *material, void *data) {
    const RwRGBAReal *color = static_cast<const RwRGBAReal *>(data);
    if (color == NULL) {
        return material;
    }
    RwRGBA rgba = material->color;
    if (color->alpha >= 0.0f) {
        rgba.alpha = (RwUInt8)(RwInt32)(255.0f * color->alpha);
    }
    if (color->red >= 0.0f) {
        rgba.red = (RwUInt8)(RwInt32)(255.0f * color->red);
    }
    if (color->green >= 0.0f) {
        rgba.green = (RwUInt8)(RwInt32)(255.0f * color->green);
    }
    if (color->blue >= 0.0f) {
        rgba.blue = (RwUInt8)(RwInt32)(255.0f * color->blue);
    }
    material->color = rgba;
    return material;
}

/* Sets the colours of the atomic's materials (objRpMaterialCallbackToChangeMaterialColor) and makes
 * its geometry modulate them. The geometry is not checked. */
static RpAtomic *objRpAtomicForAllMaterialsToChangeMaterialColor(RpAtomic *atomic, void *data) {
    RpGeometry *geometry = atomic->geometry;
    RpGeometryForAllMaterials(geometry, objRpMaterialCallbackToChangeMaterialColor, data);
    geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
    return atomic;
}

/* Makes the atomic's geometry modulate the material colours. The geometry is not checked. */
static RpAtomic *objRpAtomicCallbackSetGeometryFlagToModulateMaterialColor(RpAtomic *atomic,
                                                                           void *data) {
    atomic->geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
    return atomic;
}

/* Stores in *data the atomic after pSkipAtomic, or the first one when pSkipAtomic is NULL. */
static RpAtomic *objCallbackGetAtomic(RpAtomic *atomic, void *data) {
    RpAtomic **next = static_cast<RpAtomic **>(data);
    if (*next != NULL) {
        return atomic;
    }
    if (pSkipAtomic == atomic) {
        pSkipAtomic = NULL;
    } else if (pSkipAtomic == NULL) {
        *next = atomic;
        pSkipAtomic = atomic;
    }
    return atomic;
}

/* Clears the render flag of the atomic unless it has the flag g_atomicFlagRenderLocked. */
static RpAtomic *objRpAtomicCallbackSetAtomicFlagToHide(RpAtomic *atomic, void *data) {
    if (!(RpAtomicGetFlags(atomic) & g_atomicFlagRenderLocked)) {
        RpAtomicSetFlags(atomic, RpAtomicGetFlags(atomic) & ~rpATOMICRENDER);
    }
    return atomic;
}

/* Clears the render flag of a skinned atomic when a vertex uses the bone s_boneIndex, and of
 * another atomic when its frame is data or a child of data that has a later sibling. The atomic
 * must have a geometry (not checked). */
static RpAtomic *objRpAtomicCallbackSetAtomicFlagToHide2(RpAtomic *atomic, void *data) {
    RwFrame *frame = static_cast<RwFrame *>(data);
    RwFrame *atomicFrame = RpAtomicGetFrame(atomic);
    RpGeometry *geometry = atomic->geometry;
    RpSkin *skin = RpSkinGeometryGetSkin(geometry);
    if (skin != NULL) {
        const RwUInt8 *boneIndices =
            reinterpret_cast<const RwUInt8 *>(RpSkinGetVertexBoneIndices(skin));
        RwInt32 numVertices = geometry->numVertices;
        if (boneIndices != NULL) {
            //! @bug The loop reads the four bone indices of one vertex more than the geometry has,
            //! which are the first vertex weight, so that weight can select the atomic. Builds
            //! without SHADOW_MATCHING stop at the last vertex.
#ifdef SHADOW_MATCHING
            for (RwInt32 i = 0; i <= numVertices; i++) {
#else
            for (RwInt32 i = 0; i < numVertices; i++) {
#endif
                if (*boneIndices++ == s_boneIndex || *boneIndices++ == s_boneIndex ||
                    *boneIndices++ == s_boneIndex || *boneIndices++ == s_boneIndex) {
                    RpAtomicSetFlags(atomic, RpAtomicGetFlags(atomic) & ~rpATOMICRENDER);
                    break;
                }
            }
        }
    } else if (frame == atomicFrame || objRwFrameGetChildFrame(frame, atomicFrame) != NULL) {
        RpAtomicSetFlags(atomic, RpAtomicGetFlags(atomic) & ~rpATOMICRENDER);
    }
    return atomic;
}

/* Sets the render flag of the atomic unless it has the flag g_atomicFlagRenderLocked. */
static RpAtomic *objRpAtomicCallbackSetAtomicFlagToRender(RpAtomic *atomic, void *data) {
    if (!(RpAtomicGetFlags(atomic) & g_atomicFlagRenderLocked)) {
        RpAtomicSetFlags(atomic, RpAtomicGetFlags(atomic) | rpATOMICRENDER);
    }
    return atomic;
}

/* Sets the render flag of a skinned atomic when a vertex uses the bone s_boneIndex, and of
 * another atomic when its frame is data or a child of data that has a later sibling. The atomic
 * must have a geometry (not checked). The name is inferred: Sonic Heroes has only the function
 * that hides. */
static RpAtomic *objRpAtomicCallbackSetAtomicFlagToRender2(RpAtomic *atomic, void *data) {
    RwFrame *frame = static_cast<RwFrame *>(data);
    RwFrame *atomicFrame = RpAtomicGetFrame(atomic);
    RpGeometry *geometry = atomic->geometry;
    RpSkin *skin = RpSkinGeometryGetSkin(geometry);
    if (skin != NULL) {
        const RwUInt8 *boneIndices =
            reinterpret_cast<const RwUInt8 *>(RpSkinGetVertexBoneIndices(skin));
        RwInt32 numVertices = geometry->numVertices;
        if (boneIndices != NULL) {
            //! @bug The loop reads the four bone indices of one vertex more than the geometry has,
            //! which are the first vertex weight, so that weight can select the atomic. Builds
            //! without SHADOW_MATCHING stop at the last vertex.
#ifdef SHADOW_MATCHING
            for (RwInt32 i = 0; i <= numVertices; i++) {
#else
            for (RwInt32 i = 0; i < numVertices; i++) {
#endif
                if (*boneIndices++ == s_boneIndex || *boneIndices++ == s_boneIndex ||
                    *boneIndices++ == s_boneIndex || *boneIndices++ == s_boneIndex) {
                    RpAtomicSetFlags(atomic, RpAtomicGetFlags(atomic) | rpATOMICRENDER);
                    break;
                }
            }
        }
    } else if (frame == atomicFrame || objRwFrameGetChildFrame(frame, atomicFrame) != NULL) {
        RpAtomicSetFlags(atomic, RpAtomicGetFlags(atomic) | rpATOMICRENDER);
    }
    return atomic;
}

/* Stores in *data the child after pSkipFrame, or the first one when pSkipFrame is NULL. */
static RwFrame *objCallbackGetFrame(RwFrame *frame, void *data) {
    RwFrame **next = static_cast<RwFrame **>(data);
    if (*next != NULL) {
        return frame;
    }
    if (pSkipFrame == frame) {
        pSkipFrame = NULL;
    } else if (pSkipFrame == NULL) {
        *next = frame;
        pSkipFrame = frame;
    }
    return frame;
}

RwFrame *objRwFrameGetChildFrame(RwFrame *frame, RwFrame *child) {
    RwFrame *next = NULL;
    pSkipFrame = child;
    RwFrameForAllChildren(frame, objCallbackGetFrame, &next);
    return next;
}

void objRpClumpForAllMaterialsToChangeMaterialColor(RpClump *clump, RwRGBAReal *color) {
    RpClumpForAllAtomics(clump, objRpAtomicForAllMaterialsToChangeMaterialColor, color);
}

void objRpClumpForAllGeometrysToModulateMaterialColor(RpClump *clump) {
    RpClumpForAllAtomics(clump, objRpAtomicCallbackSetGeometryFlagToModulateMaterialColor, NULL);
}

/* Multiplies the environment map coefficient of the material by s_envMapScale and clamps it to
 * 0..1. */
static RpMaterial *ScaleEnvMapCoefficient(RpMaterial *material, void *data) {
    if (RpMatFXMaterialGetEffects(material) == rpMATFXEFFECTENVMAP) {
        RwReal coefficient = s_envMapScale * RpMatFXMaterialGetEnvMapCoefficient(material);
        if (coefficient < 0.0f) {
            coefficient = 0.0f;
        }
        if (coefficient > 1.0f) {
            coefficient = 1.0f;
        }
        RpMatFXMaterialSetEnvMapCoefficient(material, coefficient);
    }
    return material;
}

/* Calls ScaleEnvMapCoefficient for each material of the atomic's geometry, if it has one. */
static RpAtomic *ScaleAtomicEnvMapCoefficients(RpAtomic *atomic, void *data) {
    RpGeometry *geometry = atomic->geometry;
    if (geometry != NULL) {
        RpGeometryForAllMaterials(geometry, ScaleEnvMapCoefficient, NULL);
    }
    return atomic;
}

RpAtomic *objRpClumpGetAtomic(RpClump *clump, RpAtomic *atomic) {
    RpAtomic *next = NULL;
    pSkipAtomic = atomic;
    if (clump != NULL) {
        RpClumpForAllAtomics(clump, objCallbackGetAtomic, &next);
    }
    return next;
}

void objRpClumpForAllAtomicsToHide(RpClump *clump) {
    RpClumpForAllAtomics(clump, objRpAtomicCallbackSetAtomicFlagToHide, NULL);
}

void objRpClumpForAllAtomicsToRender(RpClump *clump) {
    RpClumpForAllAtomics(clump, objRpAtomicCallbackSetAtomicFlagToRender, NULL);
}

void objRpClumpForTheAtomicsToHide(RpClump *clump, RwFrame *frame, RwUInt32 boneIndex) {
    s_boneIndex = boneIndex;
    RpClumpForAllAtomics(clump, objRpAtomicCallbackSetAtomicFlagToHide2, frame);
}

void objRpClumpForTheAtomicsToRender(RpClump *clump, RwFrame *frame, RwUInt32 boneIndex) {
    s_boneIndex = boneIndex;
    RpClumpForAllAtomics(clump, objRpAtomicCallbackSetAtomicFlagToRender2, frame);
}

/* What SearchFrameFromFrameID looks for and finds (name inferred). */
struct FrameIDSearch {
    RwFrame *frame;
    RwInt32 id;
};

/* Stores the frame in data->frame when its node ID is data->id, and otherwise searches its
 * children; does nothing once a frame is found. */
static RwFrame *callbackSearchFrameID(RwFrame *frame, void *data) {
    FrameIDSearch *search = static_cast<FrameIDSearch *>(data);
    if (search->frame == NULL) {
        if (search->id == RpHAnimFrameGetID(frame)) {
            search->frame = frame;
        } else {
            RwFrameForAllChildren(frame, callbackSearchFrameID, data);
        }
    }
    return frame;
}

RwFrame *nRenderWare::SearchFrameFromFrameID(RwFrame *frame, int id) {
    FrameIDSearch search;
    search.frame = NULL;
    search.id = id;
    RwFrameForAllChildren(frame, callbackSearchFrameID, &search);
    return search.frame;
}

/* What objClumpGetFrameFromNodeID looks for and finds (name inferred). */
struct NodeIDSearch {
    RwInt32 id;
    RwFrame *frame;
};

/* Stores in data->frame the frame of the node with the ID data->id of the frame's animation
 * hierarchy, and otherwise searches the frame's children; does nothing once a frame is found
 * (name inferred). */
static RwFrame *objCallbackGetFrameFromNodeID(RwFrame *frame, void *data) {
    NodeIDSearch *search = static_cast<NodeIDSearch *>(data);
    if (search->frame != NULL) {
        return frame;
    }
    RpHAnimHierarchy *hierarchy = RpHAnimFrameGetHierarchy(frame);
    if (hierarchy != NULL) {
        for (RwInt32 i = 0; i < hierarchy->numNodes; i++) {
            if (hierarchy->pNodeInfo[i].pFrame != NULL &&
                search->id == hierarchy->pNodeInfo[i].nodeID) {
                search->frame = hierarchy->pNodeInfo[i].pFrame;
                return frame;
            }
        }
    }
    RwFrameForAllChildren(frame, objCallbackGetFrameFromNodeID, data);
    return frame;
}

RwFrame *objClumpGetFrameFromNodeID(RpClump *clump, int id) {
    NodeIDSearch search;
    RwFrame *root = RwFrameGetRoot(static_cast<RwFrame *>(clump->object.parent));
    search.id = id;
    search.frame = NULL;
    objCallbackGetFrameFromNodeID(root, &search);
    return search.frame;
}

/* Stores in *data the animation hierarchy of the frame, or searches its children when it has
 * none. */
static RwFrame *GetChildFrameHierarchy(RwFrame *frame, void *data) {
    RpHAnimHierarchy *hierarchy = RpHAnimFrameGetHierarchy(frame);
    if (hierarchy == NULL) {
        RwFrameForAllChildren(frame, GetChildFrameHierarchy, data);
        return frame;
    }
    *static_cast<RpHAnimHierarchy **>(data) = hierarchy;
    return frame;
}

void objClumpHierarchyAttach(RpClump *clump) {
    RpHAnimHierarchy *hierarchy = NULL;
    RwFrameForAllChildren(RwFrameGetRoot(static_cast<RwFrame *>(clump->object.parent)),
                          GetChildFrameHierarchy, &hierarchy);
    //! @bug RpHAnimHierarchyAttach reads the hierarchy's parent frame at once, so a clump without a
    //! hierarchy below its root fails. Builds without SHADOW_MATCHING skip the call then.
#ifndef SHADOW_MATCHING
    if (hierarchy == NULL) {
        return;
    }
#endif
    RpHAnimHierarchyAttach(hierarchy);
}

/* Gives a texture whose raster has mip levels the filter mode data and, for a palettized
 * raster, sets its LOD values again with edge LOD on, or for a mipmapped one with bias clamp and
 * edge LOD off. A texture without mip levels gets rwFILTERLINEAR for rwFILTERLINEARMIPLINEAR and
 * rwFILTERNEAREST otherwise, and its LOD values again with edge LOD on. */
static RwTexture *objCallbackChangeTextureFilterMode(RwTexture *texture, void *data) {
    RwTextureFilterMode filterMode =
        static_cast<RwTextureFilterMode>(reinterpret_cast<std::intptr_t>(data));
    RwReal lodBias;
    RwBool biasClamp;
    RwBool edgeLOD;
    RwInt32 maxAniso;
    fn_8049A6E4(texture, &lodBias, &biasClamp, &edgeLOD, &maxAniso);
    RwRaster *raster = texture->raster;
    if (RwRasterGetNumLevels(raster) > 1) {
        RwTextureSetFilterMode(texture, filterMode);
        RwInt32 format = RwRasterGetFormat(raster);
        if (format & rwRASTERFORMATPALMASK) {
            RwGameCubeTextureSetLOD(texture, lodBias, biasClamp, TRUE, 0);
        } else if (format & (rwRASTERFORMATMIPMAP | rwRASTERFORMATAUTOMIPMAP)) {
            RwGameCubeTextureSetLOD(texture, lodBias, FALSE, FALSE, 0);
        }
    } else {
        if (filterMode == rwFILTERLINEARMIPLINEAR) {
            RwTextureSetFilterMode(texture, rwFILTERLINEAR);
        } else {
            RwTextureSetFilterMode(texture, rwFILTERNEAREST);
        }
        RwGameCubeTextureSetLOD(texture, lodBias, biasClamp, TRUE, 0);
    }
    return texture;
}

RwBool objChangeTextureFilterMode(RwTexDictionary *dictionary, RwTextureFilterMode filterMode) {
    RwTexDictionaryForAllTextures(dictionary, objCallbackChangeTextureFilterMode,
                                  reinterpret_cast<void *>(std::intptr_t(filterMode)));
    return TRUE;
}

/* Clears the lighting flag of the atomic's geometry. The geometry is not checked. */
static RpAtomic *objRpAtomicCallbackSetGeometryFlagToIgnoreLights(RpAtomic *atomic, void *data) {
    atomic->geometry->flags &= ~rpGEOMETRYLIGHT;
    return atomic;
}

void objRpClumpForAllGeometrysToIgnoreLights(RpClump *clump) {
    RpClumpForAllAtomics(clump, objRpAtomicCallbackSetGeometryFlagToIgnoreLights, NULL);
}

/* The render callback that objCallbackRpAtomicToSetRenderCallbackToUseLight installs: selects and
 * applies the light (an entry of CLIGHT's table) whose number is kept for it, then calls the render
 * callback that it replaced. Like the colour render callbacks below, it needs the game's atomic
 * plugin: without it RpAtomicMCCGetCustomRenderCallBack returns null, which is not checked. */
static RpAtomic *objCallbackRpAtomicRenderToUseLight(RpAtomic *atomic) {
    OBJ_CUSTOMRENDER *customRender = RpAtomicMCCGetCustomRenderCallBack(atomic);
    CLIGHT::Instance()->SetCurrentNum(
        static_cast<RwInt32>(reinterpret_cast<std::intptr_t>(customRender->data)));
    CLIGHT::Instance()->SetLightCurrent();
    customRender->renderCallBack(atomic);
    return atomic;
}

/* Installs objCallbackRpAtomicRenderToUseLight on the atomic and keeps data, the number of a light,
 * and the render callback that it replaces (or the one that was kept when
 * objCallbackRpAtomicRenderToUseLight is installed already; this case needs the plugin). */
static RpAtomic *objCallbackRpAtomicToSetRenderCallbackToUseLight(RpAtomic *atomic, void *data) {
    OBJ_CUSTOMRENDER customRender;
    if (atomic->renderCallBack == objCallbackRpAtomicRenderToUseLight) {
        customRender = *RpAtomicMCCGetCustomRenderCallBack(atomic);
    } else {
        customRender.renderCallBack = atomic->renderCallBack;
    }
    customRender.data = data;
    RpAtomicMCCSetCustomRenderCallBack(atomic, &customRender);
    RpAtomicSetRenderCallBack(atomic, objCallbackRpAtomicRenderToUseLight);
    return atomic;
}

void objRpClumpForAllAtomicsToSetRenderCallbackToUseLight(RpClump *clump, RwUInt32 lightNum) {
    RpClumpForAllAtomics(clump, objCallbackRpAtomicToSetRenderCallbackToUseLight,
                         reinterpret_cast<void *>(std::uintptr_t(lightNum)));
}

/* Saves the material colour in the next free slot of s_savedColors (the last one when all are
 * used). */
static RpMaterial *SaveMaterialColor(RpMaterial *material, void *data) {
    //! @bug With more than 16 materials, the 16th and later ones share the last slot, so
    //! RestoreMaterialColor gives them all the colour of the last one.
    if (s_savedColorCount >= 16) {
        s_savedColorCount = 15;
    }
    RwRGBA *saved = &s_savedColors[s_savedColorCount++];
    *saved = material->color;
    return material;
}

/* Restores the material colour from the next slot of s_savedColors (the last one when all are
 * used). */
static RpMaterial *RestoreMaterialColor(RpMaterial *material, void *data) {
    if (s_savedColorCount >= 16) {
        s_savedColorCount = 15;
    }
    RwRGBA *saved = &s_savedColors[s_savedColorCount++];
    material->color = *saved;
    return material;
}

/* Saves the material colour (SaveMaterialColor), then sets the components whose value in the
 * parameters' colour is not negative and scales each component by its factor, alpha by the one of
 * the user whose screen is drawn. Neither the components nor the scaled results are clamped: each
 * byte keeps the low 8 bits of the 32-bit integer, which assumes that each scaled value fits in an
 * RwInt32. */
static RpMaterial *ApplyMaterialParam(RpMaterial *material, void *data) {
    const MaterialParam *parameters = static_cast<const MaterialParam *>(data);
    if (parameters == NULL) {
        return material;
    }
    SaveMaterialColor(material, NULL);
    RwRGBA color = material->color;
    if (parameters->color.red >= 0.0f) {
        color.red = (RwUInt8)(RwInt32)(255.0f * parameters->color.red);
    }
    if (parameters->color.green >= 0.0f) {
        color.green = (RwUInt8)(RwInt32)(255.0f * parameters->color.green);
    }
    if (parameters->color.blue >= 0.0f) {
        color.blue = (RwUInt8)(RwInt32)(255.0f * parameters->color.blue);
    }
    if (parameters->color.alpha >= 0.0f) {
        color.alpha = (RwUInt8)(RwInt32)(255.0f * parameters->color.alpha);
    }
    const MaterialFactor &factor = parameters->factor;
    color.red = (RwUInt8)(RwInt32)(color.red * factor.red + 0.5f);
    color.green = (RwUInt8)(RwInt32)(color.green * factor.green + 0.5f);
    color.blue = (RwUInt8)(RwInt32)(color.blue * factor.blue + 0.5f);
    color.alpha =
        (RwUInt8)(RwInt32)(color.alpha * factor.alpha[CameraScreenManager::GetCurrentUserID()] +
                           0.5f);
    material->color = color;
    return material;
}

/* The colour render callback without UV animations. */
static RpAtomic *RenderWithMaterialParam(RpAtomic *atomic) {
    OBJ_CUSTOMRENDER *customRender = RpAtomicMCCGetCustomRenderCallBack(atomic);
    MaterialParam *parameters = static_cast<MaterialParam *>(customRender->data);
    RpGeometry *geometry = NULL;
    if (parameters != NULL) {
        CLIGHT::Instance()->SetCurrentNum(parameters->lightNum);
        CLIGHT::Instance()->SetLightCurrent();
        geometry = atomic->geometry;
        if (geometry != NULL) {
            s_savedColorCount = 0;
            RpGeometryForAllMaterials(geometry, ApplyMaterialParam, parameters);
        }
    }
    customRender->renderCallBack(atomic);
    if (geometry != NULL) {
        s_savedColorCount = 0;
        RpGeometryForAllMaterials(geometry, RestoreMaterialColor, NULL);
    }
    return atomic;
}

/* Changes the material colour as ApplyMaterialParam does and, for an environment map material,
 * saves its coefficient in s_envMapCoefficient and scales it by the new alpha when the result is
 * not negative. */
static RpMaterial *ApplyMaterialParamWithEnvMap(RpMaterial *material, void *data) {
    if (data == NULL) {
        return material;
    }
    ApplyMaterialParam(material, data);
    RwRGBA color = material->color;
    if (RpMatFXMaterialGetEffects(material) == rpMATFXEFFECTENVMAP) {
        s_envMapCoefficient = RpMatFXMaterialGetEnvMapCoefficient(material);
        RwReal coefficient = s_envMapCoefficient * ((1.0f / 255.0f) * color.alpha);
        if (coefficient >= 0.0f) {
            RpMatFXMaterialSetEnvMapCoefficient(material, coefficient);
        }
    }
    return material;
}

/* Restores the material colour (RestoreMaterialColor) and, when ApplyMaterialParamWithEnvMap saved
 * a coefficient, the environment map coefficient of an environment map material. */
static RpMaterial *RestoreMaterialWithEnvMap(RpMaterial *material, void *data) {
    RestoreMaterialColor(material, NULL);
    if (s_envMapCoefficient < 0.0f) {
        return material;
    }
    //! @bug s_envMapCoefficient holds only the coefficient that ApplyMaterialParamWithEnvMap saved
    //! last, so every environment map material of the geometry gets that one back, whatever its own
    //! was.
    if (RpMatFXMaterialGetEffects(material) == rpMATFXEFFECTENVMAP) {
        RpMatFXMaterialSetEnvMapCoefficient(material, s_envMapCoefficient);
    }
    return material;
}

/* The colour and environment map render callback without UV animations. */
static RpAtomic *RenderWithMaterialParamEnvMap(RpAtomic *atomic) {
    OBJ_CUSTOMRENDER *customRender = RpAtomicMCCGetCustomRenderCallBack(atomic);
    MaterialParam *parameters = static_cast<MaterialParam *>(customRender->data);
    RpGeometry *geometry = NULL;
    s_envMapCoefficient = -1.0f;
    if (parameters != NULL) {
        CLIGHT::Instance()->SetCurrentNum(parameters->lightNum);
        CLIGHT::Instance()->SetLightCurrent();
        geometry = atomic->geometry;
        if (geometry != NULL) {
            s_savedColorCount = 0;
            RpGeometryForAllMaterials(geometry, ApplyMaterialParamWithEnvMap, parameters);
        }
    }
    customRender->renderCallBack(atomic);
    if (geometry != NULL) {
        s_savedColorCount = 0;
        RpGeometryForAllMaterials(geometry, RestoreMaterialWithEnvMap, NULL);
    }
    return atomic;
}

/* Sets the time of the material's UV animations to the parameters' uvAnimTime and applies them
 * when the material's MatFX effect is a UV transform. */
static RpMaterial *SetMaterialUVAnimTime(RpMaterial *material, void *data) {
    const MaterialParam *parameters = static_cast<const MaterialParam *>(data);
    if (parameters == NULL) {
        return material;
    }
    if (RpMaterialUVAnimExists(material)) {
        fn_804548EC(material, parameters->uvAnimTime);
        RwInt32 effects = RpMatFXMaterialGetEffects(material);
        if (effects == rpMATFXEFFECTUVTRANSFORM || effects == rpMATFXEFFECTDUALUVTRANSFORM) {
            RpMaterialUVAnimApplyUpdate(material);
        }
    }
    return material;
}

/* The colour render callback with UV animations. */
static RpAtomic *RenderWithMaterialParamUVAnim(RpAtomic *atomic) {
    OBJ_CUSTOMRENDER *customRender = RpAtomicMCCGetCustomRenderCallBack(atomic);
    MaterialParam *parameters = static_cast<MaterialParam *>(customRender->data);
    RpGeometry *geometry = NULL;
    if (parameters != NULL) {
        CLIGHT::Instance()->SetCurrentNum(parameters->lightNum);
        CLIGHT::Instance()->SetLightCurrent();
        geometry = atomic->geometry;
        if (geometry != NULL) {
            s_savedColorCount = 0;
            RpGeometryForAllMaterials(geometry, ApplyMaterialParam, parameters);
            RpGeometryForAllMaterials(geometry, SetMaterialUVAnimTime, parameters);
        }
    }
    customRender->renderCallBack(atomic);
    if (geometry != NULL) {
        s_savedColorCount = 0;
        RpGeometryForAllMaterials(geometry, RestoreMaterialColor, NULL);
    }
    return atomic;
}

/* The colour and environment map render callback with UV animations. */
static RpAtomic *RenderWithMaterialParamEnvMapUVAnim(RpAtomic *atomic) {
    OBJ_CUSTOMRENDER *customRender = RpAtomicMCCGetCustomRenderCallBack(atomic);
    MaterialParam *parameters = static_cast<MaterialParam *>(customRender->data);
    RpGeometry *geometry = NULL;
    s_envMapCoefficient = -1.0f;
    if (parameters != NULL) {
        CLIGHT::Instance()->SetCurrentNum(parameters->lightNum);
        CLIGHT::Instance()->SetLightCurrent();
        geometry = atomic->geometry;
        if (geometry != NULL) {
            s_savedColorCount = 0;
            RpGeometryForAllMaterials(geometry, ApplyMaterialParamWithEnvMap, parameters);
        }
        //! @bug The geometry is passed on even when the atomic has none, and
        //! RpGeometryForAllMaterials reads its material list at once. Builds without
        //! SHADOW_MATCHING skip the call then.
#ifdef SHADOW_MATCHING
        RpGeometryForAllMaterials(geometry, SetMaterialUVAnimTime, parameters);
#else
        if (geometry != NULL) {
            RpGeometryForAllMaterials(geometry, SetMaterialUVAnimTime, parameters);
        }
#endif
    }
    customRender->renderCallBack(atomic);
    if (geometry != NULL) {
        s_savedColorCount = 0;
        RpGeometryForAllMaterials(geometry, RestoreMaterialWithEnvMap, NULL);
    }
    return atomic;
}

/* Installs the render callback for data, the parameters, on the atomic and keeps them and the
 * render callback that it replaces (or the one that was kept when this callback is installed
 * already; this case needs the plugin), then makes the geometry modulate the material colours (the
 * geometry is not checked). The callback changes the environment map coefficients too when the
 * atomic has material effects, and sets the UV animation time when the parameters' uvAnimTime is
 * not negative. */
static RpAtomic *SetAtomicMaterialParam(RpAtomic *atomic, void *data) {
    const MaterialParam *parameters = static_cast<const MaterialParam *>(data);
    RpAtomicCallBackRender previous = atomic->renderCallBack;
    RpAtomicCallBackRender renderCallBack;
    if (RpMatFXAtomicQueryEffects(atomic)) {
        if (parameters != NULL && parameters->uvAnimTime >= 0.0f) {
            renderCallBack = RenderWithMaterialParamEnvMapUVAnim;
        } else {
            renderCallBack = RenderWithMaterialParamEnvMap;
        }
    } else if (parameters != NULL && parameters->uvAnimTime >= 0.0f) {
        renderCallBack = RenderWithMaterialParamUVAnim;
    } else {
        renderCallBack = RenderWithMaterialParam;
    }
    OBJ_CUSTOMRENDER customRender;
    if (previous == renderCallBack) {
        customRender = *RpAtomicMCCGetCustomRenderCallBack(atomic);
    } else {
        customRender.renderCallBack = previous;
    }
    customRender.data = data;
    RpAtomicMCCSetCustomRenderCallBack(atomic, &customRender);
    RpAtomicSetRenderCallBack(atomic, renderCallBack);
    atomic->geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
    return atomic;
}

void SetClumpMaterialParam(RpClump *clump, const MaterialParam *parameters) {
    RpClumpForAllAtomics(clump, SetAtomicMaterialParam, const_cast<MaterialParam *>(parameters));
}

void ReduceClumpEnvMapCoefficients(RpClump *clump) {
    s_envMapScale = 0.45f;
    if (clump != NULL) {
        RpClumpForAllAtomics(clump, ScaleAtomicEnvMapCoefficients, NULL);
    }
}

void ReduceWorldEnvMapCoefficients(RpWorld *world) {
    s_envMapScale = 0.45f;
    if (world != NULL) {
        RpWorldForAllMaterials(world, ScaleEnvMapCoefficient, NULL);
    }
}
