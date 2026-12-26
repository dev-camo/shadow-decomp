/* The functions of the texture manager UnkObject_80014534 that load a texture dictionary from a
 * file and set the filter mode of the textures of a dictionary (USA (GUPE8P)
 * 0x80039528..0x800396D0; original file name unknown). Neither reads the manager. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/UnkObject_80014534.h"
#include "Game/FileManager.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstddef>

/* The filter mode that fn_80039618 stores for fn_80039528. */
static RwInt32 s_filterMode;

static RwTexture *fn_80039528(RwTexture *texture, void *data);

/* Reads the texture dictionary that stream holds and adds its textures to the cache
 * (RasterCacheAddTexDictionary); NULL when stream is NULL or has no texture dictionary chunk
 * (name inferred).
 * Matching workaround: an inferred inline function. After its own test of the stream, fn_80039650
 * sets its result to NULL and tests the stream again (USA (GUPE8P) 0x8003967C..0x80039680), as an
 * expanded function that checks its argument does. Revisit if an out-of-line copy is found. */
static inline RwTexDictionary *ReadTexDictionary(RwStream *stream) {
    RwTexDictionary *dictionary = NULL;
    if (stream != NULL && RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL)) {
        dictionary = RwTexDictionaryStreamRead(stream);
        //! @bug A chunk whose read fails gives RasterCacheAddTexDictionary a null dictionary,
        //! which it passes to RwTexDictionaryForAllTextures without a check.
        RasterCacheAddTexDictionary(dictionary);
    }
    return dictionary;
}

extern "C" RwTexDictionary *fn_80039650(UnkObject_80014534 *manager, const char *name) {
    RwTexDictionary *dictionary = NULL;
    RwStream *stream = FileManager::Instance()->OpenStream(name);
    if (stream != NULL) {
        dictionary = ReadTexDictionary(stream);
        RwStreamClose(stream, NULL);
    }
    return dictionary;
}

extern "C" void fn_80039618(UnkObject_80014534 *manager, RwTexDictionary *dictionary,
                            int filterMode) {
    s_filterMode = filterMode;
    RwTexDictionaryForAllTextures(dictionary, fn_80039528, NULL);
}

/* Gives a texture whose raster has mip levels the filter mode s_filterMode and, for a palettized
 * raster or for a mipmapped one with rwFILTERLINEARMIPLINEAR, sets its LOD values again with edge
 * LOD on. In the second case the maximum anisotropy becomes GX_ANISO_4: RwGameCubeTextureSetLOD
 * passes its last argument, 2, to GXInitTexObjLOD unchanged. A texture without mip levels gets
 * rwFILTERLINEAR for rwFILTERLINEARMIPLINEAR and rwFILTERNEAREST otherwise. */
static RwTexture *fn_80039528(RwTexture *texture, void *data) {
    RwReal lodBias;
    RwBool biasClamp;
    RwBool edgeLOD;
    RwInt32 maxAniso;
    fn_8049A6E4(texture, &lodBias, &biasClamp, &edgeLOD, &maxAniso);
    RwRaster *raster = texture->raster;
    if (RwRasterGetNumLevels(raster) > 1) {
        RwTextureSetFilterMode(texture, s_filterMode);
        RwInt32 format = RwRasterGetFormat(raster);
        if (format & rwRASTERFORMATPALMASK) {
            RwGameCubeTextureSetLOD(texture, lodBias, biasClamp, TRUE, 0);
        } else if ((format & (rwRASTERFORMATMIPMAP | rwRASTERFORMATAUTOMIPMAP)) &&
                   s_filterMode == rwFILTERLINEARMIPLINEAR) {
            RwGameCubeTextureSetLOD(texture, lodBias, biasClamp, TRUE, 2);
        }
    } else if (s_filterMode == rwFILTERLINEARMIPLINEAR) {
        RwTextureSetFilterMode(texture, rwFILTERLINEAR);
    } else {
        RwTextureSetFilterMode(texture, rwFILTERNEAREST);
    }
    return texture;
}
