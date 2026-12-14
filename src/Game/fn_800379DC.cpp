/* The game's atomic plugin (ID 0x1FF): a colour, two words, three parameter words and a render
 * link kept with each atomic, the stream callbacks that save all but the link, the clump functions
 * that set the colour, set or advance the delta morph animation and set the delta morph weights,
 * and the empty functions of UnkLock_800379E4 (USA (GUPE8P) 0x800379DC..0x80038120; original file
 * name unknown).
 *
 * Compiled with -inline auto,level=1,deferred, like Game/fn_80048E90.cpp: the stream read callback
 * expands its call of fn_80037D80, which other files call, while fn_80037BB0 keeps its calls. The
 * E3 2005 prototype (G9SJ8P) has the plugin functions at 0x8004E854..0x8004EF14 without
 * fn_800379E8 and fn_80037AB4 and with one more accessor, which returns the whole plugin data
 * (0x8004EBC0); there the read callback also expands the colour setter and fn_80037BB0 expands its
 * calls. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/UnkAtomicData_80037E0C.h"
#include "Game/UnkLock_800379E4.h"
#include "Game/fn_80037A80.h"
#include "rw/rpdmorph.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstddef>

/* The offset of the plugin data in an atomic, -1 until fn_80037E0C registers the plugin. */
static RwInt32 s_atomicDataOffset = -1;

#define ATOMICDATA(atomic) RWPLUGINOFFSET(UnkAtomicData_80037E0C, atomic, s_atomicDataOffset)

/* The plugin constructor: clears all but the render link. */
static void *fn_8003809C(void *object, RwInt32 offset, RwInt32 size) {
    if (s_atomicDataOffset > 0) {
        RwRGBA color = {0, 0, 0, 0};
        ATOMICDATA(object)->color = color;
        ATOMICDATA(object)->field_0x4 = 0;
        ATOMICDATA(object)->field_0x8 = 0;
        for (RwInt32 i = 0; i < 3; i++) {
            ATOMICDATA(object)->field_0xC[i] = 0;
        }
    }
    return object;
}

/* The plugin destructor: does nothing. */
static void *fn_80038098(void *object, RwInt32 offset, RwInt32 size) {
    return object;
}

/* The plugin copy callback: copies all but the render link. */
static void *fn_80038020(void *dst, const void *src, RwInt32 offset, RwInt32 size) {
    ATOMICDATA(dst)->color = ATOMICDATA(src)->color;
    ATOMICDATA(dst)->field_0x4 = ATOMICDATA(src)->field_0x4;
    ATOMICDATA(dst)->field_0x8 = ATOMICDATA(src)->field_0x8;
    for (RwInt32 i = 0; i < 3; i++) {
        ATOMICDATA(dst)->field_0xC[i] = ATOMICDATA(src)->field_0xC[i];
    }
    return dst;
}

/* The stream read callback: reads the 0x20 bytes that fn_80037E98 writes and sets the colour,
 * field_0x4, field_0x8 and the parameters from them. Returns NULL when fewer bytes are read. */
static RwStream *fn_80037F4C(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                             RwInt32 size) {
    UnkAtomicData_80037E0C data;
    if (fn_80480D4C(stream, &data, sizeof(data)) != sizeof(data)) {
        return NULL;
    }
    fn_8047D254(&data, sizeof(data));
    RpAtomic *atomic = static_cast<RpAtomic *>(object);
    fn_80037DCC(atomic, &data.color);
    /* Not matching: the original loads data.field_0x4 and data.field_0x8 before each offset test
     * (USA (GUPE8P) 0x80037F9C and 0x80037FB4), as for the argument of an expanded call, and
     * this source loads them after it (6 words). The game has no out-of-line function that
     * stores either field, so the source writes the stores out. */
    if (s_atomicDataOffset > 0) {
        ATOMICDATA(atomic)->field_0x4 = data.field_0x4;
    }
    if (s_atomicDataOffset > 0) {
        ATOMICDATA(atomic)->field_0x8 = data.field_0x8;
    }
    //! @bug The size is the number of parameters, not their byte count, so fn_80037D80 copies
    //! 3 / 4 = 0 words and the parameters are not read back.
    fn_80037D80(atomic, data.field_0xC, 3);
    return stream;
}

/* The stream write callback: writes the colour, field_0x4, field_0x8 and the parameters as a
 * 0x20-byte chunk. Returns NULL when the write fails. */
static RwStream *fn_80037E98(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                             RwInt32 size) {
    const UnkAtomicData_80037E0C *src = ATOMICDATA(object);
    UnkAtomicData_80037E0C data;
    data.color = src->color;
    data.field_0x4 = src->field_0x4;
    data.field_0x8 = src->field_0x8;
    for (RwInt32 i = 0; i < 3; i++) {
        data.field_0xC[i] = src->field_0xC[i];
    }
    //! @bug The render link of data is not set, so its 8 bytes are written as they are on the
    //! stack. The read callback ignores them.
    /* Matching workaround: the original fills only the first 0x18 bytes of its buffer (USA (GUPE8P)
     * 0x80037EB4..0x80037F04) before it writes all 0x20. Clear the link outside matching builds.
     * Revisit if a writer of the link part is found. */
#ifndef SHADOW_MATCHING
    data.renderLink.color = NULL;
    data.renderLink.renderCallBack = NULL;
#endif
    fn_8047D158(&data, sizeof(data));
    if (fn_80480ED0(stream, &data, sizeof(data)) != NULL) {
        return stream;
    }
    return NULL;
}

/* The stream size callback. */
static RwInt32 fn_80037E90(const void *object, RwInt32 offset, RwInt32 size) {
    return sizeof(UnkAtomicData_80037E0C);
}

extern "C" int fn_80037E0C(void) {
    s_atomicDataOffset =
        fn_80458B6C(sizeof(UnkAtomicData_80037E0C), 0x1FF, fn_8003809C, fn_80038098, fn_80038020);
    if (s_atomicDataOffset < 0) {
        return FALSE;
    }
    RwInt32 streamOffset = fn_80458BEC(0x1FF, fn_80037F4C, fn_80037E98, fn_80037E90);
    if (streamOffset != s_atomicDataOffset) {
        return FALSE;
    }
    return TRUE;
}

extern "C" RwBool fn_80037DCC(RpAtomic *atomic, const RwRGBA *color) {
    if (s_atomicDataOffset > 0) {
        ATOMICDATA(atomic)->color = *color;
        return TRUE;
    }
    return FALSE;
}

extern "C" RwBool fn_80037D80(RpAtomic *atomic, const void *params, RwInt32 size) {
    if (s_atomicDataOffset > 0) {
        const RwInt32 *values = static_cast<const RwInt32 *>(params);
        for (RwInt32 i = 0; i < size / 4; i++) {
            ATOMICDATA(atomic)->field_0xC[i] = values[i];
        }
        return TRUE;
    }
    return FALSE;
}

extern "C" RwInt32 *fn_80037D5C(RpAtomic *atomic) {
    if (s_atomicDataOffset > 0) {
        return ATOMICDATA(atomic)->field_0xC;
    }
    return NULL;
}

extern "C" RwBool fn_80037D28(RpAtomic *atomic, UnkAtomicRenderLink_80037D04 *link) {
    if (s_atomicDataOffset > 0) {
        ATOMICDATA(atomic)->renderLink = *link;
        return TRUE;
    }
    return FALSE;
}

extern "C" UnkAtomicRenderLink_80037D04 *fn_80037D04(RpAtomic *atomic) {
    if (s_atomicDataOffset > 0) {
        return &ATOMICDATA(atomic)->renderLink;
    }
    return NULL;
}

/* Sets the colour of material to *data. */
static RpMaterial *fn_80037CE0(RpMaterial *material, void *data) {
    material->color = *static_cast<const RwRGBA *>(data);
    return material;
}

/* The render callback that fn_80037BB0 installs: sets the colour of every material of the geometry
 * to the atomic's colour (NULL when the plugin is not registered), makes the geometry modulate the
 * material colours, then calls the render callback that the link keeps. It calls through the link
 * without a check, so the plugin must be registered: fn_80037D04 returns NULL otherwise, and
 * fn_80037BB0 installs this callback even then. */
static RpAtomic *fn_80037C4C(RpAtomic *atomic) {
    RpGeometry *geometry = atomic->geometry;
    if (geometry != NULL) {
        geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
        fn_804590E8(geometry, fn_80037CE0,
                    s_atomicDataOffset > 0 ? &ATOMICDATA(atomic)->color : NULL);
    }
    fn_80037D04(atomic)->renderCallBack(atomic);
    return atomic;
}

/* Stores *data as the atomic's colour and installs fn_80037C4C as its render callback, keeping the
 * callback it replaces in the link (or the link's callback when fn_80037C4C is already
 * installed). In that second case it reads the link without a check, which needs the plugin to be
 * registered. */
static RpAtomic *fn_80037BB0(RpAtomic *atomic, void *data) {
    const RwRGBA *color = static_cast<const RwRGBA *>(data);
    UnkAtomicRenderLink_80037D04 link;
    fn_80037DCC(atomic, color);
    if (atomic->renderCallBack == fn_80037C4C) {
        link = *fn_80037D04(atomic);
    } else {
        link.renderCallBack = atomic->renderCallBack;
    }
    link.color = color;
    fn_80037D28(atomic, &link);
    RpAtomicSetRenderCallBack(atomic, fn_80037C4C);
    return atomic;
}

extern "C" void fn_80037B84(RpClump *clump, const RwRGBA *color) {
    fn_80456C54(clump, fn_80037BB0, const_cast<RwRGBA *>(color));
}

/* Sets the delta morph animation of the atomic to data. */
static RpAtomic *fn_80037B54(RpAtomic *atomic, void *data) {
    fn_804443A0(atomic, static_cast<RpDMorphAnimation *>(data));
    return atomic;
}

/* Advances the delta morph animation of the atomic by *data. */
static RpAtomic *fn_80037B20(RpAtomic *atomic, void *data) {
    fn_80444630(atomic, *static_cast<RwReal *>(data));
    return atomic;
}

/* Sets each delta morph target weight of the atomic to *data. It does not check the weights that
 * fn_804442E4 returns, which are NULL when their allocation fails. */
static RpAtomic *fn_80037AB4(RpAtomic *atomic, void *data) {
    RpGeometry *geometry = atomic->geometry;
    if (geometry != NULL) {
        RwInt32 count = fn_80443A54(geometry);
        if (count > 0) {
            RwReal *values = fn_804442E4(atomic);
            for (RwInt32 i = 0; i < count; i++) {
                *values++ = *static_cast<RwReal *>(data);
            }
        }
    }
    return atomic;
}

extern "C" void fn_80037A80(RpClump *clump, void *resource) {
    if (clump != NULL) {
        fn_80456C54(clump, fn_80037B54, resource);
    }
}

extern "C" void fn_80037A48(RpClump *clump, float dt) {
    if (clump != NULL) {
        fn_80456C54(clump, fn_80037B20, &dt);
    }
}

/* Not matching: the original keeps value in f1 for the store and compares a rounded copy in f2
 * (USA (GUPE8P) 0x800379F0..0x80037A14), while this source rounds value into f1 and uses it for
 * both (3 words, the register only). */
extern "C" void fn_800379E8(RpClump *clump, double value) {
    RwReal weight = value;
    if (weight < 0.0f) {
        weight = 0.0f;
    } else if (weight > 1.0f) {
        weight = 1.0f;
    }
    if (clump != NULL) {
        fn_80456C54(clump, fn_80037AB4, &weight);
    }
}

UnkLock_800379E4::UnkLock_800379E4() {}

void UnkLock_800379E4::fn_800379E0() {}

void UnkLock_800379E4::fn_800379DC() {}
