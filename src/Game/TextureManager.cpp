/* TextureManager (USA (GUPE8P) 0x80039528..0x800396D0; file name inferred from the class): the
 * functions that load a texture dictionary from a file and set the filter mode of the textures of a
 * dictionary. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/TextureManager.h"
#include "Game/FileManager.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstddef>

/* The filter mode that ChangeTextureFilterMode stores for its callback. */
static RwTextureFilterMode s_filterMode;

static RwTexture *CallbackChangeTextureFilterMode(RwTexture *texture, void *data);

RwTexDictionary *TextureManager::LoadTexDictionaryMemory(RwStream *stream) {
    RwTexDictionary *dictionary = NULL;
    if (stream != NULL && RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL)) {
        dictionary = RwTexDictionaryStreamRead(stream);
        //! @bug A chunk whose read fails gives RasterCacheAddTexDictionary a null dictionary,
        //! which it passes to RwTexDictionaryForAllTextures without a check.
        RasterCacheAddTexDictionary(dictionary);
    }
    return dictionary;
}

RwTexDictionary *TextureManager::LoadTexDictionaryFile(const char *name) {
    RwTexDictionary *dictionary = NULL;
    RwStream *stream = FileManager::Instance()->OpenStream(name);
    if (stream != NULL) {
        dictionary = LoadTexDictionaryMemory(stream);
        RwStreamClose(stream, NULL);
    }
    return dictionary;
}

void TextureManager::ChangeTextureFilterMode(RwTexDictionary *dictionary,
                                             RwTextureFilterMode filterMode) {
    s_filterMode = filterMode;
    RwTexDictionaryForAllTextures(dictionary, CallbackChangeTextureFilterMode, NULL);
}

/* Gives a texture whose raster has mip levels the filter mode s_filterMode and, for a palettized
 * raster or for a mipmapped one with rwFILTERLINEARMIPLINEAR, sets its LOD values again with edge
 * LOD on. In the second case the maximum anisotropy becomes GX_ANISO_4: RwGameCubeTextureSetLOD
 * passes its last argument, 2, to GXInitTexObjLOD unchanged. A texture without mip levels gets
 * rwFILTERLINEAR for rwFILTERLINEARMIPLINEAR and rwFILTERNEAREST otherwise. */
static RwTexture *CallbackChangeTextureFilterMode(RwTexture *texture, void *data) {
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
