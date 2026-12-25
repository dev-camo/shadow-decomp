/* RenderWare GameCube atomic all-in-one pipeline: creating the pipeline, the default lighting,
 * instancing and reinstancing callbacks of atomics, and the node that runs the callbacks. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <dolphin/os.h>

/* Creates an atomic all-in-one pipeline: one node that calls the given callbacks */
RxPipeline *_rpDlAtomicPipelineCreate(RwUInt32 id, RwUInt32 type,
                                      RpGameCubeInstanceCallBack instance,
                                      RpGameCubeInstanceCallBack reinstance,
                                      RpGameCubeLightingCallBack lighting,
                                      RpGameCubeRenderCallBack render) {
    RxPipeline *pipe = RxPipelineCreate();
    RxPipeline *lpipe;
    RxNodeDefinition *nodeDfn;
    RxPipelineNode *node;

    pipe->pluginId = id;
    pipe->pluginData = type;
    lpipe = RxPipelineLock(pipe);
    nodeDfn = RxNodeDefinitionGetGameCubeAtomicAllInOne();
    lpipe = RxLockedPipeAddFragment(lpipe, NULL, nodeDfn, NULL);
    RxLockedPipeUnlock(lpipe);

    node = RxPipelineFindNodeByName(pipe, nodeDfn->name, NULL, NULL);
    _rxGameCubeAllInOneSetInstanceCallBack(node, (RxGameCubeAllInOneCallBack)instance);
    _rxGameCubeAllInOneSetReinstanceCallBack(node, (RxGameCubeAllInOneCallBack)reinstance);
    _rxGameCubeAllInOneSetLightingCallBack(node, lighting);
    RxGameCubeAllInOneSetRenderCallBack(node, (RxGameCubeAllInOneCallBack)render);
    return pipe;
}

/* Lights an atomic that is lit in a world: by the world's directional and ambient lights that
 * light atomics, then by each local light that lights atomics in the sectors the atomic is in and
 * whose range reaches the atomic's bounding sphere, once per light. The ambient colour is clamped
 * to 1. */
void *_rxGCAtomicDefaultLightingCallback(void *object, RxGameCubePipeData *pipeData) {
    RpAtomic *atomic = object;
    RwUInt32 geometryFlags = atomic->geometry->flags;

    pipeData->lightMask = 0;
    pipeData->ambientLightColor.red = 0.0f;
    pipeData->ambientLightColor.green = 0.0f;
    pipeData->ambientLightColor.blue = 0.0f;
    pipeData->ambientLightColor.alpha = 1.0f;
    pipeData->ambientLight = FALSE;
    pipeData->numLights = 0;

    if ((geometryFlags & rpGEOMETRYLIGHT) && RwEngineInstance->curWorld != NULL) {
        RwLLLink *endLight;
        RwLLLink *cur;
        RwLLLink *end;
        RwLLLink *curLight;

        _rwGCLightsGlobalEnable(rpLIGHTLIGHTATOMICS, pipeData);
        RwEngineInstance->lightFrame++;

        end = &atomic->llWorldSectorsInAtomic.link;
        cur = end->next;
        while (cur != end) {
            RpWorldSector *sector = TIEFROMATOMICLINK(cur)->worldSector;

            endLight = &sector->lightsInWorldSector.link;
            curLight = endLight->next;

            while (curLight != endLight) {
                RpLight *theLight = ((RpLightTie *)curLight)->light;

                if (theLight != NULL && theLight->lightFrame != RwEngineInstance->lightFrame &&
                    (theLight->object.object.flags & rpLIGHTLIGHTATOMICS)) {
                    RwMatrix *ltm;
                    RwSphere *sphere;
                    RwV3d distanceVector;
                    RwReal distanceCollision;

                    theLight->lightFrame = RwEngineInstance->lightFrame;
                    ltm = RwFrameGetLTM(theLight->object.object.parent);
                    sphere = RpAtomicGetWorldBoundingSphere(atomic);
                    distanceVector.x = sphere->center.x - ltm->pos.x;
                    distanceVector.y = sphere->center.y - ltm->pos.y;
                    distanceVector.z = sphere->center.z - ltm->pos.z;
                    distanceCollision = sphere->radius + theLight->radius;
                    if (distanceVector.x * distanceVector.x + distanceVector.y * distanceVector.y +
                            distanceVector.z * distanceVector.z <
                        distanceCollision * distanceCollision) {
                        /* Matching workaround: the light is read from the tie again instead of
                         * passing `light`; with `light` _rxGCAtomicDefaultLightingCallback differs
                         * by one word. Revisit when the original form of the lighting loop is
                         * found. */
                        _rwGCLightsLocalEnable(((RpLightTie *)curLight)->light, pipeData);
                    }
                }
                curLight = curLight->next;
            }
            cur = cur->next;
        }
    }

    if (pipeData->ambientLight) {
        if (pipeData->ambientLightColor.red > 1.0f) {
            pipeData->ambientLightColor.red = 1.0f;
        }
        if (pipeData->ambientLightColor.green > 1.0f) {
            pipeData->ambientLightColor.green = 1.0f;
        }
        if (pipeData->ambientLightColor.blue > 1.0f) {
            pipeData->ambientLightColor.blue = 1.0f;
        }
    }
    return object;
}

/* Writes the locked vertex streams of a geometry's first morph target into its instanced data, in
 * the order of the vertex descriptors: positions, normals, prelit colours, then texture
 * coordinates. The node data is not used. */
static void _rxGCDefaultReinstance(RpGeometry *geometry, RxGameCubeVertexBuffer *vbHeader,
                                   struct _rxGameCubeAllInOneNodeData *nodeData) {
    RwUInt32 numVerts;
    RwUInt32 geomFlags;
    RwUInt32 size;
    RwInt32 index;
    RwUInt16 lockedFlags;
    RpGameCubeVtxFmt *vtxFmt;

    lockedFlags = geometry->lockedSinceLastInst;
    geomFlags = geometry->flags | rpGEOMETRYPOSITIONS;
    index = 0;
    numVerts = geometry->numVertices;
    vtxFmt = GAMECUBEVERTEXFORMAT(geometry);

    if (vtxFmt == NULL) {
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
    }

    if (geomFlags & rpGEOMETRYPOSITIONS) {
        if (lockedFlags & rpGEOMETRYLOCKVERTICES) {
            size = _rwGCNVtxFmtInstPos3D(vbHeader->attr[0].array, geometry->morphTarget->verts,
                                         vtxFmt->pos, geometry->numVertices,
                                         vbHeader->attr[0].stride, NULL, 1 << vtxFmt->posFrac);

            DCFlushRange(vbHeader->attr[0].array, size);
        }
        index = 1;
    }
    if (geomFlags & rpGEOMETRYNORMALS) {
        if (lockedFlags & rpGEOMETRYLOCKNORMALS) {
            size = _rwGCNVtxFmtInstNrm(vbHeader->attr[index].array, geometry->morphTarget->normals,
                                       vtxFmt->norm, geometry->numVertices,
                                       vbHeader->attr[index].stride);
            DCFlushRange(vbHeader->attr[index].array, size);
        }
        index++;
    }
    if (geomFlags & rpGEOMETRYPRELIT) {
        if (lockedFlags & rpGEOMETRYLOCKPRELIGHT) {
            /* without a vertex format, the colours have alpha if any vertex is translucent */
            if (GAMECUBEVERTEXFORMAT(geometry) == NULL) {
                RwUInt32 i;

                vbHeader->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
                for (i = 0; i < numVerts; i++) {
                    if (geometry->preLitLum[i].alpha < 0xFF) {
                        vbHeader->flags |= rpGAMECUBEINSTANCEPRELITALPHA;
                        break;
                    }
                }
            } else if (vtxFmt->preLight > rpRGBX8) {
                vbHeader->flags |= rpGAMECUBEINSTANCEPRELITALPHA;
            } else {
                vbHeader->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
            }

            size = _rwGCNVtxFmtInstClr(vbHeader->attr[index].array, geometry->preLitLum,
                                       vtxFmt->preLight, geometry->numVertices,
                                       vbHeader->attr[index].stride);
            DCFlushRange(vbHeader->attr[index].array, size);
        }
        index++;
    }
    if (geomFlags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        RwInt32 i;

        for (i = 0; i < geometry->numTexCoordSets; i++) {
            if ((rpGEOMETRYLOCKTEXCOORDS1 << i) & lockedFlags) {
                size =
                    _rwGCNVtxFmtInstTex(vbHeader->attr[index].array, geometry->texCoords[i],
                                        vtxFmt->texCoord[i], geometry->numVertices,
                                        vbHeader->attr[index].stride, 1 << vtxFmt->texCoordFrac[i]);
                DCFlushRange(vbHeader->attr[index].array, size);
            }
            index++;
        }
    }
    GXInvalidateVtxCache();
}

/* Rewrites the instanced data of an atomic whose geometry was locked, and of an atomic with
 * several morph targets whose interpolation changed, once the GPU is done with it */
RpAtomic *_rxGCAtomicDefaultReinstanceCallback(RpAtomic *object, RxGameCubePipeData *pipeData) {
    RpGeometry *geometry = object->geometry;
    RxGameCubeVertexBuffer *vbHeader = (RxGameCubeVertexBuffer *)(pipeData->resEntry + 1);

    if (geometry->lockedSinceLastInst != 0) {
        RPGAMECUBEWAITDRAWSYNC(vbHeader->token);
        _rxGCDefaultReinstance(geometry, vbHeader, pipeData->nodeData);
        geometry->lockedSinceLastInst = 0;
    }
    if (geometry->numMorphTargets != 1 &&
        (object->interpolator.flags & rpINTERPOLATORDIRTYINSTANCE)) {
        RPGAMECUBEWAITDRAWSYNC(vbHeader->token);
        _rxGCInstanceMorphUpdate(geometry, vbHeader, &object->interpolator);
        object->interpolator.flags &= ~rpINTERPOLATORDIRTYINSTANCE;
    }
    return object;
}

/* Creates the instanced data of an atomic's geometry, owned by the atomic when it has several
 * morph targets */
void *_rxGCAtomicDefaultInstanceCallback(void *object, RxGameCubePipeData *pipeData) {
    void *owner;
    RpAtomic *atomic = object;
    RpGeometry *geometry = atomic->geometry;
    RwResEntry **resEntryOwner;

    if (geometry->numMorphTargets != 1) {
        owner = atomic;
        resEntryOwner = &atomic->repEntry;
    } else {
        owner = geometry;
        resEntryOwner = &geometry->repEntry;
    }

    if (geometry->flags & rpGEOMETRYNATIVEINSTANCE) {
        if (_RwDlPreInstanceOptimize == 1) {
            pipeData->resEntry = _rwDlGeometryInstanceOptimized(geometry, owner, resEntryOwner);
        } else {
            pipeData->resEntry = _rwDlGeometryInstanceFast(geometry, owner, resEntryOwner);
        }
    } else {
        pipeData->resEntry = _rwDlGeometryInstanceFast(geometry, owner, resEntryOwner);
    }
    geometry->lockedSinceLastInst = 0;
    return object;
}

/* The atomic all-in-one node body: instances the atomic's geometry, or reinstances and reuses its
 * existing instanced data, then lights and renders it */
static RwBool _rxGCAtomicAllInOneNode(RxPipelineNode *self, const RxPipelineNodeParam *params) {
    RpAtomic *atomic = params->dataParam;
    RpGeometry *geometry;
    RpMeshHeader *meshHeader;
    RwUInt32 numVerts;
    RxGameCubePipeData pipeData;
    _rxGameCubeAllInOneNodeData *nodeData = self->privateData;

    geometry = atomic->geometry;
    pipeData.nodeData = nodeData;
    if (!(geometry->flags & rpGEOMETRYNATIVE)) {
        /* the original tests the count as unsigned although the field is signed */
        numVerts = geometry->numVertices;
        if (numVerts == 0) {
            return TRUE;
        }
        meshHeader = geometry->mesh;
        if (meshHeader->numMeshes == 0) {
            return TRUE;
        }

        if (geometry->numMorphTargets != 1) {
            pipeData.resEntry = atomic->repEntry;
        } else {
            pipeData.resEntry = geometry->repEntry;
        }
        pipeData.meshHeader = geometry->mesh;
        pipeData.flags = geometry->flags;

        /* instanced data of an older mesh is destroyed */
        if (pipeData.resEntry != NULL &&
            ((RxGameCubeVertexBuffer *)(pipeData.resEntry + 1))->serialNumber !=
                meshHeader->serialNum) {
            RwResourcesFreeResEntry(pipeData.resEntry);
            pipeData.resEntry = NULL;
        }

        if (pipeData.resEntry != NULL) {
            if (!RXGAMECUBEALLINONECALL(nodeData->reinstanceCallback, atomic, &pipeData)) {
                return FALSE;
            }
            RwResourcesUseResEntry(pipeData.resEntry);
        } else {
            if (!RXGAMECUBEALLINONECALL(nodeData->instanceCallback, atomic, &pipeData)) {
                return FALSE;
            }
            if (!RXGAMECUBEALLINONECALL(nodeData->reinstanceCallback, atomic, &pipeData)) {
                return FALSE;
            }
        }
    } else {
        pipeData.resEntry = geometry->repEntry;
        pipeData.meshHeader = geometry->mesh;
        pipeData.flags = geometry->flags;
        if (!RXGAMECUBEALLINONECALL(nodeData->reinstanceCallback, atomic, &pipeData)) {
            return FALSE;
        }
    }

    if (!RXGAMECUBEALLINONECALL(nodeData->lightingCallback, atomic, &pipeData)) {
        return FALSE;
    }
    if (!RXGAMECUBEALLINONECALL(nodeData->renderCallback, atomic, &pipeData)) {
        return FALSE;
    }
    return TRUE;
}

/* Installs the default callbacks in a new atomic all-in-one node */
static RwBool _rxGCAtomicAllInOnePipelineInit(RxPipelineNode *node) {
    _rxGameCubeAllInOneNodeData *nodeData = node->privateData;

    nodeData->instanceCallback = _rxGCAtomicDefaultInstanceCallback;
    nodeData->reinstanceCallback = (RxGameCubeAllInOneCallBack)_rxGCAtomicDefaultReinstanceCallback;
    nodeData->lightingCallback = _rxGCAtomicDefaultLightingCallback;
    nodeData->renderCallback = _rxGCDefaultRenderCallback;
    return TRUE;
}

RwChar lbl_8056D8B0[] = "GameCubeAtomicAllInOne.csl";

RxNodeDefinition *RxNodeDefinitionGetGameCubeAtomicAllInOne(void) {
    static RxNodeDefinition nodeGameCubeAtomicAllInOneCSL = {
        lbl_8056D8B0,
        {_rxGCAtomicAllInOneNode, NULL, NULL, _rxGCAtomicAllInOnePipelineInit, NULL, NULL, NULL},
        {0, NULL, NULL, 0, NULL},
        sizeof(_rxGameCubeAllInOneNodeData),
        rxNODEDEFCONST,
        0,
    };

    return &nodeGameCubeAtomicAllInOneCSL;
}
