/* The game's atomic plugin (Game/RpAtomicMCC.h) and functions that draw a clump in one colour or
 * animate its delta morphing (USA (GUPE8P) 0x800379E8..0x80038120; file name inferred). Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * RpAtomicMCCGetColor, RpAtomicMCCSetMaterialPointer and RpAtomicMCCSetActive are only expanded
 * here: RenderWithColor uses the first and MCCDataReadStream the others, and the linker drops the
 * copies that nothing calls. The E3 2005 prototype (G9SJ8P) keeps one of the first (0x8004EBC0). An
 * unstripped PS2 binary of Sonic Heroes has all three, in this order, and one more function, of
 * which this game shows no trace: RpAtomicMCCGetMaterialPointer, behind RpAtomicMCCGetColor. */
#include "Game/RpAtomicMCC.h"
#include "rw/rpdmorph.h"
#include "rw/rwcore.h"
#include <cstddef>
#include <cstdint>

/* The offset of the plugin's data in an atomic, -1 until the plugin is registered. */
static RwInt32 LocalOffset = -1;

#define MCCDATA(atomic) RWPLUGINOFFSET(MCCData, atomic, LocalOffset)

/* Clears all but the render callback. */
static void *MCCDataConstructor(void *object, RwInt32 offset, RwInt32 size) {
    if (LocalOffset > 0) {
        RwRGBA color = {0, 0, 0, 0};
        MCCDATA(object)->color = color;
        MCCDATA(object)->material = NULL;
        MCCDATA(object)->active = FALSE;
        for (RwInt32 i = 0; i < 3; i++) {
            MCCDATA(object)->usrData[i] = 0;
        }
    }
    return object;
}

static void *MCCDataDestructor(void *object, RwInt32 offset, RwInt32 size) {
    return object;
}

/* Copies all but the render callback. */
static void *MCCDataCopier(void *dst, const void *src, RwInt32 offset, RwInt32 size) {
    MCCDATA(dst)->color = MCCDATA(src)->color;
    MCCDATA(dst)->material = MCCDATA(src)->material;
    MCCDATA(dst)->active = MCCDATA(src)->active;
    for (RwInt32 i = 0; i < 3; i++) {
        MCCDATA(dst)->usrData[i] = MCCDATA(src)->usrData[i];
    }
    return dst;
}

/* Returns NULL when fewer bytes than a record are read. */
static RwStream *MCCDataReadStream(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                                   RwInt32 size) {
    MCCStreamData data;
    if (RwStreamRead(stream, &data, sizeof(data)) != sizeof(data)) {
        return NULL;
    }
    RwMemNative32(&data, sizeof(data));
    RpAtomic *atomic = static_cast<RpAtomic *>(object);
    RpAtomicMCCSetColor(atomic, &data.color);
    RpAtomicMCCSetMaterialPointer(atomic,
                                  reinterpret_cast<RpMaterial *>(std::uintptr_t(data.material)));
    RpAtomicMCCSetActive(atomic, data.active);
    //! @bug The setter takes a byte count. Passing the word count (3) copies no user data.
    RpAtomicMCCSetUsrData(atomic, data.usrData, 3);
    return stream;
}

/* Returns NULL when the write fails. */
static RwStream *MCCDataWriteStream(RwStream *stream, RwInt32 length, const void *object,
                                    RwInt32 offset, RwInt32 size) {
    const MCCData *src = MCCDATA(object);
    MCCStreamData data;
    data.color = src->color;
    data.material = static_cast<RwUInt32>(reinterpret_cast<std::uintptr_t>(src->material));
    data.active = src->active;
    for (RwInt32 i = 0; i < 3; i++) {
        data.usrData[i] = static_cast<RwUInt32>(src->usrData[i]);
    }
    //! @bug The two reserved words are not set, so their 8 bytes are written as they are on the
    //! stack. The reader ignores them.
    /* Matching workaround: the original fills only the first 0x18 bytes of its buffer (USA (GUPE8P)
     * 0x80037EB4..0x80037F04) before it writes all 0x20. Clear the reserved words outside matching
     * builds. Revisit if a writer of that part is found. */
#ifndef SHADOW_MATCHING
    data.reserved[0] = 0;
    data.reserved[1] = 0;
#endif
    RwMemLittleEndian32(&data, sizeof(data));
    if (RwStreamWrite(stream, &data, sizeof(data)) != NULL) {
        return stream;
    }
    return NULL;
}

static RwInt32 MCCDataGetStreamSize(const void *object, RwInt32 offset, RwInt32 size) {
    return sizeof(MCCStreamData);
}

RwBool RpAtomicMCCPluginAttach(void) {
    LocalOffset = RpAtomicRegisterPlugin(sizeof(MCCData), 0x1FF, MCCDataConstructor,
                                         MCCDataDestructor, MCCDataCopier);
    if (LocalOffset < 0) {
        return FALSE;
    }
    RwInt32 streamOffset = RpAtomicRegisterPluginStream(0x1FF, MCCDataReadStream,
                                                        MCCDataWriteStream, MCCDataGetStreamSize);
    if (streamOffset != LocalOffset) {
        return FALSE;
    }
    return TRUE;
}

RwRGBA *RpAtomicMCCGetColor(RpAtomic *atomic) {
    if (LocalOffset > 0) {
        return &MCCDATA(atomic)->color;
    }
    return NULL;
}

RwBool RpAtomicMCCSetColor(RpAtomic *atomic, const RwRGBA *color) {
    if (LocalOffset > 0) {
        MCCDATA(atomic)->color = *color;
        return TRUE;
    }
    return FALSE;
}

RwBool RpAtomicMCCSetMaterialPointer(RpAtomic *atomic, RpMaterial *material) {
    if (LocalOffset > 0) {
        MCCDATA(atomic)->material = material;
        return TRUE;
    }
    return FALSE;
}

RwBool RpAtomicMCCSetActive(RpAtomic *atomic, RwBool active) {
    if (LocalOffset > 0) {
        MCCDATA(atomic)->active = active;
        return TRUE;
    }
    return FALSE;
}

RwBool RpAtomicMCCSetUsrData(RpAtomic *atomic, const void *data, RwInt32 size) {
    if (LocalOffset > 0) {
        const std::intptr_t *values = static_cast<const std::intptr_t *>(data);
        for (RwInt32 i = 0; i < size / static_cast<RwInt32>(sizeof(*values)); i++) {
            MCCDATA(atomic)->usrData[i] = values[i];
        }
        return TRUE;
    }
    return FALSE;
}

std::intptr_t *RpAtomicMCCGetUsrData(RpAtomic *atomic) {
    if (LocalOffset > 0) {
        return MCCDATA(atomic)->usrData;
    }
    return NULL;
}

RwBool RpAtomicMCCSetCustomRenderCallBack(RpAtomic *atomic, OBJ_CUSTOMRENDER *customRender) {
    if (LocalOffset > 0) {
        MCCDATA(atomic)->customRender = *customRender;
        return TRUE;
    }
    return FALSE;
}

OBJ_CUSTOMRENDER *RpAtomicMCCGetCustomRenderCallBack(RpAtomic *atomic) {
    if (LocalOffset > 0) {
        return &MCCDATA(atomic)->customRender;
    }
    return NULL;
}

/* Sets the colour of material to *data. */
static RpMaterial *SetMaterialColor(RpMaterial *material, void *data) {
    material->color = *static_cast<const RwRGBA *>(data);
    return material;
}

/* The render callback of SetClumpRenderColor: gives the atomic's colour to every material of the
 * geometry, makes the geometry modulate the material colours, then calls the render callback that
 * it replaced. The plugin must be registered: without it RpAtomicMCCGetColor and
 * RpAtomicMCCGetCustomRenderCallBack return NULL, which is not checked. */
static RpAtomic *RenderWithColor(RpAtomic *atomic) {
    RpGeometry *geometry = atomic->geometry;
    if (geometry != NULL) {
        geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
        RpGeometryForAllMaterials(geometry, SetMaterialColor, RpAtomicMCCGetColor(atomic));
    }
    RpAtomicMCCGetCustomRenderCallBack(atomic)->renderCallBack(atomic);
    return atomic;
}

/* Stores *data as the atomic's colour and installs RenderWithColor, keeping the render callback
 * that it replaces (or the one that was kept when RenderWithColor is installed already). In that
 * second case the plugin must be registered. */
static RpAtomic *SetAtomicRenderColor(RpAtomic *atomic, void *data) {
    const RwRGBA *color = static_cast<const RwRGBA *>(data);
    OBJ_CUSTOMRENDER customRender;
    RpAtomicMCCSetColor(atomic, color);
    if (atomic->renderCallBack == RenderWithColor) {
        customRender = *RpAtomicMCCGetCustomRenderCallBack(atomic);
    } else {
        customRender.renderCallBack = atomic->renderCallBack;
    }
    customRender.data = data;
    RpAtomicMCCSetCustomRenderCallBack(atomic, &customRender);
    RpAtomicSetRenderCallBack(atomic, RenderWithColor);
    return atomic;
}

void SetClumpRenderColor(RpClump *clump, const RwRGBA *color) {
    RpClumpForAllAtomics(clump, SetAtomicRenderColor, const_cast<RwRGBA *>(color));
}

static RpAtomic *SetAtomicDMorphAnimation(RpAtomic *atomic, void *data) {
    RpDMorphAtomicSetAnimation(atomic, static_cast<RpDMorphAnimation *>(data));
    return atomic;
}

/* Advances the delta morph animation of the atomic by *data. */
static RpAtomic *AddAtomicDMorphTime(RpAtomic *atomic, void *data) {
    RpDMorphAtomicAddTime(atomic, *static_cast<RwReal *>(data));
    return atomic;
}

/* Sets each delta morph value of the atomic to *data. It does not check the values that
 * RpDMorphAtomicGetDMorphValues returns, which are NULL when their allocation fails. */
static RpAtomic *SetAtomicDMorphValues(RpAtomic *atomic, void *data) {
    RpGeometry *geometry = atomic->geometry;
    if (geometry != NULL) {
        RwInt32 count = RpDMorphGeometryGetNumDMorphTargets(geometry);
        if (count > 0) {
            RwReal *values = RpDMorphAtomicGetDMorphValues(atomic);
            for (RwInt32 i = 0; i < count; i++) {
                *values++ = *static_cast<RwReal *>(data);
            }
        }
    }
    return atomic;
}

void SetClumpDMorphAnimation(RpClump *clump, RpDMorphAnimation *animation) {
    if (clump != NULL) {
        RpClumpForAllAtomics(clump, SetAtomicDMorphAnimation, animation);
    }
}

void AddClumpDMorphTime(RpClump *clump, float time) {
    if (clump != NULL) {
        RpClumpForAllAtomics(clump, AddAtomicDMorphTime, &time);
    }
}

void SetClumpDMorphValue(RpClump *clump, float value) {
    if (value < 0.0f) {
        value = 0.0f;
    } else if (value > 1.0f) {
        value = 1.0f;
    }
    if (clump != NULL) {
        RpClumpForAllAtomics(clump, SetAtomicDMorphValues, &value);
    }
}
