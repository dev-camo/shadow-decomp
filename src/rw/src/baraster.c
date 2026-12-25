/* RenderWare rasters: the raster module, creating and destroying rasters, sub rasters, locking
 * pixels and palettes, mip levels and showing a raster. */
#include "rw/rwcore.h"
#include <string.h>
#include "layout_check.h"

/* The depth of the raster context stack */
#define rwRASTERCONTEXTSTACKSIZE 10

/* The engine globals of the raster module (0x64 bytes) */
typedef struct rwRasterGlobals {
    /* 0x00 */ RwRaster *rasterStack[rwRASTERCONTEXTSTACKSIZE];
    /* 0x28 */ RwInt32 rasterSP;
    /* 0x2C */ RwRaster dummyRaster; /* the bottom of the stack */
    /* 0x60 */ RwFreeList *rasterFreeList;
} rwRasterGlobals;
CHECK_SIZEOF(rwRasterGlobals, 0x64);

#define RWRASTERGLOBAL(var)                                                                        \
    (RWPLUGINOFFSET(rwRasterGlobals, RwEngineInstance, rasterModule.globalsOffset)->var)

/* The raster plugin registry */
static RwPluginRegistry rasterTKList = {sizeof(RwRaster), sizeof(RwRaster), 0, 0, NULL, NULL};

static RwFreeList _rwRasterFreeList;

static RwInt32 _rwRasterFreeListBlockSize = 128;    /* rasters per free list block */
static RwInt32 _rwRasterFreeListPreallocBlocks = 1; /* free list blocks to preallocate */

static RwModuleInfo rasterModule;

RwRaster *RwRasterGetOffset(RwRaster *raster, RwInt16 *xOffset, RwInt16 *yOffset) {
    *xOffset = raster->nOffsetX;
    *yOffset = raster->nOffsetY;
    return raster;
}

RwRaster *RwRasterUnlock(RwRaster *raster) {
    RwEngineInstance->stdFunc[rwSTANDARDRASTERUNLOCK](NULL, raster, 0);
    return raster;
}

RwRaster *RwRasterUnlockPalette(RwRaster *raster) {
    RwStandardFunc RasterUnlockPaletteFunc =
        RwEngineInstance->stdFunc[rwSTANDARDRASTERUNLOCKPALETTE];

    RasterUnlockPaletteFunc(NULL, raster, 0);
    raster->privateFlags &= ~rwRASTERPALETTELOCKED;
    return raster;
}

RwBool RwRasterDestroy(RwRaster *raster) {
    _rwPluginRegistryDeInitObject(&rasterTKList, raster);
    RwEngineInstance->stdFunc[rwSTANDARDRASTERDESTROY](NULL, raster, 0);
    RwFreeListFree(RWRASTERGLOBAL(rasterFreeList), raster);
    return TRUE;
}

RwInt32 RwRasterRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                               RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPlugin(&rasterTKList, size, pluginID, constructCB, destructCB, copyCB);

    return plug;
}

RwUInt8 *RwRasterLockPalette(RwRaster *raster, RwInt32 lockMode) {
    RwUInt8 *palettePtr;

    /* (sic) for a normal or texture raster, the device function _rwDlRasterLockPalette returns TRUE
     * without setting palettePtr when the raster is not its own parent or its palette is already
     * locked, so this returns an unset pointer; other raster types take the failure path. Matching
     * workaround: setting it adds a store, so only portable builds start from NULL. See
     * cflags_game_guarded. */
#ifndef SHADOW_MATCHING
    palettePtr = NULL;
#endif
    if (RwEngineInstance->stdFunc[rwSTANDARDRASTERLOCKPALETTE](&palettePtr, raster, lockMode)) {
        /* cppcheck-suppress uninitvar ; palettePtr can be unset, see above */
        return palettePtr;
    }
    return NULL;
}

/* The number of mip levels: 1 unless the raster is mipmapped, -1 on failure */
RwInt32 RwRasterGetNumLevels(RwRaster *raster) {
    RwStandardFunc GetMipLevelsFunc;
    RwInt32 numMipLevels;

    if (!((raster->cFormat << 8) & rwRASTERFORMATMIPMAP)) {
        return 1;
    }
    GetMipLevelsFunc = RwEngineInstance->stdFunc[rwSTANDARDRASTERGETMIPLEVELS];
    if (GetMipLevelsFunc(&numMipLevels, raster, 0)) {
        /* cppcheck-suppress uninitvar ; _rwDlRasterGetNumMipLevels always sets numMipLevels */
        return numMipLevels;
    }
    return -1;
}

/* Shows a raster on the device; frames are started first */
RwRaster *RwRasterShowRaster(RwRaster *raster, void *dev, RwUInt32 flags) {
    RwStandardFunc RasterShowRasterFunc = RwEngineInstance->stdFunc[rwSTANDARDRASTERSHOWRASTER];

    _rwResourcesPurge();
    if (RasterShowRasterFunc(raster, dev, flags)) {
        return raster;
    }
    return NULL;
}

/* Makes a raster created without pixels a view of a rectangle of another raster */
RwRaster *RwRasterSubRaster(RwRaster *subRaster, RwRaster *raster, RwRect *rect) {
    if (!(subRaster->cFlags & rwRASTERDONTALLOCATE)) {
        return NULL;
    }
    subRaster->width = rect->w;
    subRaster->height = rect->h;
    subRaster->nOffsetX = raster->nOffsetX + (RwInt16)rect->x;
    subRaster->nOffsetY = raster->nOffsetY + (RwInt16)rect->y;
    if (RwEngineInstance->stdFunc[rwSTANDARDRASTERSUBRASTER](subRaster, raster, 0)) {
        subRaster->parent = raster->parent;
        return subRaster;
    }
    return NULL;
}

RwRaster *RwRasterCreate(RwInt32 width, RwInt32 height, RwInt32 depth, RwInt32 flags) {
    RwRaster *raster;

    raster = (RwRaster *)RwFreeListAlloc(RWRASTERGLOBAL(rasterFreeList),
                                         rwMEMHINTDUR_EVENT | rwID_RASTERMODULE);
    if (raster != NULL) {
        const RwStandardFunc RasterCreateFunc = RwEngineInstance->stdFunc[rwSTANDARDRASTERCREATE];

        raster->privateFlags = 0;
        raster->cFlags = 0;
        raster->width = width;
        raster->height = height;
        raster->nOffsetX = 0;
        raster->nOffsetY = 0;
        raster->depth = depth;
        raster->parent = raster;
        raster->cpPixels = NULL;
        raster->palette = NULL;
        if (!RasterCreateFunc(NULL, raster, flags)) {
            RwFreeListFree(RWRASTERGLOBAL(rasterFreeList), raster);
            return NULL;
        }
        _rwPluginRegistryInitObject(&rasterTKList, raster);
        return raster;
    }
    return NULL;
}

/* Locks a mip level's pixels: the level is passed above the lock mode */
RwUInt8 *RwRasterLock(RwRaster *raster, RwUInt8 level, RwInt32 lockMode) {
    RwUInt8 *pixelPtr;

    if (RwEngineInstance->stdFunc[rwSTANDARDRASTERLOCK](&pixelPtr, raster,
                                                        lockMode + (level << 8))) {
        /* cppcheck-suppress uninitvar ; _rwDlRasterLock sets pixelPtr before it returns TRUE */
        return pixelPtr;
    }
    return NULL;
}

void *_rwRasterClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (RWRASTERGLOBAL(rasterFreeList) != NULL) {
        RwFreeListDestroy(RWRASTERGLOBAL(rasterFreeList));
        RWRASTERGLOBAL(rasterFreeList) = NULL;
    }
    rasterModule.numInstances--;
    return instance;
}

/* Opens the raster module: the raster context stack holds a dummy raster without pixels, and the
 * free list of rasters with their plugins' data */
void *_rwRasterOpen(void *instance, RwInt32 offset, RwInt32 size) {
    rasterModule.globalsOffset = offset;
    memset(&RWRASTERGLOBAL(dummyRaster), 0, sizeof(RwRaster));
    RWRASTERGLOBAL(dummyRaster).width = 0;
    RWRASTERGLOBAL(dummyRaster).height = 0;
    RWRASTERGLOBAL(dummyRaster).depth = 0;
    RWRASTERGLOBAL(dummyRaster).cFlags = rwRASTERDONTALLOCATE;
    RWRASTERGLOBAL(dummyRaster).cpPixels = NULL;
    RWRASTERGLOBAL(dummyRaster).palette = NULL;
    RWRASTERGLOBAL(dummyRaster).cType = rwRASTERTYPENORMAL;
    RWRASTERGLOBAL(rasterSP) = 0;
    RWRASTERGLOBAL(rasterStack)[0] = &RWRASTERGLOBAL(dummyRaster);

    RWRASTERGLOBAL(rasterFreeList) = RwFreeListCreateAndPreallocateSpace(
        rasterTKList.sizeOfStruct, _rwRasterFreeListBlockSize, 4, _rwRasterFreeListPreallocBlocks,
        &_rwRasterFreeList, rwMEMHINTDUR_GLOBAL | rwID_RASTERMODULE);
    if (RWRASTERGLOBAL(rasterFreeList) == NULL) {
        return NULL;
    }
    rasterModule.numInstances++;
    return instance;
}
