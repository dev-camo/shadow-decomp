/* RenderWare meshes: the mesh module's globals, mesh headers, building meshes from triangles, and
 * reading and writing meshes in a stream. */
#include "rw/rpworld.h"
#include "layout_check.h"

/* how many indices are converted through the stack buffer at a time */
#define rpMESHINDEXBUFFERSIZE 256

/* Whether a geometry's or world's meshes are instanced in the platform's format, without stored
 * indices */
#define rpMESHNATIVE(type, object)                                                                 \
    (((type) == rpGEOMETRY && (((const RpGeometry *)(object))->flags & rpGEOMETRYNATIVE)) ||       \
     ((type) == rpWORLD && (((const RpWorld *)(object))->flags & rpWORLDNATIVE)))

/* Whether a geometry's or world's meshes store their indices */
#define rpMESHINDEXED(type, object)                                                                \
    (((type) == rpGEOMETRY && !(((const RpGeometry *)(object))->flags & rpGEOMETRYNATIVE)) ||      \
     ((type) == rpWORLD && !(((const RpWorld *)(object))->flags & rpWORLDNATIVE)))

/* The stream header of a mesh header (0xC bytes) */
typedef struct binMeshHeader {
    /* 0x0 */ RwUInt32 flags;
    /* 0x4 */ RwUInt32 numMeshes;
    /* 0x8 */ RwUInt32 totalIndicesInMesh;
} binMeshHeader;
CHECK_SIZEOF(binMeshHeader, 0xC);

/* The stream header of a mesh (8 bytes) */
typedef struct binMesh {
    /* 0x0 */ RwUInt32 numIndices;
    /* 0x4 */ RwInt32 matIndex;
} binMesh;
CHECK_SIZEOF(binMesh, 0x8);

typedef struct RpMeshStatic {
    RwFreeList *BuildMeshFreeList; /* the free list of build meshes */
} RpMeshStatic;

static RpMeshStatic MeshStatic = {NULL};

RwModuleInfo meshModule;

/* Destroys the build mesh free list */
static void MeshFreeListsDestroy(void) {
    if (MeshStatic.BuildMeshFreeList != NULL) {
        RwFreeListDestroy(MeshStatic.BuildMeshFreeList);
        MeshStatic.BuildMeshFreeList = NULL;
    }
}

/* Creates the free list of build meshes; returns whether it could */
static RwBool MeshFreeListsCreate(void) {
    RwBool result;

    MeshStatic.BuildMeshFreeList =
        RwFreeListCreate(sizeof(RpBuildMesh), 50, 4, rwMEMHINTDUR_GLOBAL | rwID_MESHMODULE);
    result = MeshStatic.BuildMeshFreeList != NULL;
    return result;
}

/* Allocates a mesh header of size bytes, with its meshes */
RpMeshHeader *_rpMeshHeaderCreate(RwUInt32 size) {
    RpMeshHeader *meshHeader = RwMalloc(size, rwMEMHINTDUR_EVENT | rwID_MESHMODULE);

    return meshHeader;
}

/* engine plugin destructor: the last instance destroys the build mesh free list */
void *_rpMeshClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (--meshModule.numInstances == 0) {
        MeshFreeListsDestroy();
    }
    return instance;
}

/* engine plugin constructor: the build mesh free list, the serial numbers and the primitive type
 * tables */
void *_rpMeshOpen(void *instance, RwInt32 offset, RwInt32 size) {
    meshModule.globalsOffset = offset;
    if (meshModule.numInstances == 0) {
        if (!MeshFreeListsCreate()) {
            MeshFreeListsDestroy();
            return NULL;
        }
    }
    RPMESHGLOBAL(nextSerialNum) = 1;
    meshModule.numInstances++;

    RPMESHGLOBAL(meshFlagsToPrimType)[0] = rwPRIMTYPETRILIST;
    RPMESHGLOBAL(meshFlagsToPrimType)[rpMESHHEADERTRISTRIP] = rwPRIMTYPETRISTRIP;
    RPMESHGLOBAL(meshFlagsToPrimType)[rpMESHHEADERTRIFAN] = rwPRIMTYPETRIFAN;
    RPMESHGLOBAL(meshFlagsToPrimType)[rpMESHHEADERLINELIST] = rwPRIMTYPELINELIST;
    RPMESHGLOBAL(meshFlagsToPrimType)[rpMESHHEADERPOLYLINE] = rwPRIMTYPEPOLYLINE;
    RPMESHGLOBAL(meshFlagsToPrimType)[rpMESHHEADERPOINTLIST] = rwPRIMTYPEPOINTLIST;

    RPMESHGLOBAL(primTypeToMeshFlags)[rwPRIMTYPELINELIST] = rpMESHHEADERLINELIST;
    RPMESHGLOBAL(primTypeToMeshFlags)[rwPRIMTYPEPOLYLINE] = rpMESHHEADERPOLYLINE;
    RPMESHGLOBAL(primTypeToMeshFlags)[rwPRIMTYPETRILIST] = 0;
    RPMESHGLOBAL(primTypeToMeshFlags)[rwPRIMTYPETRISTRIP] = rpMESHHEADERTRISTRIP;
    RPMESHGLOBAL(primTypeToMeshFlags)[rwPRIMTYPETRIFAN] = rpMESHHEADERTRIFAN;
    RPMESHGLOBAL(primTypeToMeshFlags)[rwPRIMTYPEPOINTLIST] = rpMESHHEADERPOINTLIST;
    return instance;
}

/* Creates a build mesh with room for bufferSize triangles */
RpBuildMesh *_rpBuildMeshCreate(RwUInt32 bufferSize) {
    RpBuildMesh *mesh =
        RwFreeListAlloc(MeshStatic.BuildMeshFreeList, rwMEMHINTDUR_EVENT | rwID_MESHMODULE);

    if (mesh != NULL) {
        mesh->numTriangles = 0;
        if (bufferSize != 0) {
            RwUInt32 size = bufferSize * sizeof(RpBuildMeshTriangle);

            mesh->meshTriangles =
                RwMalloc(size, rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
            if (mesh->meshTriangles == NULL) {
                RwFreeListFree(MeshStatic.BuildMeshFreeList, mesh);
                RPWORLDERROR((E_RW_NOMEM, size));
                return NULL;
            }
            mesh->triangleBufferSize = bufferSize;
        } else {
            mesh->meshTriangles = NULL;
            mesh->triangleBufferSize = 0;
        }
        return mesh;
    }
    RPWORLDERROR((E_RW_NOMEM, sizeof(RpBuildMesh)));
    return NULL;
}

RwBool _rpBuildMeshDestroy(RpBuildMesh *mesh) {
    if (mesh->meshTriangles != NULL) {
        RwFree(mesh->meshTriangles);
        mesh->meshTriangles = NULL;
    }
    RwFreeListFree(MeshStatic.BuildMeshFreeList, mesh);
    return TRUE;
}

/* Destroys a mesh header; the shared empty header, all zero, is not freed */
RwBool _rpMeshDestroy(RpMeshHeader *mesh) {
    if (mesh->flags != 0 || mesh->numMeshes != 0 || mesh->serialNum != 0 ||
        mesh->totalIndicesInMesh != 0 || mesh->firstMeshOffset != 0) {
        RwFree(mesh);
    }
    return TRUE;
}

/* Adds a triangle, growing the triangle buffer by one when it is full */
RpBuildMesh *_rpBuildMeshAddTriangle(RpBuildMesh *mesh, RpMaterial *material, RwInt32 vert1,
                                     RwInt32 vert2, RwInt32 vert3, RwUInt16 matIndex,
                                     RwUInt16 textureIndex, RwUInt16 rasterIndex,
                                     RwUInt16 pipelineIndex) {
    if (mesh->numTriangles >= mesh->triangleBufferSize) {
        RpBuildMeshTriangle *newMeshTriangles;
        RwUInt32 size = (mesh->numTriangles + 1) * sizeof(RpBuildMeshTriangle);

        if (mesh->numTriangles != 0) {
            newMeshTriangles =
                RwRealloc(mesh->meshTriangles, size,
                          rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
        } else {
            newMeshTriangles =
                RwMalloc(size, rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
        }
        if (newMeshTriangles == NULL) {
            RPWORLDERROR((E_RW_NOMEM, size));
            return NULL;
        }
        mesh->meshTriangles = newMeshTriangles;
        mesh->triangleBufferSize = mesh->numTriangles + 1;
    }
    mesh->meshTriangles[mesh->numTriangles].material = material;
    mesh->meshTriangles[mesh->numTriangles].vertIndex[0] = vert1;
    mesh->meshTriangles[mesh->numTriangles].vertIndex[1] = vert2;
    mesh->meshTriangles[mesh->numTriangles].vertIndex[2] = vert3;
    mesh->meshTriangles[mesh->numTriangles].matIndex = matIndex;
    mesh->meshTriangles[mesh->numTriangles].textureIndex = textureIndex;
    mesh->meshTriangles[mesh->numTriangles].rasterIndex = rasterIndex;
    mesh->meshTriangles[mesh->numTriangles].pipelineIndex = pipelineIndex;
    mesh->numTriangles++;
    return mesh;
}

/* Calls back for each mesh of a header until the callback returns NULL */
RpMeshHeader *_rpMeshHeaderForAllMeshes(RpMeshHeader *meshHeader, RpMeshCallBack fpCallBack,
                                        void *pData) {
    RwInt32 numMeshes = meshHeader->numMeshes;
    RpMesh *mesh = (RpMesh *)((RwUInt8 *)(meshHeader + 1) + meshHeader->firstMeshOffset);

    while (numMeshes--) {
        if (fpCallBack(mesh, meshHeader, pData) == NULL) {
            return meshHeader;
        }
        mesh++;
    }
    return meshHeader;
}

/* Writes a mesh header and its meshes; the indices only when they are not instanced */
RwStream *_rpMeshWrite(const RpMeshHeader *meshHeader, const void *object, RwStream *stream,
                       const RpMaterialList *matList) {
    binMeshHeader bmh;
    RwUInt32 numMeshes;
    const RpMesh *mesh;

    bmh.flags = meshHeader->flags;
    bmh.numMeshes = meshHeader->numMeshes;
    bmh.totalIndicesInMesh = meshHeader->totalIndicesInMesh;
    if (RwStreamWriteInt32(stream, (RwInt32 *)&bmh, sizeof(bmh)) == NULL) {
        return NULL;
    }

    numMeshes = meshHeader->numMeshes;
    mesh = (const RpMesh *)(meshHeader + 1);
    while (numMeshes--) {
        binMesh bm;

        bm.numIndices = mesh->numIndices;
        bm.matIndex = _rpMaterialListFindMaterialIndex(matList, mesh->material);
        if (bm.matIndex < 0) {
            bm.matIndex = 0;
        }
        if (RwStreamWriteInt32(stream, (RwInt32 *)&bm, sizeof(bm)) == NULL) {
            return NULL;
        }

        if (rpMESHINDEXED(((const RwObject *)object)->type, object)) {
            RwUInt32 numIndices = mesh->numIndices;
            const RxVertexIndex *meshIndices = mesh->indices;

            while (numIndices != 0) {
                RwUInt32 IndexBuffer[rpMESHINDEXBUFFERSIZE];
                RwUInt32 writeIndices =
                    (numIndices < rpMESHINDEXBUFFERSIZE) ? numIndices : rpMESHINDEXBUFFERSIZE;
                RwUInt32 i;

                for (i = 0; i < writeIndices; i++) {
                    IndexBuffer[i] = *meshIndices++;
                }
                if (RwStreamWriteInt32(stream, (RwInt32 *)IndexBuffer,
                                       writeIndices * sizeof(RwUInt32)) == NULL) {
                    return NULL;
                }
                numIndices -= writeIndices;
            }
        }
        mesh++;
    }
    return stream;
}

/* Reads a mesh header and its meshes, which follow it, with their indices after them */
RpMeshHeader *_rpMeshRead(RwStream *stream, const void *object, const RpMaterialList *matList) {
    binMeshHeader bmh;
    RpMeshHeader *meshHeader;
    RwUInt32 size;

    if (RwStreamReadInt32(stream, (RwInt32 *)&bmh, sizeof(bmh)) == NULL) {
        return NULL;
    }

    /* 16 bytes for each mesh, 4 more than an RpMesh */
    size = sizeof(RpMeshHeader) + bmh.numMeshes * 16;
    if (rpMESHINDEXED(((const RwObject *)object)->type, object)) {
        size += bmh.totalIndicesInMesh * sizeof(RxVertexIndex);
    }
    meshHeader = _rpMeshHeaderCreate(size);
    if (meshHeader != NULL) {
        RpMesh *mesh = (RpMesh *)(meshHeader + 1);
        RxVertexIndex *meshIndices = (RxVertexIndex *)(mesh + bmh.numMeshes);
        RwUInt32 numMeshes;

        meshHeader->flags = bmh.flags;
        meshHeader->numMeshes = bmh.numMeshes;
        meshHeader->serialNum = RPMESHGLOBAL(nextSerialNum);
        meshHeader->totalIndicesInMesh = bmh.totalIndicesInMesh;
        meshHeader->firstMeshOffset = 0;
        RPMESHGLOBAL(nextSerialNum)++;

        numMeshes = meshHeader->numMeshes;
        while (numMeshes--) {
            binMesh bm;

            if (RwStreamReadInt32(stream, (RwInt32 *)&bm, sizeof(bm)) == NULL) {
                return NULL;
            }
            mesh->numIndices = bm.numIndices;
            mesh->material = _rpMaterialListGetMaterial(matList, bm.matIndex);
            mesh->indices = meshIndices;

            if (rpMESHINDEXED(((const RwObject *)object)->type, object)) {
                RwUInt32 remainingIndices = mesh->numIndices;

                while (remainingIndices != 0) {
                    RwUInt32 IndexBuffer[rpMESHINDEXBUFFERSIZE];
                    RwInt32 *source = (RwInt32 *)IndexBuffer;
                    RwUInt32 readIndices = (remainingIndices < rpMESHINDEXBUFFERSIZE)
                                               ? remainingIndices
                                               : rpMESHINDEXBUFFERSIZE;
                    if (RwStreamReadInt32(stream, source, readIndices * sizeof(RwUInt32)) == NULL) {
                        return NULL;
                    }
                    remainingIndices -= readIndices;
                    while (readIndices--) {
                        *meshIndices++ = *source++;
                    }
                }
            }
            mesh++;
        }
    }
    return meshHeader;
}

/* The stream size of a mesh header and its meshes */
RwInt32 _rpMeshSize(const RpMeshHeader *meshHeader, const void *object) {
    RwUInt32 size;

    if (rpMESHNATIVE(((const RwObject *)object)->type, object)) {
        size = sizeof(binMeshHeader) + meshHeader->numMeshes * sizeof(binMesh);
    } else {
        size = sizeof(binMeshHeader) + meshHeader->numMeshes * sizeof(binMesh) +
               meshHeader->totalIndicesInMesh * sizeof(RwUInt32);
    }
    return size;
}

/* The next mesh serial number */
RwInt16 _rpMeshGetNextSerialNumber(void) {
    RwInt16 serialNum = RPMESHGLOBAL(nextSerialNum);

    RPMESHGLOBAL(nextSerialNum)++;
    return serialNum;
}
