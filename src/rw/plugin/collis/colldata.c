/* RenderWare collision plugin (plugin ID 0x11D): the plugin data that holds the collision tree of a
 * geometry or world sector, its stream callbacks, and the plugin registration. */
#include "rw/rpcollis.h"
#include "rw/rpworld.h"

/* the plugin's offsets and open count, defined from the highest address down (the compiler places
 * the last definition first) */
RwInt32 _rpCollisionWorldSectorDataOffset;
RwInt32 _rpCollisionGeometryDataOffset;
RwInt32 _rpCollisionAtomicRefOffset;
RwInt32 _rpCollisionGlobalRefOffset;
RwInt32 _rpCollisionNumInstances;

/* engine plugin constructor */
static void *CollisionOpen(void *instance, RwInt32 offset, RwInt32 size) {
    _rpCollisionNumInstances++;
    *RWPLUGINOFFSET(void *, RwEngineInstance, _rpCollisionGlobalRefOffset) = NULL;
    return instance;
}

/* engine plugin destructor */
static void *CollisionClose(void *instance, RwInt32 offset, RwInt32 size) {
    _rpCollisionNumInstances--;
    return instance;
}

/* object plugin destructor: frees the object's tree */
static void *CollisionDataDestructor(void *object, RwInt32 offset, RwInt32 size) {
    RpCollisionData *collData = RWPLUGINOFFSET(RpCollisionData, object, offset);

    if (collData->tree != NULL) {
        _rpCollTreeDestroy(collData->tree);
        collData->tree = NULL;
    }
    return object;
}

/* object plugin constructor */
static void *CollisionDataConstructor(void *object, RwInt32 offset, RwInt32 size) {
    RpCollisionData *collData = RWPLUGINOFFSET(RpCollisionData, object, offset);

    collData->tree = NULL;
    return object;
}

/* object plugin stream size */
static RwInt32 CollisionDataStreamGetSize(const void *object, RwInt32 offsetInObject,
                                          RwInt32 size) {
    const RpCollisionData *collData = RWPLUGINOFFSET(RpCollisionData, object, offsetInObject);
    RwUInt32 binarySize;

    if (collData->tree != NULL) {
        binarySize = _rpCollTreeStreamGetSize(collData->tree) + sizeof(RwInt32) + rwCHUNKHEADERSIZE;
    } else {
        binarySize = 0;
    }
    return binarySize;
}

/* object plugin stream write: the engine version, then the tree */
static RwStream *CollisionDataStreamWrite(RwStream *stream, RwInt32 length, const void *object,
                                          RwInt32 offset, RwInt32 size) {
    const RpCollisionData *collData = RWPLUGINOFFSET(RpCollisionData, object, offset);

    if (collData->tree != NULL) {
        RwUInt32 version = RwEngineGetVersion();

        if (RwStreamWriteInt32(stream, (RwInt32 *)&version, sizeof(version)) == NULL) {
            return NULL;
        }
        if (_rpCollTreeStreamWrite(collData->tree, stream) == NULL) {
            return NULL;
        }
    }
    return stream;
}

/* object plugin stream read: the version (new format) or the number of splits plus one (old format)
 * comes first */
static RwStream *CollisionDataStreamRead(RwStream *stream, RwInt32 length, void *object,
                                         RwInt32 offset, RwInt32 size) {
    RwUInt32 version;
    RpCollisionData *collData = RWPLUGINOFFSET(RpCollisionData, object, offset);

    if (RwStreamReadInt32(stream, (RwInt32 *)&version, sizeof(version)) == NULL) {
        return NULL;
    }
    if (version < 0x36001) {
        RwUInt32 numTriangles;
        RwUInt32 numSplits;
        RwBool failConv;
        RwBBox bbox;

        if (RwStreamReadInt32(stream, (RwInt32 *)&numTriangles, sizeof(numTriangles)) == NULL) {
            return NULL;
        }
        if (((RpGeometry *)object)->object.type == rpGEOMETRY) {
            RpMorphTarget *mt = ((RpGeometry *)object)->morphTarget;
            RwSphere *sph = &mt->boundingSphere;

            bbox.inf.x = sph->center.x - sph->radius;
            bbox.inf.y = sph->center.y - sph->radius;
            bbox.inf.z = sph->center.z - sph->radius;
            bbox.sup.x = sph->center.x + sph->radius;
            bbox.sup.y = sph->center.y + sph->radius;
            bbox.sup.z = sph->center.z + sph->radius;
        } else {
            bbox = ((RpWorldSector *)object)->tightBoundingBox;
        }
        numSplits = version - 1;
        failConv = FALSE;
        collData->tree =
            _rpCollTreeStreamReadPre36001(stream, numTriangles, numSplits, &bbox, &failConv);
        if (failConv) {
            return stream;
        }
    } else {
        if (!RwStreamFindChunk(stream, rwID_COLLTREE, NULL, NULL)) {
            return NULL;
        }
        collData->tree = _rpCollTreeStreamRead(stream);
    }
    if (collData->tree != NULL) {
        return stream;
    }
    return NULL;
}

/* Attaches the plugin to geometries: the extension and its stream callbacks.
 * The compiler expanded this function and the next one in RpCollisionPluginAttach. A debug build of
 * another GameCube game with this version of the library has both as functions of their own, with
 * these names. */
static inline RwBool CollisionGeometryPluginAttach(void) {
    RwBool result;
    RwInt32 offset;

    offset = RpGeometryRegisterPlugin(sizeof(RpCollisionData), rpID_COLLISPLUGIN,
                                      CollisionDataConstructor, CollisionDataDestructor, NULL);
    _rpCollisionGeometryDataOffset = offset;
    result = offset >= 0;
    if (result) {
        offset =
            RpGeometryRegisterPluginStream(rpID_COLLISPLUGIN, CollisionDataStreamRead,
                                           CollisionDataStreamWrite, CollisionDataStreamGetSize);
        result = offset >= 0;
    }
    return result;
}

/* Attaches the plugin to world sectors in the same way */
static inline RwBool CollisionWorldSectorPluginAttach(void) {
    RwBool result;
    RwInt32 offset;

    offset = RpWorldSectorRegisterPlugin(sizeof(RpCollisionData), rpID_COLLISPLUGIN,
                                         CollisionDataConstructor, CollisionDataDestructor, NULL);
    _rpCollisionWorldSectorDataOffset = offset;
    result = offset >= 0;
    if (result) {
        offset =
            RpWorldSectorRegisterPluginStream(rpID_COLLISPLUGIN, CollisionDataStreamRead,
                                              CollisionDataStreamWrite, CollisionDataStreamGetSize);
        result = offset >= 0;
    }
    return result;
}

/* atomic plugin constructor */
static void *CollisionAtomicInit(void *object, RwInt32 offset, RwInt32 size) {
    *RWPLUGINOFFSET(void *, object, _rpCollisionAtomicRefOffset) = NULL;
    return object;
}

RwBool RpCollisionPluginAttach(void) {
    RwBool result;

    _rpCollisionGlobalRefOffset =
        RwEngineRegisterPlugin(sizeof(void *), rpID_COLLISPLUGIN, CollisionOpen, CollisionClose);
    result = _rpCollisionGlobalRefOffset > 0;
    if (result) {
        _rpCollisionAtomicRefOffset = RpAtomicRegisterPlugin(sizeof(void *), rpID_COLLISPLUGIN,
                                                             CollisionAtomicInit, NULL, NULL);
        result = _rpCollisionAtomicRefOffset > 0 && CollisionWorldSectorPluginAttach() &&
                 CollisionGeometryPluginAttach();
    }
    return result;
}
