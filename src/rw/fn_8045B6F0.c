/* RenderWare material lists: initialising, emptying, growing and searching a list of materials, and
 * reading one from a stream. A debug build of another GameCube game with this version of the
 * library has these functions in bamatlst.c. */
#include "rw/rpworld.h"

/* how many slots a full list grows by */
#define rpMATERIALLISTGRANULARITY 20

/* Empties a list, releasing its materials */
RpMaterialList *fn_8045B6F0(RpMaterialList *matList) {
    RpMaterial **materialArray = matList->materials;

    if (materialArray != NULL) {
        RwInt32 materialCount = matList->numMaterials;
        RwInt32 nI;

        for (nI = 0; nI < materialCount; nI++) {
            fn_8045B1F4(materialArray[nI]);
            materialArray[nI] = NULL;
        }
        RwFree(materialArray);
        matList->materials = NULL;
    }
    matList->numMaterials = 0;
    matList->space = 0;
    return matList;
}

RpMaterialList *fn_8045B788(RpMaterialList *matList) {
    matList->space = 0;
    matList->materials = NULL;
    matList->numMaterials = 0;
    return matList;
}

/* Allocates a list's slots. The compiler expanded this function in fn_8045B7AC, and with it in
 * fn_8045B924. A debug build of another GameCube game with this version of the library has it as a
 * function of its own, with this name and this parameter; it is not static there. This game has no
 * copy of it. */
static inline RpMaterial **_rpMaterialListAlloc(RwUInt32 count) {
    RpMaterial **result;
    RwUInt32 memSize;

    memSize = count * sizeof(RpMaterial *);
    result = RwMalloc(memSize, rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_EVENT | rwID_MATLIST);
    return result;
}

RpMaterial *fn_8045B79C(const RpMaterialList *matList, RwInt32 matIndex) {
    return matList->materials[matIndex];
}

/* Makes room for at least size materials. The compiler expanded this function in fn_8045B924. A
 * debug build of another GameCube game with this version of the library has it as a function of its
 * own, with this name and these parameters; it is not static there. This game has no copy of it. */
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
RwInt32 fn_8045B7AC(RpMaterialList *matList, RpMaterial *material) {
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
RwInt32 fn_8045B8EC(const RpMaterialList *matList, const RpMaterial *material) {
    RwInt32 numMats = matList->numMaterials;

    while (numMats-- > 0) {
        if (matList->materials[numMats] == material) {
            break;
        }
    }
    return numMats;
}

#ifndef SHADOW_MATCHING
//! @bug fn_8047D868 treats a short nonzero read as success and swaps the entire buffer,
//! including unread bytes. Portable builds require complete little-endian words.
static RwBool ReadMaterialWords(RwStream *stream, RwInt32 *words, RwUInt32 bytes) {
    const RwUInt32 one = 1;

    if (fn_80480D4C(stream, words, bytes) != bytes) {
        RWERRORCORE((E_RW_READ));
        return FALSE;
    }
    if (*(const unsigned char *)&one == 0) {
        fn_8047D254(words, bytes);
    }
    return TRUE;
}
#endif

/* Reads a list: each entry is a new material in the stream, or the index of an earlier one */
RpMaterialList *fn_8045B924(RwStream *stream, RpMaterialList *matList) {
    RwInt32 i;
    RwInt32 len;
    RwInt32 *matindex;
    RwUInt32 size;
    RwUInt32 version;
    RwBool status;
    RpMaterial *material;

    if (!fn_8047CF50(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
#ifdef SHADOW_MATCHING
        status = fn_8047D868(stream, &len, sizeof(RwInt32)) != NULL;
#else
        status = ReadMaterialWords(stream, &len, sizeof(len));
#endif
        if (!status) {
            return NULL;
        }
        fn_8045B788(matList);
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
            fn_8045B6F0(matList);
            return NULL;
        }

        matindex = RwMalloc(len * sizeof(RwInt32), rwMEMHINTDUR_FUNCTION | rwID_MATERIALMODULE);
#ifdef SHADOW_MATCHING
        status = fn_8047D868(stream, matindex, len * sizeof(RwInt32)) != NULL;
#else
        //! @bug The original passes a failed allocation to the stream reader.
        if (matindex == NULL) {
            fn_8045B6F0(matList);
            return NULL;
        }
        status = ReadMaterialWords(stream, matindex, len * sizeof(RwInt32));
#endif
        if (!status) {
            RwFree(matindex);
            fn_8045B6F0(matList);
            return NULL;
        }

        for (i = 0; i < len; i++) {
            if (matindex[i] < 0) {
                /* a new material */
                if (!fn_8047CF50(stream, rwID_MATERIAL, NULL, &version)) {
                    RwFree(matindex);
                    fn_8045B6F0(matList);
                    return NULL;
                }
                if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
                    material = fn_8045B348(stream);
                    if (material == NULL) {
                        RwFree(matindex);
                        fn_8045B6F0(matList);
                        return NULL;
                    }
                } else {
                    RPWORLDERROR((E_RW_BADVERSION));
                    RwFree(matindex);
                    fn_8045B6F0(matList);
                    return NULL;
                }
            } else {
#ifndef SHADOW_MATCHING
                //! @bug The original can read an unfilled slot or go past the allocated list.
                if (matindex[i] >= i) {
                    RwFree(matindex);
                    fn_8045B6F0(matList);
                    return NULL;
                }
#endif
                /* an earlier material */
                material = fn_8045B79C(matList, matindex[i]);
                material->refCount++;
            }
            fn_8045B7AC(matList, material);
            fn_8045B1F4(material);
        }
        RwFree(matindex);
        return matList;
    }
    RPWORLDERROR((E_RW_BADVERSION));
    return NULL;
}
