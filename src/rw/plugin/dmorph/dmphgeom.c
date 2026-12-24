/* RenderWare delta morph plugin (plugin ID 0x122), geometry part: the delta morph targets of a
 * geometry, their creation and destruction and their stream format. */
#include "rw/rpdmorph.h"
#include <string.h>

RwInt32 rpDMorphGeometryDataOffset;

/* The size of a vertex in a target's vertex data (name inferred) */
#define DMorphTargetVertexSize(flags)                                                              \
    ((((flags) & rpDMORPHTARGETPOSITIONS) ? sizeof(RwV3d) : 0) +                                   \
     (((flags) & rpDMORPHTARGETNORMALS) ? sizeof(RwV3d) : 0) +                                     \
     (((flags) & rpDMORPHTARGETPRELIT) ? sizeof(RwRGBA) : 0) +                                     \
     (((flags) & rpDMORPHTARGETTEXCOORDS) ? sizeof(RwTexCoords) : 0))

/* geometry plugin constructor */
static void *DMorphGeometryCtor(void *object, RwInt32 offset, RwInt32 size) {
    DMORPHGEOMETRY(object) = NULL;
    return object;
}

/* geometry plugin destructor */
static void *DMorphGeometryDtor(void *object, RwInt32 offset, RwInt32 size) {
    if (DMORPHGEOMETRY(object) != NULL && DMORPHGEOMETRY(object)->numDMorphTargets != 0) {
        RpDMorphGeometryDestroyDMorphTargets(object);
    }
    DMORPHGEOMETRY(object) = NULL;
    return object;
}

/* geometry plugin copy: the targets are not copied */
static void *DMorphGeometryCopy(void *dst, const void *src, RwInt32 offset, RwInt32 size) {
    return dst;
}

/* geometry plugin stream read */
static RwStream *DMorphGeometryStreamRead(RwStream *stream, RwInt32 length, void *object,
                                          RwInt32 offset, RwInt32 size) {
    RwUInt32 numDMorphTargets;
    RpDMorphGeometry *dmorphGeometry;
    RpGeometry *geometry = object;
    RwUInt32 i;

    if (RwStreamReadInt32(stream, (RwInt32 *)&numDMorphTargets, sizeof(numDMorphTargets)) == NULL) {
        return NULL;
    }
    RpDMorphGeometryCreateDMorphTargets(geometry, numDMorphTargets);
    dmorphGeometry = DMORPHGEOMETRY(geometry);
    for (i = 0; i < dmorphGeometry->numDMorphTargets; i++) {
        RpDMorphTarget *target = &dmorphGeometry->dmorphTargets[i];
        RwUInt32 nameLength;
        RwUInt32 header[4];
        RwUInt32 byteSize;

        if (RwStreamReadInt32(stream, (RwInt32 *)&nameLength, sizeof(nameLength)) == NULL) {
            return NULL;
        }
        if (nameLength != 0) {
            target->name = RwMalloc(nameLength, rwMEMHINT_DMORPH);
            if (target->name == NULL) {
                RWERRORPLUGIN(rpID_DMORPHPLUGIN, (E_RW_NOMEM, nameLength));
                return NULL;
            }
            if (RwStreamRead(stream, target->name, nameLength) == 0) {
                return NULL;
            }
        } else {
            target->name = NULL;
        }

        if (RwStreamReadInt32(stream, (RwInt32 *)header, sizeof(header)) == NULL) {
            return NULL;
        }
        target->flags = header[0];
        target->field_0xC = header[1];
        target->rle.numCodeElements = header[2];
        target->rle.numDataElements = header[3];

        byteSize = target->rle.numCodeElements;
        target->rle.code = RwMalloc(byteSize, rwMEMHINT_DMORPH);
        if (target->rle.code == NULL) {
            RWERRORPLUGIN(rpID_DMORPHPLUGIN, (E_RW_NOMEM, byteSize));
            return NULL;
        }
        if (RwStreamRead(stream, target->rle.code, byteSize) == 0) {
            return NULL;
        }

        if (target->rle.numDataElements == 0) {
            target->rle.data = NULL;
        } else {
            RwUInt8 *data;

            byteSize = DMorphTargetVertexSize(target->flags);
            byteSize *= target->rle.numDataElements;
            target->rle.data = RwMalloc(byteSize, rwMEMHINT_DMORPH);
            if (target->rle.data == NULL) {
                RWERRORPLUGIN(rpID_DMORPHPLUGIN, (E_RW_NOMEM, byteSize));
                return NULL;
            }
            data = target->rle.data;
            if (target->flags & rpDMORPHTARGETPOSITIONS) {
                byteSize = target->rle.numDataElements * sizeof(RwV3d);
                if (RwStreamReadReal(stream, (RwReal *)data, byteSize) == NULL) {
                    return NULL;
                }
                target->positions = (RwV3d *)data;
                data += byteSize;
            }
            if (target->flags & rpDMORPHTARGETNORMALS) {
                byteSize = target->rle.numDataElements * sizeof(RwV3d);
                if (RwStreamReadReal(stream, (RwReal *)data, byteSize) == NULL) {
                    return NULL;
                }
                target->normals = (RwV3d *)data;
                data += byteSize;
            }
            if (target->flags & rpDMORPHTARGETPRELIT) {
                byteSize = target->rle.numDataElements * sizeof(RwRGBA);
                if (RwStreamRead(stream, data, byteSize) == 0) {
                    return NULL;
                }
                target->preLitLum = (RwRGBA *)data;
                data += byteSize;
            }
            if (target->flags & rpDMORPHTARGETTEXCOORDS) {
                if (RwStreamReadReal(stream, (RwReal *)data,
                                     target->rle.numDataElements * sizeof(RwTexCoords)) == NULL) {
                    return NULL;
                }
                target->texCoords = (RwTexCoords *)data;
            }
        }

        if (RwStreamReadReal(stream, (RwReal *)&target->boundingSphere, sizeof(RwSphere)) == NULL) {
            return NULL;
        }
        target->geometry = geometry;
    }
    return stream;
}

/* geometry plugin stream write */
static RwStream *DMorphGeometryStreamWrite(RwStream *stream, RwInt32 length, const void *object,
                                           RwInt32 offset, RwInt32 size) {
    RpDMorphGeometry *dmorphGeometry = DMORPHGEOMETRY(object);
    RwUInt32 i;

    if (RwStreamWriteInt32(stream, (RwInt32 *)&dmorphGeometry->numDMorphTargets,
                           sizeof(RwUInt32)) == NULL) {
        return NULL;
    }
    for (i = 0; i < dmorphGeometry->numDMorphTargets; i++) {
        RpDMorphTarget *target = &dmorphGeometry->dmorphTargets[i];
        RwUInt32 nameLength;
        RwUInt32 header[4];

        if (target->name != NULL) {
            nameLength = rwstrlen(target->name) + 1;
        } else {
            nameLength = 0;
        }
        if (RwStreamWriteInt32(stream, (RwInt32 *)&nameLength, sizeof(nameLength)) == NULL) {
            return NULL;
        }
        if (target->name != NULL) {
            if (RwStreamWrite(stream, target->name, nameLength) == NULL) {
                return NULL;
            }
        }

        header[0] = target->flags;
        header[1] = target->field_0xC;
        header[2] = target->rle.numCodeElements;
        header[3] = target->rle.numDataElements;
        if (RwStreamWriteInt32(stream, (RwInt32 *)header, sizeof(header)) == NULL) {
            return NULL;
        }
        if (RwStreamWrite(stream, target->rle.code, target->rle.numCodeElements) == NULL) {
            return NULL;
        }

        if (target->rle.numDataElements != 0) {
            if (target->flags & rpDMORPHTARGETPOSITIONS) {
                if (RwStreamWriteReal(stream, (RwReal *)target->positions,
                                      target->rle.numDataElements * sizeof(RwV3d)) == NULL) {
                    return NULL;
                }
            }
            if (target->flags & rpDMORPHTARGETNORMALS) {
                if (RwStreamWriteReal(stream, (RwReal *)target->normals,
                                      target->rle.numDataElements * sizeof(RwV3d)) == NULL) {
                    return NULL;
                }
            }
            if (target->flags & rpDMORPHTARGETPRELIT) {
                if (RwStreamWrite(stream, target->preLitLum,
                                  target->rle.numDataElements * sizeof(RwRGBA)) == NULL) {
                    return NULL;
                }
            }
            if (target->flags & rpDMORPHTARGETTEXCOORDS) {
                if (RwStreamWriteReal(stream, (RwReal *)target->texCoords,
                                      target->rle.numDataElements * sizeof(RwTexCoords)) == NULL) {
                    return NULL;
                }
            }
        }

        if (RwStreamWriteReal(stream, (RwReal *)&target->boundingSphere, sizeof(RwSphere)) ==
            NULL) {
            return NULL;
        }
    }
    return stream;
}

/* geometry plugin stream size */
static RwInt32 DMorphGeometryStreamSize(const void *object, RwInt32 offset, RwInt32 size) {
    RpDMorphGeometry *dmorphGeometry = DMORPHGEOMETRY(object);
    RwInt32 streamSize = 0;

    if (dmorphGeometry != NULL) {
        RwUInt32 i;

        streamSize += sizeof(RwUInt32);
        for (i = 0; i < dmorphGeometry->numDMorphTargets; i++) {
            RpDMorphTarget *target = &dmorphGeometry->dmorphTargets[i];
            RwUInt32 flags = target->flags;

            streamSize += sizeof(RwUInt32);
            if (target->name != NULL) {
                streamSize += rwstrlen(target->name) + 1;
            }
            streamSize += 4 * sizeof(RwUInt32);
            streamSize += target->rle.numCodeElements;
            streamSize += target->rle.numDataElements * DMorphTargetVertexSize(flags);
            streamSize += sizeof(RwSphere);
        }
    }
    return streamSize;
}

/* Attaches the plugin to geometries */
RwBool _rpDMorphGeometryPluginAttach(void) {
    rpDMorphGeometryDataOffset =
        RpGeometryRegisterPlugin(sizeof(RpDMorphGeometry *), rpID_DMORPHPLUGIN, DMorphGeometryCtor,
                                 DMorphGeometryDtor, DMorphGeometryCopy);
    if (rpDMorphGeometryDataOffset < 0) {
        return FALSE;
    }
    return RpGeometryRegisterPluginStream(rpID_DMORPHPLUGIN, DMorphGeometryStreamRead,
                                          DMorphGeometryStreamWrite, DMorphGeometryStreamSize) >= 0;
}

/* Gives a geometry numDMorphTargets empty delta morph targets */
RpGeometry *RpDMorphGeometryCreateDMorphTargets(RpGeometry *geometry, RwUInt32 numDMorphTargets) {
    RpDMorphGeometry **plugin =
        RWPLUGINOFFSET(RpDMorphGeometry *, geometry, rpDMorphGeometryDataOffset);
    RwUInt32 size;
    RpDMorphTarget *targets;
    RpDMorphGeometry *dmorphGeometry;

    dmorphGeometry = *plugin = RwMalloc(sizeof(RpDMorphGeometry), rwMEMHINT_DMORPH);
    if (dmorphGeometry == NULL) {
        return NULL;
    }
    memset(dmorphGeometry, 0, sizeof(RpDMorphGeometry));
    dmorphGeometry->numDMorphTargets = numDMorphTargets;

    size = numDMorphTargets * (sizeof(RpDMorphTarget) + sizeof(RwReal));
    targets = RwMalloc(size, rwMEMHINT_DMORPH);
    if (targets == NULL) {
        RwFree(dmorphGeometry);
        return NULL;
    }
    memset(targets, 0, size);
    dmorphGeometry->dmorphTargets = targets;
    dmorphGeometry->values = (RwReal *)&targets[numDMorphTargets];
    return geometry;
}

/* Destroys the delta morph targets of a geometry */
RpGeometry *RpDMorphGeometryDestroyDMorphTargets(RpGeometry *geometry) {
    RpDMorphGeometry **plugin =
        RWPLUGINOFFSET(RpDMorphGeometry *, geometry, rpDMorphGeometryDataOffset);
    RpDMorphGeometry *dmorphGeometry = *plugin;
    RwUInt32 i;

    for (i = 0; i < dmorphGeometry->numDMorphTargets; i++) {
        RpDMorphGeometryRemoveDMorphTarget(geometry, i);
    }
    RwFree(dmorphGeometry->dmorphTargets);
    RwFree(dmorphGeometry);
    *plugin = NULL;
    return geometry;
}

/* Frees the name and data of a geometry's delta morph target index and clears it */
RpGeometry *RpDMorphGeometryRemoveDMorphTarget(RpGeometry *geometry, RwUInt32 index) {
    RpDMorphTarget *target = &DMORPHGEOMETRY(geometry)->dmorphTargets[index];

    if (target->name != NULL) {
        RwFree(target->name);
    }
    if (target->rle.code != NULL) {
        RwFree(target->rle.code);
    }
    if (target->rle.data != NULL) {
        RwFree(target->rle.data);
    }
    memset(target, 0, sizeof(RpDMorphTarget));
    return geometry;
}

/* The number of delta morph targets of a geometry */
RwUInt32 RpDMorphGeometryGetNumDMorphTargets(const RpGeometry *geometry) {
    RpDMorphGeometry *dmorphGeometry = DMORPHGEOMETRY(geometry);

    if (dmorphGeometry != NULL) {
        return dmorphGeometry->numDMorphTargets;
    }
    return 0;
}
