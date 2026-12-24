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
RwInt32 RpGeometryAddMorphTargets(RpGeometry *geometry, RwInt32 numMorphTargets) {
    RwUInt32 targetSize;
    RwUInt32 size;
    RpMorphTarget *morphTargets;
    RwInt32 i;
    RwUInt8 *data;
    RpMorphTarget *morphTarget;

    if (geometry->flags & rpGEOMETRYNATIVE) {
        targetSize = sizeof(RpMorphTarget);
    } else {
        targetSize = sizeof(RpMorphTarget) + geometry->numVertices * sizeof(RwV3d);
        if (geometry->flags & rpGEOMETRYNORMALS) {
            targetSize += geometry->numVertices * sizeof(RwV3d);
        }
    }
    size = targetSize * (geometry->numMorphTargets + numMorphTargets);

    if (geometry->morphTarget != NULL) {
        RwUInt8 *src;
        RwUInt8 *dst;
        RwUInt32 length;

        morphTargets = RwRealloc(geometry->morphTarget, size, rwMEMHINTDUR_EVENT | rwID_GEOMETRY);
        if (morphTargets == NULL) {
            RPWORLDERROR((E_RW_NOMEM, size));
            return -1;
        }
        /* move the old vertex arrays up, from the end */
        src = (RwUInt8 *)morphTargets + targetSize * geometry->numMorphTargets - 1;
        dst = src + numMorphTargets * sizeof(RpMorphTarget);
        length = targetSize * geometry->numMorphTargets -
                 geometry->numMorphTargets * sizeof(RpMorphTarget);
        while (length != 0) {
            *dst-- = *src--;
            length--;
        }
    } else {
        morphTargets = RwMalloc(size, rwMEMHINTDUR_EVENT | rwID_GEOMETRY);
        if (morphTargets == NULL) {
            RPWORLDERROR((E_RW_NOMEM, size));
            return -1;
        }
    }

    geometry->numMorphTargets += numMorphTargets;
    geometry->morphTarget = morphTargets;

    data = (RwUInt8 *)morphTargets + geometry->numMorphTargets * sizeof(RpMorphTarget);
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

    for (i = geometry->numMorphTargets - numMorphTargets; i < geometry->numMorphTargets; i++) {
        morphTarget = &geometry->morphTarget[i];
        morphTarget->boundingSphere.center.x = 0.0f;
        morphTarget->boundingSphere.center.y = 0.0f;
        morphTarget->boundingSphere.center.z = 0.0f;
        morphTarget->boundingSphere.radius = 0.0f;
        morphTarget->parentGeom = geometry;
    }
    return geometry->numMorphTargets - numMorphTargets;
}

/* Sets the material of a triangle, adding it to the geometry's material list; no material is
 * 0xFFFF */
RpGeometry *RpGeometryTriangleSetMaterial(RpGeometry *geometry, RpTriangle *triangle,
                                          RpMaterial *material) {
    RwInt32 index;

    if (material != NULL) {
        index = _rpMaterialListFindMaterialIndex(&geometry->matList, material);
        if (index < 0) {
            index = _rpMaterialListAppendMaterial(&geometry->matList, material);
            if (index < 0) {
                return NULL;
            }
        }
        triangle->matIndex = index;
    } else {
        triangle->matIndex = 0xFFFF;
    }
    return geometry;
}

/* Calls a function for each material of a geometry until it returns NULL */
RpGeometry *RpGeometryForAllMaterials(RpGeometry *geometry, RpMaterialCallBack callBack,
                                      void *data) {
    RwInt32 numMaterials = geometry->matList.numMaterials;
    RwInt32 i;

    for (i = 0; i < numMaterials; i++) {
        if (callBack(geometry->matList.materials[i], data) == NULL) {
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
    RwTexture **textures;
    RwRaster **rasters;
    RxPipeline **pipelines;
    RwUInt16 numTextures = 0;
    RwUInt16 numRasters = 0;
    RwUInt16 numPipelines = 0;
    RpBuildMesh *buildMesh;
    RpMeshHeader *mesh;
    RpMaterial *material;
    RwTexture *texture;
    RwUInt16 textureIndex;
    RwUInt16 rasterIndex;
    RwUInt32 size;
    RwUInt16 pipelineIndex;
    RxPipeline *pipeline;
    RwInt32 i;
    RpTriangle *triangle;
    RwRaster *raster;

    if (geometry->mesh == NULL) {
        buildMesh = _rpBuildMeshCreate(geometry->numTriangles);
        if (buildMesh != NULL) {

            if (geometry->matList.numMaterials > 0) {
                size = geometry->matList.numMaterials * sizeof(void *);
                textures = RwMalloc(size, rwMEMHINTDUR_FUNCTION | rwID_TEXTURE);
                rasters = RwMalloc(size, rwMEMHINTDUR_FUNCTION | rwID_GEOMETRYMODULE);
                pipelines = RwMalloc(size, rwMEMHINTDUR_FUNCTION | rwID_GEOMETRYMODULE);

                for (i = 0; i < geometry->numTriangles; i++) {
                    raster = NULL;
                    triangle = &geometry->triangles[i];
                    material = _rpMaterialListGetMaterial(&geometry->matList, triangle->matIndex);
                    texture = material->texture;

                    for (textureIndex = 0; textureIndex < numTextures; textureIndex++) {
                        if (textures[textureIndex] == texture) {
                            break;
                        }
                    }
                    if (textureIndex == numTextures) {
                        textures[textureIndex] = texture;
                        numTextures++;
                    }

                    if (texture != NULL) {
                        raster = texture->raster;
                    }
                    for (rasterIndex = 0; rasterIndex < numRasters; rasterIndex++) {
                        if (rasters[rasterIndex] == raster) {
                            break;
                        }
                    }
                    if (rasterIndex == numRasters) {
                        rasters[rasterIndex] = raster;
                        numRasters++;
                    }

                    pipeline = material->pipeline;
                    for (pipelineIndex = 0; pipelineIndex < numPipelines; pipelineIndex++) {
                        if (pipelines[pipelineIndex] == pipeline) {
                            break;
                        }
                    }
                    if (pipelineIndex == numPipelines) {
                        pipelines[pipelineIndex] = pipeline;
                        numPipelines++;
                    }

                    _rpBuildMeshAddTriangle(buildMesh, material, triangle->vertIndex[0],
                                            triangle->vertIndex[1], triangle->vertIndex[2],
                                            triangle->matIndex, textureIndex, rasterIndex,
                                            pipelineIndex);
                }

                RwFree(textures);
                RwFree(rasters);
                RwFree(pipelines);
            }

            if (geometry->flags & rpGEOMETRYTRISTRIP) {
                mesh = _rpMeshOptimise(buildMesh, TRUE);
            } else {
                mesh = _rpMeshOptimise(buildMesh, FALSE);
            }
            if (mesh != NULL) {
                geometry->mesh = mesh;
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
RpGeometry *RpGeometryCreate(RwInt32 numVertices, RwInt32 numTriangles, RwUInt32 format) {
    RwUInt8 *data;
    RwUInt32 size;
    RwUInt32 numTexCoordSets;
    RwUInt32 native;
    RwUInt32 flags;
    RwUInt32 formatFlags;
    RwUInt32 texCoordSetBits;
    RpGeometry *geometry;
    RwUInt32 i;
    RwInt32 triangleIndex;

    if (numVertices < 0 || numVertices >= rpGEOMETRYMAXVERTICES || numTriangles < 0) {
        if (numVertices >= 0 && numVertices >= rpGEOMETRYMAXVERTICES) {
            RPWORLDERROR((E_RP_GEOMETRYTOOMANYVERTICES));
        }
        return NULL;
    }

    size = geometryTKList.sizeOfStruct;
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
            size += numVertices * sizeof(RwRGBA);
        }
        if (numTexCoordSets != 0) {
            size += numTexCoordSets * (numVertices * sizeof(RwTexCoords));
        }
        size += numTriangles * sizeof(RpTriangle);
    }

    geometry = RwMalloc(size, rwMEMHINTDUR_EVENT | rwID_GEOMETRY);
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
    geometry->numVertices = numVertices;

    if (!native) {
        data = (RwUInt8 *)geometry + geometryTKList.sizeOfStruct;
        if ((flags & rpGEOMETRYPRELIT) && numVertices != 0) {
            geometry->preLitLum = (RwRGBA *)data;
            data += numVertices * sizeof(RwRGBA);
        }
        if (numTexCoordSets != 0 && numVertices != 0) {
            for (i = 0; i < numTexCoordSets; i++) {
                geometry->texCoords[i] = (RwTexCoords *)data;
                data += numVertices * sizeof(RwTexCoords);
            }
        }
        if (numTriangles != 0) {
            geometry->triangles = (RpTriangle *)data;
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
                                 RwPluginObjectConstructor constructor,
                                 RwPluginObjectDestructor destructor, RwPluginObjectCopy copy) {
    return _rwPluginRegistryAddPlugin(&geometryTKList, size, pluginID, constructor, destructor,
                                      copy);
}

RwInt32 RpGeometryRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack read,
                                       RwPluginDataChunkWriteCallBack write,
                                       RwPluginDataChunkGetSizeCallBack getSize) {
    return _rwPluginRegistryAddPluginStream(&geometryTKList, pluginID, read, write, getSize);
}

/* Reads a geometry: its header, prelit colours, texture coordinates and triangles (unless it is
 * native), its morph targets, its material list and plugin data, then builds its mesh */
RpGeometry *RpGeometryStreamRead(RwStream *stream) {
    RpGeometry *geometry;
    RpGeometryChunkInfo header;
    RwUInt32 version;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, NULL, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    if (RwStreamRead(stream, &header, sizeof(header)) != sizeof(header)) {
        return NULL;
    }
    RwMemNative32(&header, sizeof(header));

    geometry = RpGeometryCreate(header.numVertices, header.numTriangles, header.format);
    if (geometry == NULL) {
        return NULL;
    }
    if (header.numMorphTargets > 1 &&
        RpGeometryAddMorphTargets(geometry, header.numMorphTargets - 1) < 0) {
        RpGeometryDestroy(geometry);
        return NULL;
    }

    if (!(geometry->flags & rpGEOMETRYNATIVE) && geometry->numVertices != 0) {
        if (header.format & rpGEOMETRYPRELIT) {
            RwUInt32 size = geometry->numVertices * sizeof(RwRGBA);

            if (size != RwStreamRead(stream, geometry->preLitLum, size)) {
                RpGeometryDestroy(geometry);
                return NULL;
            }
        }

        if (geometry->numTexCoordSets > 0) {
            RwInt32 i;
            const RwUInt32 size = geometry->numVertices * sizeof(RwTexCoords);

            for (i = 0; i < geometry->numTexCoordSets; i++) {
                if (RwStreamReadReal(stream, (RwReal *)geometry->texCoords[i], size) == NULL) {
                    RpGeometryDestroy(geometry);
                    return NULL;
                }
            }
        }

        if (geometry->numTriangles != 0) {
            StreamTriangle *triangles;
            RwInt32 numTriangles;
            RwUInt32 size;

            triangles = (StreamTriangle *)geometry->triangles;
            numTriangles = geometry->numTriangles;
            size = numTriangles * sizeof(RpTriangle);
            if (size != RwStreamRead(stream, triangles, size)) {
                RpGeometryDestroy(geometry);
                return NULL;
            }
            RwMemNative32(triangles, size);
            while (numTriangles--) {
                RwUInt32 word;

                word = triangles->words[0];
                triangles->triangle.vertIndex[0] = word >> 16;
                triangles->triangle.vertIndex[1] = word;
                word = triangles->words[1];
                triangles->triangle.vertIndex[2] = word >> 16;
                triangles->triangle.matIndex = word;
                triangles++;
            }
        }
    }

    {
        RwInt32 i;

        for (i = 0; i < geometry->numMorphTargets; i++) {
            _rpMorphTarget morphTargetHeader;
            RpMorphTarget *morphTarget = &geometry->morphTarget[i];

            if (RwStreamRead(stream, &morphTargetHeader, sizeof(morphTargetHeader)) !=
                sizeof(morphTargetHeader)) {
                RpGeometryDestroy(geometry);
                return NULL;
            }
            RwMemNative32(&morphTargetHeader, sizeof(morphTargetHeader));
            morphTarget->boundingSphere = morphTargetHeader.boundingSphere;

            if (morphTargetHeader.pointsPresent && morphTargetHeader.normalsPresent) {
                /* the normals follow the points */
                if (RwStreamReadReal(stream, (RwReal *)morphTarget->verts,
                                     geometry->numVertices * (sizeof(RwV3d) * 2)) == NULL) {
                    RpGeometryDestroy(geometry);
                    return NULL;
                }
            } else {
                if (morphTargetHeader.pointsPresent &&
                    RwStreamReadReal(stream, (RwReal *)morphTarget->verts,
                                     geometry->numVertices * sizeof(RwV3d)) == NULL) {
                    RpGeometryDestroy(geometry);
                    return NULL;
                }
                if (morphTargetHeader.normalsPresent &&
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
