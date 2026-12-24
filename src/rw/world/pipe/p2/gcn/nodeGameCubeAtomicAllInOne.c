/* RenderWare GameCube atomic all-in-one pipeline: creating the pipeline, the default lighting,
 * instancing and reinstancing callbacks of atomics, and the node that runs the callbacks. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <dolphin/os.h>

/* Creates an atomic all-in-one pipeline: one node that calls the given callbacks */
RxPipeline *_rpDlAtomicPipelineCreate(RwUInt32 pluginID, RwUInt32 pluginData,
                                      RpGameCubeInstanceCallBack instanceCallBack,
                                      RpGameCubeInstanceCallBack reinstanceCallBack,
                                      RpGameCubeLightingCallBack lightingCallBack,
                                      RpGameCubeRenderCallBack renderCallBack) {
    RxPipeline *pipeline = RxPipelineCreate();
    RxPipeline *lockedPipeline;
    RxNodeDefinition *nodeDef;
    RxPipelineNode *node;

    pipeline->pluginId = pluginID;
    pipeline->pluginData = pluginData;
    lockedPipeline = RxPipelineLock(pipeline);
    nodeDef = RxNodeDefinitionGetGameCubeAtomicAllInOne();
    lockedPipeline = RxLockedPipeAddFragment(lockedPipeline, NULL, nodeDef, NULL);
    RxLockedPipeUnlock(lockedPipeline);

    node = RxPipelineFindNodeByName(pipeline, nodeDef->name, NULL, NULL);
    _rxGameCubeAllInOneSetInstanceCallBack(node, (RxGameCubeAllInOneCallBack)instanceCallBack);
    _rxGameCubeAllInOneSetReinstanceCallBack(node, (RxGameCubeAllInOneCallBack)reinstanceCallBack);
    _rxGameCubeAllInOneSetLightingCallBack(node, lightingCallBack);
    RxGameCubeAllInOneSetRenderCallBack(node, (RxGameCubeAllInOneCallBack)renderCallBack);
    return pipeline;
}

/* Lights an atomic that is lit in a world: by the world's directional and ambient lights that
 * light atomics, then by each local light that lights atomics in the sectors the atomic is in and
 * whose range reaches the atomic's bounding sphere, once per light. The ambient colour is clamped
 * to 1. */
void *_rxGCAtomicDefaultLightingCallback(void *object, RxGameCubePipeData *renderMesh) {
    RpAtomic *atomic = object;
    RwUInt32 geometryFlags = atomic->geometry->flags;

    renderMesh->lightMask = 0;
    renderMesh->ambientLightColor.red = 0.0f;
    renderMesh->ambientLightColor.green = 0.0f;
    renderMesh->ambientLightColor.blue = 0.0f;
    renderMesh->ambientLightColor.alpha = 1.0f;
    renderMesh->ambientLight = FALSE;
    renderMesh->numLights = 0;

    if ((geometryFlags & rpGEOMETRYLIGHT) && RwEngineInstance->curWorld != NULL) {
        RwLLLink *lightEnd;
        RwLLLink *tieLink;
        RwLLLink *tieEnd;
        RwLLLink *lightLink;

        _rwGCLightsGlobalEnable(rpLIGHTLIGHTATOMICS, renderMesh);
        RwEngineInstance->lightFrame++;

        tieEnd = &atomic->llWorldSectorsInAtomic.link;
        tieLink = tieEnd->next;
        while (tieLink != tieEnd) {
            RpWorldSector *sector = TIEFROMATOMICLINK(tieLink)->worldSector;

            lightEnd = &sector->lightsInWorldSector.link;
            lightLink = lightEnd->next;

            while (lightLink != lightEnd) {
                RpLight *light = ((RpLightTie *)lightLink)->light;

                if (light != NULL && light->lightFrame != RwEngineInstance->lightFrame &&
                    (light->object.object.flags & rpLIGHTLIGHTATOMICS)) {
                    RwMatrix *ltm;
                    RwSphere *sphere;
                    RwV3d delta;
                    RwReal reach;

                    light->lightFrame = RwEngineInstance->lightFrame;
                    ltm = RwFrameGetLTM(light->object.object.parent);
                    sphere = RpAtomicGetWorldBoundingSphere(atomic);
                    delta.x = sphere->center.x - ltm->pos.x;
                    delta.y = sphere->center.y - ltm->pos.y;
                    delta.z = sphere->center.z - ltm->pos.z;
                    reach = sphere->radius + light->radius;
                    if (delta.x * delta.x + delta.y * delta.y + delta.z * delta.z < reach * reach) {
                        /* Matching workaround: the light is read from the tie again instead of
                         * passing `light`; with `light` _rxGCAtomicDefaultLightingCallback differs
                         * by one word. Revisit when the original form of the lighting loop is
                         * found. */
                        _rwGCLightsLocalEnable(((RpLightTie *)lightLink)->light, renderMesh);
                    }
                }
                lightLink = lightLink->next;
            }
            tieLink = tieLink->next;
        }
    }

    if (renderMesh->ambientLight) {
        if (renderMesh->ambientLightColor.red > 1.0f) {
            renderMesh->ambientLightColor.red = 1.0f;
        }
        if (renderMesh->ambientLightColor.green > 1.0f) {
            renderMesh->ambientLightColor.green = 1.0f;
        }
        if (renderMesh->ambientLightColor.blue > 1.0f) {
            renderMesh->ambientLightColor.blue = 1.0f;
        }
    }
    return object;
}

/* Writes the locked vertex streams of a geometry's first morph target into its instanced data, in
 * the order of the vertex descriptors: positions, normals, prelit colours, then texture
 * coordinates. The node data is not used. */
static void _rxGCDefaultReinstance(RpGeometry *geometry, RxGameCubeVertexBuffer *instance,
                                   struct _rxGameCubeAllInOneNodeData *nodeData) {
    RwUInt32 numVertices;
    RwUInt32 flags;
    RwUInt32 size;
    RwInt32 index;
    RwUInt16 locked;
    RpGameCubeVtxFmt *format;

    locked = geometry->lockedSinceLastInst;
    flags = geometry->flags | rpGEOMETRYPOSITIONS;
    index = 0;
    numVertices = geometry->numVertices;
    format = GAMECUBEVERTEXFORMAT(geometry);

    if (format == NULL) {
        format = _rpGameCubeVtxFmtGetDefault();
    }

    if (flags & rpGEOMETRYPOSITIONS) {
        if (locked & rpGEOMETRYLOCKVERTICES) {
            size = _rwGCNVtxFmtInstPos3D(instance->attr[0].array, geometry->morphTarget->verts,
                                         format->pos, geometry->numVertices,
                                         instance->attr[0].stride, NULL, 1 << format->posFrac);

            DCFlushRange(instance->attr[0].array, size);
        }
        index = 1;
    }
    if (flags & rpGEOMETRYNORMALS) {
        if (locked & rpGEOMETRYLOCKNORMALS) {
            size = _rwGCNVtxFmtInstNrm(instance->attr[index].array, geometry->morphTarget->normals,
                                       format->norm, geometry->numVertices,
                                       instance->attr[index].stride);
            DCFlushRange(instance->attr[index].array, size);
        }
        index++;
    }
    if (flags & rpGEOMETRYPRELIT) {
        if (locked & rpGEOMETRYLOCKPRELIGHT) {
            /* without a vertex format, the colours have alpha if any vertex is translucent */
            if (GAMECUBEVERTEXFORMAT(geometry) == NULL) {
                RwUInt32 i;

                instance->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
                for (i = 0; i < numVertices; i++) {
                    if (geometry->preLitLum[i].alpha < 0xFF) {
                        instance->flags |= rpGAMECUBEINSTANCEPRELITALPHA;
                        break;
                    }
                }
            } else if (format->preLight > rpRGBX8) {
                instance->flags |= rpGAMECUBEINSTANCEPRELITALPHA;
            } else {
                instance->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
            }

            size = _rwGCNVtxFmtInstClr(instance->attr[index].array, geometry->preLitLum,
                                       format->preLight, geometry->numVertices,
                                       instance->attr[index].stride);
            DCFlushRange(instance->attr[index].array, size);
        }
        index++;
    }
    if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        RwInt32 i;

        for (i = 0; i < geometry->numTexCoordSets; i++) {
            if ((rpGEOMETRYLOCKTEXCOORDS1 << i) & locked) {
                size =
                    _rwGCNVtxFmtInstTex(instance->attr[index].array, geometry->texCoords[i],
                                        format->texCoord[i], geometry->numVertices,
                                        instance->attr[index].stride, 1 << format->texCoordFrac[i]);
                DCFlushRange(instance->attr[index].array, size);
            }
            index++;
        }
    }
    GXInvalidateVtxCache();
}

/* Rewrites the instanced data of an atomic whose geometry was locked, and of an atomic with
 * several morph targets whose interpolation changed, once the GPU is done with it */
RpAtomic *_rxGCAtomicDefaultReinstanceCallback(RpAtomic *atomic, RxGameCubePipeData *renderMesh) {
    RpGeometry *geometry = atomic->geometry;
    RxGameCubeVertexBuffer *instance = (RxGameCubeVertexBuffer *)(renderMesh->resEntry + 1);

    if (geometry->lockedSinceLastInst != 0) {
        RPGAMECUBEWAITDRAWSYNC(instance->token);
        _rxGCDefaultReinstance(geometry, instance, renderMesh->nodeData);
        geometry->lockedSinceLastInst = 0;
    }
    if (geometry->numMorphTargets != 1 &&
        (atomic->interpolator.flags & rpINTERPOLATORDIRTYINSTANCE)) {
        RPGAMECUBEWAITDRAWSYNC(instance->token);
        _rxGCInstanceMorphUpdate(geometry, instance, &atomic->interpolator);
        atomic->interpolator.flags &= ~rpINTERPOLATORDIRTYINSTANCE;
    }
    return atomic;
}

/* Creates the instanced data of an atomic's geometry, owned by the atomic when it has several
 * morph targets */
void *_rxGCAtomicDefaultInstanceCallback(void *object, RxGameCubePipeData *renderMesh) {
    RpAtomic *atomic = object;
    RpGeometry *geometry = atomic->geometry;
    void *owner;
    RwResEntry **ownerRef;

    if (geometry->numMorphTargets != 1) {
        owner = atomic;
        ownerRef = &atomic->repEntry;
    } else {
        owner = geometry;
        ownerRef = &geometry->repEntry;
    }

    if (geometry->flags & rpGEOMETRYNATIVEINSTANCE) {
        if (_RwDlPreInstanceOptimize == 1) {
            renderMesh->resEntry = _rwDlGeometryInstanceOptimized(geometry, owner, ownerRef);
        } else {
            renderMesh->resEntry = _rwDlGeometryInstanceFast(geometry, owner, ownerRef);
        }
    } else {
        renderMesh->resEntry = _rwDlGeometryInstanceFast(geometry, owner, ownerRef);
    }
    geometry->lockedSinceLastInst = 0;
    return object;
}

/* The atomic all-in-one node body: instances the atomic's geometry, or reinstances and reuses its
 * existing instanced data, then lights and renders it */
static RwBool _rxGCAtomicAllInOneNode(RxPipelineNode *self, const RxPipelineNodeParam *params) {
    RpAtomic *atomic = params->dataParam;
    _rxGameCubeAllInOneNodeData *nodeData = self->privateData;
    RpGeometry *geometry;
    RxGameCubePipeData renderMesh;

    geometry = atomic->geometry;
    renderMesh.nodeData = nodeData;
    if (!(geometry->flags & rpGEOMETRYNATIVE)) {
        RpMeshHeader *meshHeader;
        /* the original tests the count as unsigned although the field is signed */
        RwUInt32 numVertices = geometry->numVertices;

        if (numVertices == 0) {
            return TRUE;
        }
        meshHeader = geometry->mesh;
        if (meshHeader->numMeshes == 0) {
            return TRUE;
        }

        if (geometry->numMorphTargets != 1) {
            renderMesh.resEntry = atomic->repEntry;
        } else {
            renderMesh.resEntry = geometry->repEntry;
        }
        renderMesh.meshHeader = geometry->mesh;
        renderMesh.flags = geometry->flags;

        /* instanced data of an older mesh is destroyed */
        if (renderMesh.resEntry != NULL &&
            ((RxGameCubeVertexBuffer *)(renderMesh.resEntry + 1))->serialNumber !=
                meshHeader->serialNum) {
            RwResourcesFreeResEntry(renderMesh.resEntry);
            renderMesh.resEntry = NULL;
        }

        if (renderMesh.resEntry != NULL) {
            if (!RXGAMECUBEALLINONECALL(nodeData->reinstanceCallback, atomic, &renderMesh)) {
                return FALSE;
            }
            RwResourcesUseResEntry(renderMesh.resEntry);
        } else {
            if (!RXGAMECUBEALLINONECALL(nodeData->instanceCallback, atomic, &renderMesh)) {
                return FALSE;
            }
            if (!RXGAMECUBEALLINONECALL(nodeData->reinstanceCallback, atomic, &renderMesh)) {
                return FALSE;
            }
        }
    } else {
        renderMesh.resEntry = geometry->repEntry;
        renderMesh.meshHeader = geometry->mesh;
        renderMesh.flags = geometry->flags;
        if (!RXGAMECUBEALLINONECALL(nodeData->reinstanceCallback, atomic, &renderMesh)) {
            return FALSE;
        }
    }

    if (!RXGAMECUBEALLINONECALL(nodeData->lightingCallback, atomic, &renderMesh)) {
        return FALSE;
    }
    if (!RXGAMECUBEALLINONECALL(nodeData->renderCallback, atomic, &renderMesh)) {
        return FALSE;
    }
    return TRUE;
}

/* Installs the default callbacks in a new atomic all-in-one node */
static RwBool _rxGCAtomicAllInOnePipelineInit(RxPipelineNode *self) {
    _rxGameCubeAllInOneNodeData *nodeData = self->privateData;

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
