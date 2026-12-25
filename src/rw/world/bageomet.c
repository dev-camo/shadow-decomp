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
typedef union StreamTriangle {
    RpTriangle triangle;
    RwUInt32 words[2];
} StreamTriangle;
CHECK_SIZEOF(StreamTriangle, 0x8);

static RwPluginRegistry geometryTKList = {sizeof(RpGeometry), sizeof(RpGeometry), 0, 0, NULL, NULL};

static RwModuleInfo geometryModule;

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
    RwUInt32 mtsize;
    RwUInt32 bytes;
    RpMorphTarget *aMorph;
    RwInt32 i;
    RwUInt8 *data;
    RpMorphTarget *morphTarget;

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
        RwUInt32 length;

        aMorph = RwRealloc(geometry->morphTarget, bytes, rwMEMHINTDUR_EVENT | rwID_GEOMETRY);
        if (aMorph == NULL) {
            RPWORLDERROR((E_RW_NOMEM, bytes));
            return -1;
        }
        /* move the old vertex arrays up, from the end */
        src = (RwUInt8 *)aMorph + mtsize * geometry->numMorphTargets - 1;
        dst = src + mtcount * sizeof(RpMorphTarget);
        length =
            mtsize * geometry->numMorphTargets - geometry->numMorphTargets * sizeof(RpMorphTarget);
        while (length != 0) {
            *dst-- = *src--;
            length--;
        }
    } else {
        aMorph = RwMalloc(bytes, rwMEMHINTDUR_EVENT | rwID_GEOMETRY);
        if (aMorph == NULL) {
            RPWORLDERROR((E_RW_NOMEM, bytes));
            return -1;
        }
    }

    geometry->numMorphTargets += mtcount;
    geometry->morphTarget = aMorph;

    data = (RwUInt8 *)aMorph + geometry->numMorphTargets * sizeof(RpMorphTarget);
    for (i = 0; i < geometry->numMorphTargets; i++) {
        morphTarget = &geometry->morphTarget[i];
        morphTarget->verts = NULL;
        morphTarget->normals = NULL;
        if (!(geometry->flags & rpGEOMETRYNATIVE) && geometry->numVertices != 0) {
            morphTarget->verts = (RwV3d *)data;
            data += geometry->numVertices * sizeof(RwV3d);
            if (geometry->flags & rpGEOMETRYNORMALS) {
                morphTarget->normals = (RwV3d *)data;
                data += geometry->numVertices * sizeof(RwV3d);
            }
        }
    }

    for (i = geometry->numMorphTargets - mtcount; i < geometry->numMorphTargets; i++) {
        morphTarget = &geometry->morphTarget[i];
        morphTarget->boundingSphere.center.x = 0.0f;
        morphTarget->boundingSphere.center.y = 0.0f;
        morphTarget->boundingSphere.center.z = 0.0f;
        morphTarget->boundingSphere.radius = 0.0f;
        morphTarget->parentGeom = geometry;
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
        if (fpCallBack(geometry->matList.materials[i], pData) == NULL) {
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
    RpMaterial *material;
    RwTexture *texture;
    RwUInt16 texIndex;
    RwUInt16 rasIndex;
    RwUInt32 size;
    RwUInt16 pipIndex;
    RxPipeline *pipeline;
    RwInt32 i;
    RpTriangle *triangle;
    RwRaster *raster;

    if (geometry->mesh == NULL) {
        buildMesh = _rpBuildMeshCreate(geometry->numTriangles);
        if (buildMesh != NULL) {

            if (geometry->matList.numMaterials > 0) {
                size = geometry->matList.numMaterials * sizeof(void *);
                textureArray = RwMalloc(size, rwMEMHINTDUR_FUNCTION | rwID_TEXTURE);
                rasterArray = RwMalloc(size, rwMEMHINTDUR_FUNCTION | rwID_GEOMETRYMODULE);
                pipelineArray = RwMalloc(size, rwMEMHINTDUR_FUNCTION | rwID_GEOMETRYMODULE);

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
    RwUInt8 *goffset;
    RwUInt32 gsize;
    RwUInt32 numTexCoordSets;
    RwUInt32 native;
    RwUInt32 flags;
    RwUInt32 formatFlags;
    RwUInt32 texCoordSetBits;
    RpGeometry *geometry;
    RwUInt32 i;
    RwInt32 triangleIndex;

    if (numVerts < 0 || numVerts >= rpGEOMETRYMAXVERTICES || numTriangles < 0) {
        if (numVerts >= 0 && numVerts >= rpGEOMETRYMAXVERTICES) {
            RPWORLDERROR((E_RP_GEOMETRYTOOMANYVERTICES));
        }
        return NULL;
    }

    gsize = geometryTKList.sizeOfStruct;
    formatFlags = format & 0xFF;
    texCoordSetBits = format & 0xFF0000;
    if (texCoordSetBits != 0) {
        numTexCoordSets = texCoordSetBits >> 16;
    } else if (format & rpGEOMETRYTEXTURED2) {
        numTexCoordSets = 2;
    } else {
        numTexCoordSets = (format & rpGEOMETRYTEXTURED) ? 1 : 0;
    }
    /* the texture flags follow the number of sets */
    flags = (formatFlags & ~(rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) |
            (numTexCoordSets == 1 ? rpGEOMETRYTEXTURED
                                  : (numTexCoordSets > 1 ? rpGEOMETRYTEXTURED2 : 0));

    native = format & rpGEOMETRYNATIVE;
    if (!native) {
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

    if (!native) {
        goffset = (RwUInt8 *)geometry + geometryTKList.sizeOfStruct;
        if ((flags & rpGEOMETRYPRELIT) && numVerts != 0) {
            geometry->preLitLum = (RwRGBA *)goffset;
            goffset += numVerts * sizeof(RwRGBA);
        }
        if (numTexCoordSets != 0 && numVerts != 0) {
            for (i = 0; i < numTexCoordSets; i++) {
                geometry->texCoords[i] = (RwTexCoords *)goffset;
                goffset += numVerts * sizeof(RwTexCoords);
            }
        }
        if (numTriangles != 0) {
            geometry->triangles = (RpTriangle *)goffset;
            for (triangleIndex = 0; triangleIndex < numTriangles; triangleIndex++) {
                geometry->triangles[triangleIndex].matIndex = 0xFFFF;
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

/* Frees a geometry whose last reference has been dropped: the plugin data, the morph targets
 * and the material list.
 * Matching workaround: declared inline only so that no unused local copy remains; plain static
 * leaves an extra 0xB8-byte local copy of this helper in the object (the final link strips the
 * copy; only the object comparison differs). Revisit if the original helper form is found or an
 * unused local copy becomes acceptable. */
static inline RwBool GeometryAnnihilate(RpGeometry *geometry) {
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
    return _rwPluginRegistryAddPlugin(&geometryTKList, size, pluginID, constructCB, destructCB,
                                      copyCB);
}

RwInt32 RpGeometryRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                       RwPluginDataChunkWriteCallBack writeCB,
                                       RwPluginDataChunkGetSizeCallBack getSizeCB) {
    return _rwPluginRegistryAddPluginStream(&geometryTKList, pluginID, readCB, writeCB, getSizeCB);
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
            StreamTriangle *srceTri;
            RwInt32 numTris;
            RwUInt32 size;

            srceTri = (StreamTriangle *)geometry->triangles;
            numTris = geometry->numTriangles;
            size = numTris * sizeof(RpTriangle);
            if (size != RwStreamRead(stream, srceTri, size)) {
                RpGeometryDestroy(geometry);
                return NULL;
            }
            RwMemNative32(srceTri, size);
            while (numTris--) {
                RwUInt32 word;

                word = srceTri->words[0];
                srceTri->triangle.vertIndex[0] = word >> 16;
                srceTri->triangle.vertIndex[1] = word;
                word = srceTri->words[1];
                srceTri->triangle.vertIndex[2] = word >> 16;
                srceTri->triangle.matIndex = word;
                srceTri++;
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
