/* RenderWare material lists: initialising, emptying, growing and searching a list of materials, and
 * reading one from a stream. */
#include "rw/rpworld.h"

/* how many slots a full list grows by */
#define rpMATERIALLISTGRANULARITY 20

/* Empties a list, releasing its materials */
RpMaterialList *_rpMaterialListDeinitialize(RpMaterialList *matList) {
    RpMaterial **materialArray = matList->materials;

    if (materialArray != NULL) {
        RwInt32 materialCount = matList->numMaterials;
        RwInt32 nI;

        for (nI = 0; nI < materialCount; nI++) {
            RpMaterialDestroy(materialArray[nI]);
            materialArray[nI] = NULL;
        }
        RwFree(materialArray);
        matList->materials = NULL;
    }
    matList->numMaterials = 0;
    matList->space = 0;
    return matList;
}

RpMaterialList *_rpMaterialListInitialize(RpMaterialList *matList) {
    matList->space = 0;
    matList->materials = NULL;
    matList->numMaterials = 0;
    return matList;
}

/* Allocates a list's slots. The compiler expanded this function in _rpMaterialListAppendMaterial,
 * and with it in _rpMaterialListStreamRead. A debug build of another GameCube game with this
 * version of the library has it as a function of its own, with this name and this parameter; it is
 * not static there. This game has no copy of it. */
static inline RpMaterial **_rpMaterialListAlloc(RwUInt32 count) {
    RpMaterial **result;
    RwUInt32 memSize;

    memSize = count * sizeof(RpMaterial *);
    result = RwMalloc(memSize, rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_EVENT | rwID_MATLIST);
    return result;
}

RpMaterial *_rpMaterialListGetMaterial(const RpMaterialList *matList, RwInt32 matIndex) {
    return matList->materials[matIndex];
}

/* Makes room for at least size materials. The compiler expanded this function in
 * _rpMaterialListStreamRead. A debug build of another GameCube game with this version of the
 * library has it as a function of its own, with this name and these parameters; it is not static
 * there. This game has no copy of it. */
static inline RpMaterialList *_rpMaterialListSetSize(RpMaterialList *matList, RwInt32 size) {
    if (matList->space < size) {
        RpMaterial **materials;
        size_t memSize = size * sizeof(RpMaterial *);

        if (matList->materials != NULL) {
            materials = RwRealloc(matList->materials, memSize,
                                  rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_EVENT | rwID_MATLIST);
        } else {
            materials =
                RwMalloc(memSize, rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_EVENT | rwID_MATLIST);
        }
        if (materials == NULL) {
            RPWORLDERROR((E_RW_NOMEM, memSize));
            return NULL;
        }
        matList->materials = materials;
        matList->space = size;
    }
    return matList;
}

/* Appends a material, taking a reference to it: its index, or -1 */
RwInt32 _rpMaterialListAppendMaterial(RpMaterialList *matList, RpMaterial *material) {
    if (matList->space > matList->numMaterials) {
        matList->materials[matList->numMaterials] = material;
        material->refCount++;
        matList->numMaterials++;
        return matList->numMaterials - 1;
    } else {
        RpMaterial **materials;
        RwUInt32 count = matList->space + rpMATERIALLISTGRANULARITY;
        size_t memSize = count * sizeof(RpMaterial *);

        if (matList->materials != NULL) {
            materials = RwRealloc(matList->materials, memSize,
                                  rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_EVENT | rwID_MATLIST);
        } else {
            materials = _rpMaterialListAlloc(count);
        }
        if (materials == NULL) {
            RPWORLDERROR((E_RW_NOMEM, memSize));
            return -1;
        }
        matList->materials = materials;
        matList->space += rpMATERIALLISTGRANULARITY;
        materials[matList->numMaterials] = material;
        material->refCount++;
        matList->numMaterials++;
        return matList->numMaterials - 1;
    }
}

/* The index of a material in a list, or -1 */
RwInt32 _rpMaterialListFindMaterialIndex(const RpMaterialList *matList,
                                         const RpMaterial *material) {
    RwInt32 numMats = matList->numMaterials;

    while (numMats-- > 0) {
        if (matList->materials[numMats] == material) {
            break;
        }
    }
    return numMats;
}

#ifndef SHADOW_MATCHING
//! @bug RwStreamReadInt32 treats a short nonzero read as success and swaps the entire buffer,
//! including unread bytes. Portable builds require complete little-endian words.
static RwBool ReadMaterialWords(RwStream *stream, RwInt32 *words, RwUInt32 bytes) {
    const RwUInt32 one = 1;

    if (RwStreamRead(stream, words, bytes) != bytes) {
        RWERRORCORE((E_RW_READ));
        return FALSE;
    }
    if (*(const unsigned char *)&one == 0) {
        RwMemNative32(words, bytes);
    }
    return TRUE;
}
#endif

/* Reads a list: each entry is a new material in the stream, or the index of an earlier one */
RpMaterialList *_rpMaterialListStreamRead(RwStream *stream, RpMaterialList *matList) {
    RwInt32 i;
    RwInt32 len;
    RwInt32 *matindex;
    RwUInt32 size;
    RwUInt32 version;
    RwBool status;
    RpMaterial *material;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
#ifdef SHADOW_MATCHING
        status = RwStreamReadInt32(stream, &len, sizeof(RwInt32)) != NULL;
#else
        status = ReadMaterialWords(stream, &len, sizeof(len));
#endif
        if (!status) {
            return NULL;
        }
        _rpMaterialListInitialize(matList);
        if (len == 0) {
            return matList;
        }
#ifndef SHADOW_MATCHING
        //! @bug The original trusts the signed count. Both allocations take 32-bit byte counts.
        if (len < 0 || (RwUInt32)len > 0xFFFFFFFFu / sizeof(RpMaterial *)) {
            return NULL;
        }
#endif
        if (_rpMaterialListSetSize(matList, len) == NULL) {
            _rpMaterialListDeinitialize(matList);
            return NULL;
        }

        matindex = RwMalloc(len * sizeof(RwInt32), rwMEMHINTDUR_FUNCTION | rwID_MATERIALMODULE);
#ifdef SHADOW_MATCHING
        status = RwStreamReadInt32(stream, matindex, len * sizeof(RwInt32)) != NULL;
#else
        //! @bug The original passes a failed allocation to the stream reader.
        if (matindex == NULL) {
            _rpMaterialListDeinitialize(matList);
            return NULL;
        }
        status = ReadMaterialWords(stream, matindex, len * sizeof(RwInt32));
#endif
        if (!status) {
            RwFree(matindex);
            _rpMaterialListDeinitialize(matList);
            return NULL;
        }

        for (i = 0; i < len; i++) {
            if (matindex[i] < 0) {
                /* a new material */
                if (!RwStreamFindChunk(stream, rwID_MATERIAL, NULL, &version)) {
                    RwFree(matindex);
                    _rpMaterialListDeinitialize(matList);
                    return NULL;
                }
                if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
                    material = RpMaterialStreamRead(stream);
                    if (material == NULL) {
                        RwFree(matindex);
                        _rpMaterialListDeinitialize(matList);
                        return NULL;
                    }
                } else {
                    RPWORLDERROR((E_RW_BADVERSION));
                    RwFree(matindex);
                    _rpMaterialListDeinitialize(matList);
                    return NULL;
                }
            } else {
#ifndef SHADOW_MATCHING
                //! @bug The original can read an unfilled slot or go past the allocated list.
                if (matindex[i] >= i) {
                    RwFree(matindex);
                    _rpMaterialListDeinitialize(matList);
                    return NULL;
                }
#endif
                /* an earlier material */
                material = _rpMaterialListGetMaterial(matList, matindex[i]);
                material->refCount++;
            }
            _rpMaterialListAppendMaterial(matList, material);
            RpMaterialDestroy(material);
        }
        RwFree(matindex);
        return matList;
    }
    RPWORLDERROR((E_RW_BADVERSION));
    return NULL;
}
