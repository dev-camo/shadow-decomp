/* Clump, material and texture helpers: material colour and parameter render callbacks with their
 * installers, scaling of environment map coefficients, texture filter modes, animation hierarchy
 * and frame searches, atomic visibility by frame or bone, an atomic iterator and material colours
 * (USA (GUPE8P) 0x80038120..0x80039528; original file name unknown). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/UnkAtomicData_80037E0C.h"
#include "Game/UnkRenderManager_800289B0.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/fn_80027D5C.h"
#include "Game/fn_80037A80.h"
#include "Game/fn_8003815C.h"
#include "Game/fn_80038198.h"
#include "Game/fn_80038E84.h"
#include "rw/rphanim.h"
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"
#include "rw/rpuvanim.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstddef>
#include <cstdint>

const int lbl_805F1A88 = 0x8;

/* Placed in this file by inference: the unit's only read-only data lies between the data of
 * Game/CharaColliBase.cpp and Game/BitTable.cpp, and this file's colour callbacks are the ones that
 * leave negative components unchanged. */
const RwRGBAReal g_defaultColor = {-1.0f, -1.0f, -1.0f, -1.0f};

/* The atomic after which fn_80039398 looks for the next one. */
static RpAtomic *s_currentAtomic;
/* The frame after which fn_80039140 looks for the next child. */
static RwFrame *s_currentFrame;
/* The bone index that fn_80039178 and fn_80039288 look for. */
static RwUInt8 s_boneIndex;
/* The environment map coefficient that fn_80038620 saves for fn_800385B8, -1.0f when none. */
static RwReal s_envMapCoefficient;
/* The number of material colours that fn_800389A4 has saved and fn_80038950 has restored. */
static RwUInt32 s_savedColorCount;
/* The factor that fn_80039078 applies to the environment map coefficients. */
static RwReal s_envMapScale;

/* The material colours that the colour render callbacks change, saved for after the drawing. */
static RwRGBA s_savedColors[16];

static RwFrame *fn_80039140(RwFrame *frame, void *data);

/* Sets the components of the material colour whose value in *data is not negative, scaled from
 * 0..1 to 0..255. Values above 1 are not clamped: each byte keeps the low 8 bits of the 32-bit
 * integer, which assumes that the scaled value fits in an RwInt32. */
static RpMaterial *fn_80039438(RpMaterial *material, void *data) {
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

/* Sets the colours of the atomic's materials (fn_80039438) and makes its geometry modulate them.
 * The geometry is not checked. */
static RpAtomic *fn_800393E4(RpAtomic *atomic, void *data) {
    RpGeometry *geometry = atomic->geometry;
    RpGeometryForAllMaterials(geometry, fn_80039438, data);
    geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
    return atomic;
}

/* Makes the atomic's geometry modulate the material colours. The geometry is not checked. */
static RpAtomic *fn_800393D0(RpAtomic *atomic, void *data) {
    atomic->geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
    return atomic;
}

/* Stores in *data the atomic after s_currentAtomic, or the first one when s_currentAtomic is
 * NULL. */
static RpAtomic *fn_80039398(RpAtomic *atomic, void *data) {
    RpAtomic **next = static_cast<RpAtomic **>(data);
    if (*next != NULL) {
        return atomic;
    }
    if (s_currentAtomic == atomic) {
        s_currentAtomic = NULL;
    } else if (s_currentAtomic == NULL) {
        *next = atomic;
        s_currentAtomic = atomic;
    }
    return atomic;
}

/* Clears the render flag of the atomic unless it has the flag lbl_805F1A88. */
static RpAtomic *fn_80039380(RpAtomic *atomic, void *data) {
    if (!(RpAtomicGetFlags(atomic) & lbl_805F1A88)) {
        RpAtomicSetFlags(atomic, RpAtomicGetFlags(atomic) & ~rpATOMICRENDER);
    }
    return atomic;
}

/* Returns the child of frame that follows child, the first child when child is null, or null when
 * child is the last child of frame or not one of its children (the frame counterpart of
 * fn_80038FEC; inline function and name inferred). So the callbacks below change the render flag
 * of an atomic without a frame whenever frame has a child.
 * Matching workaround: an inline function. fn_80039178 and fn_80039288 test its result in one
 * condition with the comparison of the two frames; written out in the callbacks, as an early
 * return, an else-if chain or a flag, the search gets a return path of its own and the callbacks
 * grow by 8 to 20 bytes. Revisit when the original helper is identified. */
static inline RwFrame *GetNextChild(RwFrame *frame, RwFrame *child) {
    RwFrame *next = NULL;
    s_currentFrame = child;
    RwFrameForAllChildren(frame, fn_80039140, &next);
    return next;
}

/* Clears the render flag of a skinned atomic when a vertex uses the bone s_boneIndex, and of
 * another atomic when its frame is data or a child of data that has a later sibling. The atomic
 * must have a geometry (not checked). */
static RpAtomic *fn_80039288(RpAtomic *atomic, void *data) {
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
    } else if (frame == atomicFrame || GetNextChild(frame, atomicFrame) != NULL) {
        RpAtomicSetFlags(atomic, RpAtomicGetFlags(atomic) & ~rpATOMICRENDER);
    }
    return atomic;
}

/* Sets the render flag of the atomic unless it has the flag lbl_805F1A88. */
static RpAtomic *fn_80039270(RpAtomic *atomic, void *data) {
    if (!(RpAtomicGetFlags(atomic) & lbl_805F1A88)) {
        RpAtomicSetFlags(atomic, RpAtomicGetFlags(atomic) | rpATOMICRENDER);
    }
    return atomic;
}

/* Sets the render flag of a skinned atomic when a vertex uses the bone s_boneIndex, and of
 * another atomic when its frame is data or a child of data that has a later sibling. The atomic
 * must have a geometry (not checked). */
static RpAtomic *fn_80039178(RpAtomic *atomic, void *data) {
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
    } else if (frame == atomicFrame || GetNextChild(frame, atomicFrame) != NULL) {
        RpAtomicSetFlags(atomic, RpAtomicGetFlags(atomic) | rpATOMICRENDER);
    }
    return atomic;
}

/* Stores in *data the child after s_currentFrame, or the first one when s_currentFrame is
 * NULL. */
static RwFrame *fn_80039140(RwFrame *frame, void *data) {
    RwFrame **next = static_cast<RwFrame **>(data);
    if (*next != NULL) {
        return frame;
    }
    if (s_currentFrame == frame) {
        s_currentFrame = NULL;
    } else if (s_currentFrame == NULL) {
        *next = frame;
        s_currentFrame = frame;
    }
    return frame;
}

extern "C" void fn_80039114(RpClump *clump, const RwRGBAReal *color) {
    RpClumpForAllAtomics(clump, fn_800393E4, const_cast<RwRGBAReal *>(color));
}

extern "C" void fn_800390E8(RpClump *clump) {
    RpClumpForAllAtomics(clump, fn_800393D0, NULL);
}

/* Multiplies the environment map coefficient of the material by s_envMapScale and clamps it to
 * 0..1. */
static RpMaterial *fn_80039078(RpMaterial *material, void *data) {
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

/* Calls fn_80039078 for each material of the atomic's geometry, if it has one. */
static RpAtomic *fn_80039030(RpAtomic *atomic, void *data) {
    RpGeometry *geometry = atomic->geometry;
    if (geometry != NULL) {
        RpGeometryForAllMaterials(geometry, fn_80039078, NULL);
    }
    return atomic;
}

extern "C" RpAtomic *fn_80038FEC(RpClump *clump, RpAtomic *atomic) {
    RpAtomic *next = NULL;
    s_currentAtomic = atomic;
    if (clump != NULL) {
        RpClumpForAllAtomics(clump, fn_80039398, &next);
    }
    return next;
}

extern "C" void fn_80038FC0(RpClump *clump) {
    RpClumpForAllAtomics(clump, fn_80039380, NULL);
}

extern "C" void fn_80038F94(RpClump *clump) {
    RpClumpForAllAtomics(clump, fn_80039270, NULL);
}

extern "C" void fn_80038F60(RpClump *clump, RwFrame *frame, RwInt32 boneIndex) {
    s_boneIndex = boneIndex;
    RpClumpForAllAtomics(clump, fn_80039288, frame);
}

extern "C" void fn_80038F2C(RpClump *clump, RwFrame *frame, RwInt32 boneIndex) {
    s_boneIndex = boneIndex;
    RpClumpForAllAtomics(clump, fn_80039178, frame);
}

/* What fn_80038E84 looks for and finds (placeholder name). */
struct UnkFrameSearch_80038E84 {
    RwFrame *frame;
    RwInt32 id;
};

/* Stores the frame in data->frame when its node ID is data->id, and otherwise searches its
 * children; does nothing once a frame is found. */
static RwFrame *fn_80038EC4(RwFrame *frame, void *data) {
    UnkFrameSearch_80038E84 *search = static_cast<UnkFrameSearch_80038E84 *>(data);
    if (search->frame == NULL) {
        if (search->id == RpHAnimFrameGetID(frame)) {
            search->frame = frame;
        } else {
            RwFrameForAllChildren(frame, fn_80038EC4, data);
        }
    }
    return frame;
}

extern "C" RwFrame *fn_80038E84(RwFrame *frame, int id) {
    UnkFrameSearch_80038E84 search;
    search.frame = NULL;
    search.id = id;
    RwFrameForAllChildren(frame, fn_80038EC4, &search);
    return search.frame;
}

/* What fn_80038D24 looks for and finds (placeholder name). */
struct UnkNodeSearch_80038D24 {
    RwInt32 id;
    RwFrame *frame;
};

/* Stores in data->frame the frame of the node with the ID data->id of the frame's animation
 * hierarchy, and otherwise searches the frame's children; does nothing once a frame is found. */
static RwFrame *fn_80038DD8(RwFrame *frame, void *data) {
    UnkNodeSearch_80038D24 *search = static_cast<UnkNodeSearch_80038D24 *>(data);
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
    RwFrameForAllChildren(frame, fn_80038DD8, data);
    return frame;
}

extern "C" RwFrame *fn_80038D24(RpClump *clump, int id) {
    UnkNodeSearch_80038D24 search;
    RwFrame *root = RwFrameGetRoot(static_cast<RwFrame *>(clump->object.parent));
    search.id = id;
    search.frame = NULL;
    fn_80038DD8(root, &search);
    return search.frame;
}

/* Stores in *data the animation hierarchy of the frame, or searches its children when it has
 * none. */
static RwFrame *fn_80038CC8(RwFrame *frame, void *data) {
    RpHAnimHierarchy *hierarchy = RpHAnimFrameGetHierarchy(frame);
    if (hierarchy == NULL) {
        RwFrameForAllChildren(frame, fn_80038CC8, data);
        return frame;
    }
    *static_cast<RpHAnimHierarchy **>(data) = hierarchy;
    return frame;
}

extern "C" void fn_80038C84(RpClump *clump) {
    RpHAnimHierarchy *hierarchy = NULL;
    RwFrameForAllChildren(RwFrameGetRoot(static_cast<RwFrame *>(clump->object.parent)), fn_80038CC8,
                          &hierarchy);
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
static RwTexture *fn_80038B88(RwTexture *texture, void *data) {
    RwInt32 filterMode = static_cast<RwInt32>(reinterpret_cast<std::intptr_t>(data));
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

extern "C" int fn_80038B58(RwTexDictionary *dictionary, int filterMode) {
    RwTexDictionaryForAllTextures(dictionary, fn_80038B88,
                                  reinterpret_cast<void *>(std::intptr_t(filterMode)));
    return TRUE;
}

/* Clears the lighting flag of the atomic's geometry. The geometry is not checked. */
static RpAtomic *fn_80038B44(RpAtomic *atomic, void *data) {
    atomic->geometry->flags &= ~rpGEOMETRYLIGHT;
    return atomic;
}

extern "C" void fn_80038B18(RpClump *clump) {
    RpClumpForAllAtomics(clump, fn_80038B44, NULL);
}

/* The render callback that fn_80038A24 installs: selects and applies the render manager entry
 * that the link keeps, then calls the render callback that the link keeps. Like the colour render
 * callbacks below, it does not check the link: the game's atomic plugin must be registered
 * (fn_80037D04 returns null otherwise). */
static RpAtomic *fn_80038AB8(RpAtomic *atomic) {
    UnkAtomicRenderLink_80037D04 *link = fn_80037D04(atomic);
    UnkRenderManagerSingleton_800289B0::Instance()->SelectEntry(
        static_cast<RwInt32>(reinterpret_cast<std::intptr_t>(link->data)));
    UnkRenderManagerSingleton_800289B0::Instance()->ApplySelectedEntry();
    link->renderCallBack(atomic);
    return atomic;
}

/* Keeps data, a render manager entry, in the atomic's link and installs fn_80038AB8, keeping
 * the render callback it replaces (or the link's callback when fn_80038AB8 is already
 * installed). The link is not checked when fn_80038AB8 is already installed. */
static RpAtomic *fn_80038A24(RpAtomic *atomic, void *data) {
    UnkAtomicRenderLink_80037D04 link;
    if (atomic->renderCallBack == fn_80038AB8) {
        link = *fn_80037D04(atomic);
    } else {
        link.renderCallBack = atomic->renderCallBack;
    }
    link.data = data;
    fn_80037D28(atomic, &link);
    RpAtomicSetRenderCallBack(atomic, fn_80038AB8);
    return atomic;
}

extern "C" void fn_800389F8(RpClump *clump, int value) {
    RpClumpForAllAtomics(clump, fn_80038A24, reinterpret_cast<void *>(std::intptr_t(value)));
}

/* Saves the material colour in the next free slot of s_savedColors (the last one when all are
 * used). */
static RpMaterial *fn_800389A4(RpMaterial *material, void *data) {
    //! @bug With more than 16 materials, the 16th and later ones share the last slot, so
    //! fn_80038950 gives them all the colour of the last one.
    if (s_savedColorCount >= 16) {
        s_savedColorCount = 15;
    }
    RwRGBA *saved = &s_savedColors[s_savedColorCount++];
    *saved = material->color;
    return material;
}

/* Restores the material colour from the next slot of s_savedColors (the last one when all are
 * used). */
static RpMaterial *fn_80038950(RpMaterial *material, void *data) {
    if (s_savedColorCount >= 16) {
        s_savedColorCount = 15;
    }
    RwRGBA *saved = &s_savedColors[s_savedColorCount++];
    material->color = *saved;
    return material;
}

/* Saves the material colour (fn_800389A4), then sets the components whose value in the
 * parameters' colour is not negative and scales each component by its factor: red, green and
 * blue by the last three, alpha by the one of the current screen. Neither the components nor the
 * scaled results are clamped: each byte keeps the low 8 bits of the 32-bit integer, which assumes
 * that each scaled value fits in an RwInt32. */
static RpMaterial *fn_80038780(RpMaterial *material, void *data) {
    const Unk801A35ACParameters *parameters = static_cast<const Unk801A35ACParameters *>(data);
    if (parameters == NULL) {
        return material;
    }
    fn_800389A4(material, NULL);
    RwRGBA color = material->color;
    if (parameters->field_0x0.red >= 0.0f) {
        color.red = (RwUInt8)(RwInt32)(255.0f * parameters->field_0x0.red);
    }
    if (parameters->field_0x0.green >= 0.0f) {
        color.green = (RwUInt8)(RwInt32)(255.0f * parameters->field_0x0.green);
    }
    if (parameters->field_0x0.blue >= 0.0f) {
        color.blue = (RwUInt8)(RwInt32)(255.0f * parameters->field_0x0.blue);
    }
    if (parameters->field_0x0.alpha >= 0.0f) {
        color.alpha = (RwUInt8)(RwInt32)(255.0f * parameters->field_0x0.alpha);
    }
    const float *factors = parameters->field_0x10;
    color.red = (RwUInt8)(RwInt32)(color.red * factors[2] + 0.5f);
    color.green = (RwUInt8)(RwInt32)(color.green * factors[3] + 0.5f);
    color.blue = (RwUInt8)(RwInt32)(color.blue * factors[4] + 0.5f);
    color.alpha =
        (RwUInt8)(RwInt32)(color.alpha * factors[UnkSingleton_8000DCC0::fn_800623A8()] + 0.5f);
    material->color = color;
    return material;
}

/* The colour render callback without UV animations. */
static RpAtomic *fn_800386C4(RpAtomic *atomic) {
    UnkAtomicRenderLink_80037D04 *link = fn_80037D04(atomic);
    Unk801A35ACParameters *parameters = static_cast<Unk801A35ACParameters *>(link->data);
    RpGeometry *geometry = NULL;
    if (parameters != NULL) {
        UnkRenderManagerSingleton_800289B0::Instance()->SelectEntry(parameters->field_0x24);
        UnkRenderManagerSingleton_800289B0::Instance()->ApplySelectedEntry();
        geometry = atomic->geometry;
        if (geometry != NULL) {
            s_savedColorCount = 0;
            RpGeometryForAllMaterials(geometry, fn_80038780, parameters);
        }
    }
    link->renderCallBack(atomic);
    if (geometry != NULL) {
        s_savedColorCount = 0;
        RpGeometryForAllMaterials(geometry, fn_80038950, NULL);
    }
    return atomic;
}

/* Changes the material colour as fn_80038780 does and, for an environment map material, saves
 * its coefficient in s_envMapCoefficient and scales it by the new alpha when the result is not
 * negative. */
static RpMaterial *fn_80038620(RpMaterial *material, void *data) {
    if (data == NULL) {
        return material;
    }
    fn_80038780(material, data);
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

/* Restores the material colour (fn_80038950) and, when fn_80038620 saved a coefficient, the
 * environment map coefficient of an environment map material. */
static RpMaterial *fn_800385B8(RpMaterial *material, void *data) {
    fn_80038950(material, NULL);
    if (s_envMapCoefficient < 0.0f) {
        return material;
    }
    //! @bug s_envMapCoefficient holds only the coefficient that fn_80038620 saved last, so every
    //! environment map material of the geometry gets that one back, whatever its own was.
    if (RpMatFXMaterialGetEffects(material) == rpMATFXEFFECTENVMAP) {
        RpMatFXMaterialSetEnvMapCoefficient(material, s_envMapCoefficient);
    }
    return material;
}

/* The colour and environment map render callback without UV animations. */
static RpAtomic *fn_800384F4(RpAtomic *atomic) {
    UnkAtomicRenderLink_80037D04 *link = fn_80037D04(atomic);
    Unk801A35ACParameters *parameters = static_cast<Unk801A35ACParameters *>(link->data);
    RpGeometry *geometry = NULL;
    s_envMapCoefficient = -1.0f;
    if (parameters != NULL) {
        UnkRenderManagerSingleton_800289B0::Instance()->SelectEntry(parameters->field_0x24);
        UnkRenderManagerSingleton_800289B0::Instance()->ApplySelectedEntry();
        geometry = atomic->geometry;
        if (geometry != NULL) {
            s_savedColorCount = 0;
            RpGeometryForAllMaterials(geometry, fn_80038620, parameters);
        }
    }
    link->renderCallBack(atomic);
    if (geometry != NULL) {
        s_savedColorCount = 0;
        RpGeometryForAllMaterials(geometry, fn_800385B8, NULL);
    }
    return atomic;
}

/* Sets the time of the material's UV animations to the parameters' field_0x28 and applies them
 * when the material's MatFX effect is a UV transform. */
static RpMaterial *fn_80038484(RpMaterial *material, void *data) {
    const Unk801A35ACParameters *parameters = static_cast<const Unk801A35ACParameters *>(data);
    if (parameters == NULL) {
        return material;
    }
    if (RpMaterialUVAnimExists(material)) {
        fn_804548EC(material, parameters->field_0x28);
        RwInt32 effects = RpMatFXMaterialGetEffects(material);
        if (effects == rpMATFXEFFECTUVTRANSFORM || effects == rpMATFXEFFECTDUALUVTRANSFORM) {
            RpMaterialUVAnimApplyUpdate(material);
        }
    }
    return material;
}

/* The colour render callback with UV animations. */
static RpAtomic *fn_800383B4(RpAtomic *atomic) {
    UnkAtomicRenderLink_80037D04 *link = fn_80037D04(atomic);
    Unk801A35ACParameters *parameters = static_cast<Unk801A35ACParameters *>(link->data);
    RpGeometry *geometry = NULL;
    if (parameters != NULL) {
        UnkRenderManagerSingleton_800289B0::Instance()->SelectEntry(parameters->field_0x24);
        UnkRenderManagerSingleton_800289B0::Instance()->ApplySelectedEntry();
        geometry = atomic->geometry;
        if (geometry != NULL) {
            s_savedColorCount = 0;
            RpGeometryForAllMaterials(geometry, fn_80038780, parameters);
            RpGeometryForAllMaterials(geometry, fn_80038484, parameters);
        }
    }
    link->renderCallBack(atomic);
    if (geometry != NULL) {
        s_savedColorCount = 0;
        RpGeometryForAllMaterials(geometry, fn_80038950, NULL);
    }
    return atomic;
}

/* The colour and environment map render callback with UV animations. */
static RpAtomic *fn_800382DC(RpAtomic *atomic) {
    UnkAtomicRenderLink_80037D04 *link = fn_80037D04(atomic);
    Unk801A35ACParameters *parameters = static_cast<Unk801A35ACParameters *>(link->data);
    RpGeometry *geometry = NULL;
    s_envMapCoefficient = -1.0f;
    if (parameters != NULL) {
        UnkRenderManagerSingleton_800289B0::Instance()->SelectEntry(parameters->field_0x24);
        UnkRenderManagerSingleton_800289B0::Instance()->ApplySelectedEntry();
        geometry = atomic->geometry;
        if (geometry != NULL) {
            s_savedColorCount = 0;
            RpGeometryForAllMaterials(geometry, fn_80038620, parameters);
        }
        //! @bug The geometry is passed on even when the atomic has none, and
        //! RpGeometryForAllMaterials reads its material list at once. Builds without
        //! SHADOW_MATCHING skip the call then.
#ifdef SHADOW_MATCHING
        RpGeometryForAllMaterials(geometry, fn_80038484, parameters);
#else
        if (geometry != NULL) {
            RpGeometryForAllMaterials(geometry, fn_80038484, parameters);
        }
#endif
    }
    link->renderCallBack(atomic);
    if (geometry != NULL) {
        s_savedColorCount = 0;
        RpGeometryForAllMaterials(geometry, fn_800385B8, NULL);
    }
    return atomic;
}

/* Keeps data, the parameters, in the atomic's link and installs the render callback for them,
 * keeping the render callback it replaces (or the link's callback when that one is already
 * installed), then makes the geometry modulate the material colours (the geometry is not
 * checked). The callback changes the environment map coefficients too when the atomic has
 * material effects, and sets the UV animation time when the parameters' field_0x28 is not
 * negative. The link is not checked when that callback is already installed. */
static RpAtomic *fn_800381C4(RpAtomic *atomic, void *data) {
    const Unk801A35ACParameters *parameters = static_cast<const Unk801A35ACParameters *>(data);
    RpAtomicCallBackRender previous = atomic->renderCallBack;
    RpAtomicCallBackRender renderCallBack;
    if (RpMatFXAtomicQueryEffects(atomic)) {
        if (parameters != NULL && parameters->field_0x28 >= 0.0f) {
            renderCallBack = fn_800382DC;
        } else {
            renderCallBack = fn_800384F4;
        }
    } else if (parameters != NULL && parameters->field_0x28 >= 0.0f) {
        renderCallBack = fn_800383B4;
    } else {
        renderCallBack = fn_800386C4;
    }
    UnkAtomicRenderLink_80037D04 link;
    if (previous == renderCallBack) {
        link = *fn_80037D04(atomic);
    } else {
        link.renderCallBack = previous;
    }
    link.data = data;
    fn_80037D28(atomic, &link);
    RpAtomicSetRenderCallBack(atomic, renderCallBack);
    atomic->geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
    return atomic;
}

extern "C" void fn_80038198(RpClump *clump, Unk801A35ACParameters *parameters) {
    RpClumpForAllAtomics(clump, fn_800381C4, parameters);
}

extern "C" void fn_8003815C(RpClump *clump) {
    s_envMapScale = 0.45f;
    if (clump != NULL) {
        RpClumpForAllAtomics(clump, fn_80039030, NULL);
    }
}

extern "C" void fn_80038120(RpWorld *world) {
    s_envMapScale = 0.45f;
    if (world != NULL) {
        RpWorldForAllMaterials(world, fn_80039078, NULL);
    }
}
