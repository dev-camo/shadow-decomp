/* RenderWare geometries: the geometry module, creating geometries with their morph targets and
 * arrays in one allocation, adding morph targets, materials of triangles, locking and unlocking
 * (rebuilding the mesh), destroying, and reading a geometry from a stream. */
#include "rw/rpworld.h"
#include <string.h>
#include "layout_check.h"

/* errors */
#define E_RP_GEOMETRYTOOMANYVERTICES 0x6 /* inferred */

/* the most vertices a geometry can have (16-bit indices) */
#define rpGEOMETRYMAXVERTICES 0x10000

/* The stream header of a geometry (0x10 bytes) */
typedef struct RpGeometryChunkInfo {
    /* 0x0 */ RwInt32 format;
    /* 0x4 */ RwInt32 numTriangles;
    /* 0x8 */ RwInt32 numVertices;
    /* 0xC */ RwInt32 numMorphTargets;
} RpGeometryChunkInfo;
CHECK_SIZEOF(RpGeometryChunkInfo, 0x10);

/* The stream header of a morph target (0x18 bytes) */
typedef struct _rpMorphTarget {
    /* 0x00 */ RwSphere boundingSphere;
    /* 0x10 */ RwBool pointsPresent;
    /* 0x14 */ RwBool normalsPresent;
} _rpMorphTarget;
CHECK_SIZEOF(_rpMorphTarget, 0x18);

/* A triangle as the stream stores it: two words, each with two 16-bit indices, the upper first */
typedef struct _rpTriangle {
    /* 0x0 */ RwUInt32 vertex01;
    /* 0x4 */ RwUInt32 vertex2Mat;
} _rpTriangle;
CHECK_SIZEOF(_rpTriangle, 0x8);

static RwPluginRegistry geometryTKList = {sizeof(RpGeometry), sizeof(RpGeometry), 0, 0, NULL, NULL};

static RwModuleInfo geometryModule;

/* Frees a geometry whose last reference has been dropped: the plugin data, the morph targets
 * and the material list */
static RwBool GeometryAnnihilate(RpGeometry *geometry) {
    /* the caller has dropped the last reference; it is raised again while the geometry is locked
     * and torn down, and dropped before the free */
    geometry->refCount++;
    RpGeometryLock(geometry, rpGEOMETRYLOCKALL);
    _rwPluginRegistryDeInitObject(&geometryTKList, geometry);
    if (geometry->morphTarget != NULL) {
        RwFree(geometry->morphTarget);
        geometry->morphTarget = NULL;
    }
    _rpMaterialListDeinitialize(&geometry->matList);
    geometry->refCount--;
    RwFree(geometry);
    return TRUE;
}

/* engine plugin constructor */
void *_rpGeometryOpen(void *instance, RwInt32 offset, RwInt32 size) {
    geometryModule.globalsOffset = offset;
    geometryModule.numInstances++;
    return instance;
}

/* engine plugin destructor */
void *_rpGeometryClose(void *instance, RwInt32 offset, RwInt32 size) {
    geometryModule.numInstances--;
    return instance;
}

RpGeometry *RpGeometryCreateSpace(RwReal radius) {
    RpGeometry *geometry = RpGeometryCreate(0, 0, 0);

    if (geometry != NULL) {
        RpMorphTarget *morphTarget = geometry->morphTarget;

        morphTarget->boundingSphere.center.x = 0.0f;
        morphTarget->boundingSphere.center.y = 0.0f;
        morphTarget->boundingSphere.center.z = 0.0f;
        morphTarget->boundingSphere.radius = radius;
    }
    /* as in the original, a NULL geometry (creation failed) is passed on to these two calls */
    if (RpGeometryUnlock(geometry) == NULL) {
        RpGeometryDestroy(geometry);
        return NULL;
    }
    return geometry;
}

/* Adds morph targets to a geometry: each target's vertex arrays follow all the targets in one
 * block, so the block grows and the old arrays move up past the new targets */
RwInt32 RpGeometryAddMorphTargets(RpGeometry *geometry, RwInt32 mtcount) {
    RwInt32 i;
    RwUInt32 mtsize;
    RwUInt32 bytes;
    RpMorphTarget *morphTarget;
    RwV3d *vertexData;

    if (geometry->flags & rpGEOMETRYNATIVE) {
        mtsize = sizeof(RpMorphTarget);
    } else {
        mtsize = sizeof(RpMorphTarget) + geometry->numVertices * sizeof(RwV3d);
        if (geometry->flags & rpGEOMETRYNORMALS) {
            mtsize += geometry->numVertices * sizeof(RwV3d);
        }
    }
    bytes = mtsize * (geometry->numMorphTargets + mtcount);

    if (geometry->morphTarget != NULL) {
        RwUInt8 *src;
        RwUInt8 *dst;
        RwInt32 len;

        morphTarget = RwRealloc(geometry->morphTarget, bytes, rwMEMHINTDUR_EVENT | rwID_GEOMETRY);
        if (morphTarget == NULL) {
            RPWORLDERROR((E_RW_NOMEM, bytes));
            return -1;
        }
        /* move the old vertex arrays up, from the end */
        src = (RwUInt8 *)morphTarget + mtsize * geometry->numMorphTargets - 1;
        dst = src + mtcount * sizeof(RpMorphTarget);
        len =
            mtsize * geometry->numMorphTargets - geometry->numMorphTargets * sizeof(RpMorphTarget);
        while (len != 0) {
            *dst-- = *src--;
            len--;
        }
    } else {
        morphTarget = RwMalloc(bytes, rwMEMHINTDUR_EVENT | rwID_GEOMETRY);
        if (morphTarget == NULL) {
            RPWORLDERROR((E_RW_NOMEM, bytes));
            return -1;
        }
    }

    geometry->numMorphTargets += mtcount;
    geometry->morphTarget = morphTarget;

    vertexData = (RwV3d *)(morphTarget + geometry->numMorphTargets);
    for (i = 0; i < geometry->numMorphTargets; i++) {
        RpMorphTarget *aMorph = &geometry->morphTarget[i];

        aMorph->verts = NULL;
        aMorph->normals = NULL;
        if (!(geometry->flags & rpGEOMETRYNATIVE) && geometry->numVertices != 0) {
            aMorph->verts = vertexData;
            vertexData += geometry->numVertices;
            if (geometry->flags & rpGEOMETRYNORMALS) {
                aMorph->normals = vertexData;
                vertexData += geometry->numVertices;
            }
        }
    }

    for (i = geometry->numMorphTargets - mtcount; i < geometry->numMorphTargets; i++) {
        RpMorphTarget *aMorph = &geometry->morphTarget[i];

        aMorph->boundingSphere.center.x = 0.0f;
        aMorph->boundingSphere.center.y = 0.0f;
        aMorph->boundingSphere.center.z = 0.0f;
        aMorph->boundingSphere.radius = 0.0f;
        aMorph->parentGeom = geometry;
    }
    return geometry->numMorphTargets - mtcount;
}

/* Sets the material of a triangle, adding it to the geometry's material list; no material is
 * 0xFFFF */
RpGeometry *RpGeometryTriangleSetMaterial(RpGeometry *geometry, RpTriangle *triangle,
                                          RpMaterial *material) {
    RwInt32 i;

    if (material != NULL) {
        i = _rpMaterialListFindMaterialIndex(&geometry->matList, material);
        if (i < 0) {
            i = _rpMaterialListAppendMaterial(&geometry->matList, material);
            if (i < 0) {
                return NULL;
            }
        }
        triangle->matIndex = i;
    } else {
        triangle->matIndex = 0xFFFF;
    }
    return geometry;
}

/* Calls a function for each material of a geometry until it returns NULL */
RpGeometry *RpGeometryForAllMaterials(RpGeometry *geometry, RpMaterialCallBack fpCallBack,
                                      void *pData) {
    RwInt32 numMaterials = geometry->matList.numMaterials;
    RwInt32 i;

    for (i = 0; i < numMaterials; i++) {
        RpMaterial *material = geometry->matList.materials[i];

        if (fpCallBack(material, pData) == NULL) {
            return geometry;
        }
    }
    return geometry;
}

/* Locks parts of a geometry for editing; locking the triangles drops the mesh */
RpGeometry *RpGeometryLock(RpGeometry *geometry, RwInt32 lockMode) {
    geometry->lockedSinceLastInst |= lockMode;
    if ((lockMode & rpGEOMETRYLOCKPOLYGONS) && geometry->mesh != NULL) {
        _rpMeshDestroy(geometry->mesh);
        geometry->mesh = NULL;
    }
    return geometry;
}

/* Unlocks a geometry: rebuilds its mesh when it has none, ordering the triangles by material and
 * the indices of their textures, rasters and pipelines */
RpGeometry *RpGeometryUnlock(RpGeometry *geometry) {
    RwTexture **textureArray;
    RwRaster **rasterArray;
    RxPipeline **pipelineArray;
    RwUInt16 numTex = 0;
    RwUInt16 numRas = 0;
    RwUInt16 numPip = 0;
    RpBuildMesh *buildMesh;
    RpMeshHeader *newMesh;
    RwInt32 i;
    RwInt32 numMaterials;
    RpTriangle *triangle;
    RpMaterial *material;
    RwUInt16 texIndex;
    RwUInt16 rasIndex;
    RwUInt16 pipIndex;
    RxPipeline *pipeline;
    RwTexture *texture;
    RwRaster *raster;

    /* cppcheck-suppress [nullPointerRedundantCheck, ctunullpointer] ; (sic) RpGeometryCreateSpace
     * can pass a NULL geometry */
    if (geometry->mesh == NULL) {
        buildMesh = _rpBuildMeshCreate(geometry->numTriangles);
        if (buildMesh != NULL) {

            numMaterials = geometry->matList.numMaterials;
            if (numMaterials > 0) {
                textureArray = RwMalloc(numMaterials * sizeof(RwTexture *),
                                        rwMEMHINTDUR_FUNCTION | rwID_TEXTURE);
                rasterArray = RwMalloc(numMaterials * sizeof(RwRaster *),
                                       rwMEMHINTDUR_FUNCTION | rwID_GEOMETRYMODULE);
                pipelineArray = RwMalloc(numMaterials * sizeof(RxPipeline *),
                                         rwMEMHINTDUR_FUNCTION | rwID_GEOMETRYMODULE);

                for (i = 0; i < geometry->numTriangles; i++) {
                    raster = NULL;
                    triangle = &geometry->triangles[i];
                    material = _rpMaterialListGetMaterial(&geometry->matList, triangle->matIndex);
                    texture = material->texture;

                    for (texIndex = 0; texIndex < numTex; texIndex++) {
                        if (textureArray[texIndex] == texture) {
                            break;
                        }
                    }
                    if (texIndex == numTex) {
                        textureArray[texIndex] = texture;
                        numTex++;
                    }

                    if (texture != NULL) {
                        raster = texture->raster;
                    }
                    for (rasIndex = 0; rasIndex < numRas; rasIndex++) {
                        if (rasterArray[rasIndex] == raster) {
                            break;
                        }
                    }
                    if (rasIndex == numRas) {
                        rasterArray[rasIndex] = raster;
                        numRas++;
                    }

                    pipeline = material->pipeline;
                    for (pipIndex = 0; pipIndex < numPip; pipIndex++) {
                        if (pipelineArray[pipIndex] == pipeline) {
                            break;
                        }
                    }
                    if (pipIndex == numPip) {
                        pipelineArray[pipIndex] = pipeline;
                        numPip++;
                    }

                    _rpBuildMeshAddTriangle(buildMesh, material, triangle->vertIndex[0],
                                            triangle->vertIndex[1], triangle->vertIndex[2],
                                            triangle->matIndex, texIndex, rasIndex, pipIndex);
                }

                RwFree(textureArray);
                RwFree(rasterArray);
                RwFree(pipelineArray);
            }

            if (geometry->flags & rpGEOMETRYTRISTRIP) {
                newMesh = _rpMeshOptimise(buildMesh, TRUE);
            } else {
                newMesh = _rpMeshOptimise(buildMesh, FALSE);
            }
            if (newMesh != NULL) {
                geometry->mesh = newMesh;
                return geometry;
            }
            _rpBuildMeshDestroy(buildMesh);
            return NULL;
        }
        return NULL;
    }
    return geometry;
}

/* Creates a geometry: the format's flags and texture coordinate sets, and one allocation for the
 * geometry, its prelit colours, texture coordinates and triangles; then one morph target */
RpGeometry *RpGeometryCreate(RwInt32 numVerts, RwInt32 numTriangles, RwUInt32 format) {
    RpGeometry *geometry;
    RwUInt8 *goffset;
    RwUInt32 gsize;
    RwUInt32 numTexCoordSets;
    RwInt32 flags;

    if (numVerts < 0 || numVerts >= rpGEOMETRYMAXVERTICES || numTriangles < 0) {
        if (numVerts >= 0 && numVerts >= rpGEOMETRYMAXVERTICES) {
            RPWORLDERROR((E_RP_GEOMETRYTOOMANYVERTICES));
        }
        return NULL;
    }

    gsize = geometryTKList.sizeOfStruct;
    flags = format & 0xFF;
    numTexCoordSets = (format & 0xFF0000)              ? rpGEOMETRYTEXCOORDSETS(format)
                      : (format & rpGEOMETRYTEXTURED2) ? 2
                      : (format & rpGEOMETRYTEXTURED)  ? 1
                                                       : 0;
    /* the texture flags follow the number of sets */
    flags = (flags & ~(rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) |
            (numTexCoordSets == 1 ? rpGEOMETRYTEXTURED
                                  : (numTexCoordSets > 1 ? rpGEOMETRYTEXTURED2 : 0));

    if (!(format & rpGEOMETRYNATIVE)) {
        if (flags & rpGEOMETRYPRELIT) {
            gsize += numVerts * sizeof(RwRGBA);
        }
        if (numTexCoordSets != 0) {
            gsize += numTexCoordSets * (numVerts * sizeof(RwTexCoords));
        }
        gsize += numTriangles * sizeof(RpTriangle);
    }

    geometry = RwMalloc(gsize, rwMEMHINTDUR_EVENT | rwID_GEOMETRY);
    if (geometry == NULL) {
        return NULL;
    }
    if (_rpMaterialListInitialize(&geometry->matList) == NULL) {
        return NULL;
    }

    geometry->morphTarget = NULL;
    geometry->numMorphTargets = 0;
    RWOBJECTINITIALIZE(&geometry->object, rpGEOMETRY, 0);
    geometry->repEntry = NULL;
    geometry->lockedSinceLastInst = 0;
    geometry->refCount = 1;
    geometry->mesh = NULL;
    geometry->numTexCoordSets = numTexCoordSets;
    memset(geometry->texCoords, 0, sizeof(geometry->texCoords));
    geometry->preLitLum = NULL;
    geometry->triangles = NULL;
    geometry->numTriangles = numTriangles;
    /* the high format bits (the native flags and the two above them) pass through unchanged */
    geometry->flags = flags | (format & 0x0F000000);
    geometry->numVertices = numVerts;

    if (!(format & rpGEOMETRYNATIVE)) {
        goffset = (RwUInt8 *)geometry + geometryTKList.sizeOfStruct;
        if ((flags & rpGEOMETRYPRELIT) && numVerts != 0) {
            geometry->preLitLum = (RwRGBA *)goffset;
            goffset += numVerts * sizeof(RwRGBA);
        }
        if (numTexCoordSets != 0 && numVerts != 0) {
            RwUInt32 i;

            for (i = 0; i < numTexCoordSets; i++) {
                geometry->texCoords[i] = (RwTexCoords *)goffset;
                goffset += numVerts * sizeof(RwTexCoords);
            }
        }
        if (numTriangles != 0) {
            RwInt32 i;

            geometry->triangles = (RpTriangle *)goffset;
            for (i = 0; i < numTriangles; i++) {
                geometry->triangles[i].matIndex = 0xFFFF;
            }
        }
    }

    if (RpGeometryAddMorphTargets(geometry, 1) < 0) {
        _rpMaterialListDeinitialize(&geometry->matList);
        RwFree(geometry);
        return NULL;
    }
    _rwPluginRegistryInitObject(&geometryTKList, geometry);
    return geometry;
}

RpGeometry *RpGeometryAddRef(RpGeometry *geometry) {
    geometry->refCount++;
    return geometry;
}

/* Releases a geometry; the last reference destroys it */
RwBool RpGeometryDestroy(RpGeometry *geometry) {
    RwBool result = TRUE;

    if (geometry->refCount - 1 <= 0) {
        if (geometry->repEntry != NULL) {
            RwResourcesFreeResEntry(geometry->repEntry);
        }
        geometry->refCount--;
        result = GeometryAnnihilate(geometry);
    } else {
        geometry->refCount--;
    }
    return result;
}

/* plugin registration with geometries */
RwInt32 RpGeometryRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                                 RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    RwInt32 plug = _rwPluginRegistryAddPlugin(&geometryTKList, size, pluginID, constructCB,
                                              destructCB, copyCB);

    return plug;
}

RwInt32 RpGeometryRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                       RwPluginDataChunkWriteCallBack writeCB,
                                       RwPluginDataChunkGetSizeCallBack getSizeCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPluginStream(&geometryTKList, pluginID, readCB, writeCB, getSizeCB);

    return plug;
}

/* Reads a geometry: its header, prelit colours, texture coordinates and triangles (unless it is
 * native), its morph targets, its material list and plugin data, then builds its mesh */
RpGeometry *RpGeometryStreamRead(RwStream *stream) {
    RpGeometry *geometry;
    RpGeometryChunkInfo geom;
    RwUInt32 version;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, NULL, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    if (RwStreamRead(stream, &geom, sizeof(geom)) != sizeof(geom)) {
        return NULL;
    }
    RwMemNative32(&geom, sizeof(geom));

    geometry = RpGeometryCreate(geom.numVertices, geom.numTriangles, geom.format);
    if (geometry == NULL) {
        return NULL;
    }
    if (geom.numMorphTargets > 1 &&
        RpGeometryAddMorphTargets(geometry, geom.numMorphTargets - 1) < 0) {
        RpGeometryDestroy(geometry);
        return NULL;
    }

    if (!(geometry->flags & rpGEOMETRYNATIVE) && geometry->numVertices != 0) {
        if (geom.format & rpGEOMETRYPRELIT) {
            RwUInt32 sizeLum = geometry->numVertices * sizeof(RwRGBA);

            if (sizeLum != RwStreamRead(stream, geometry->preLitLum, sizeLum)) {
                RpGeometryDestroy(geometry);
                return NULL;
            }
        }

        if (geometry->numTexCoordSets > 0) {
            RwInt32 i;
            const RwUInt32 sizeTC = geometry->numVertices * sizeof(RwTexCoords);

            for (i = 0; i < geometry->numTexCoordSets; i++) {
                if (RwStreamReadReal(stream, (RwReal *)geometry->texCoords[i], sizeTC) == NULL) {
                    RpGeometryDestroy(geometry);
                    return NULL;
                }
            }
        }

        if (geometry->numTriangles != 0) {
            RpTriangle *destTri = geometry->triangles;
            RwInt32 numTris = geometry->numTriangles;
            RwUInt32 size = numTris * sizeof(RpTriangle);
            RwUInt16 hi;
            RwUInt16 lo;

            if (size != RwStreamRead(stream, destTri, size)) {
                RpGeometryDestroy(geometry);
                return NULL;
            }
            RwMemNative32(destTri, size);
            while (numTris--) {
                /* converted in place */
                const _rpTriangle *srceTri = (const _rpTriangle *)destTri;

                hi = srceTri->vertex01 >> 16;
                lo = srceTri->vertex01;
                destTri->vertIndex[0] = hi;
                destTri->vertIndex[1] = lo;
                hi = srceTri->vertex2Mat >> 16;
                lo = srceTri->vertex2Mat;
                destTri->vertIndex[2] = hi;
                destTri->matIndex = lo;
                destTri++;
            }
        }
    }

    {
        RwInt32 i;

        for (i = 0; i < geometry->numMorphTargets; i++) {
            _rpMorphTarget kf;
            RpMorphTarget *morphTarget = &geometry->morphTarget[i];

            if (RwStreamRead(stream, &kf, sizeof(kf)) != sizeof(kf)) {
                RpGeometryDestroy(geometry);
                return NULL;
            }
            RwMemNative32(&kf, sizeof(kf));
            morphTarget->boundingSphere = kf.boundingSphere;

            if (kf.pointsPresent && kf.normalsPresent) {
                /* the normals follow the points */
                if (RwStreamReadReal(stream, (RwReal *)morphTarget->verts,
                                     geometry->numVertices * (sizeof(RwV3d) * 2)) == NULL) {
                    RpGeometryDestroy(geometry);
                    return NULL;
                }
            } else {
                if (kf.pointsPresent &&
                    RwStreamReadReal(stream, (RwReal *)morphTarget->verts,
                                     geometry->numVertices * sizeof(RwV3d)) == NULL) {
                    RpGeometryDestroy(geometry);
                    return NULL;
                }
                if (kf.normalsPresent &&
                    RwStreamReadReal(stream, (RwReal *)morphTarget->normals,
                                     geometry->numVertices * sizeof(RwV3d)) == NULL) {
                    RpGeometryDestroy(geometry);
                    return NULL;
                }
            }
        }
    }

    if (!RwStreamFindChunk(stream, rwID_MATLIST, NULL, &version)) {
        /* as in the original, the geometry is not destroyed here */
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RpGeometryDestroy(geometry);
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    if (_rpMaterialListStreamRead(stream, &geometry->matList) == NULL) {
        RpGeometryDestroy(geometry);
        return NULL;
    }
    if (_rwPluginRegistryReadDataChunks(&geometryTKList, stream, geometry) == NULL) {
        RpGeometryDestroy(geometry);
        return NULL;
    }
    if (RpGeometryUnlock(geometry) == NULL) {
        RpGeometryDestroy(geometry);
        return NULL;
    }
    return geometry;
}
