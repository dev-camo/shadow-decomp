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
void *_rxGCAtomicDefaultLightingCallback(void *object, RpGameCubeRenderMesh *renderMesh) {
    RpAtomic *atomic = object;
    RwUInt32 geometryFlags = atomic->geometry->flags;

    renderMesh->lightMask = 0;
    renderMesh->ambientColor.red = 0.0f;
    renderMesh->ambientColor.green = 0.0f;
    renderMesh->ambientColor.blue = 0.0f;
    renderMesh->ambientColor.alpha = 1.0f;
    renderMesh->hasAmbient = FALSE;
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
                    (light->object.flags & rpLIGHTLIGHTATOMICS)) {
                    RwMatrix *ltm;
                    RwSphere *sphere;
                    RwV3d delta;
                    RwReal reach;

                    light->lightFrame = RwEngineInstance->lightFrame;
                    ltm = RwFrameGetLTM(light->object.parent);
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

    if (renderMesh->hasAmbient) {
        if (renderMesh->ambientColor.red > 1.0f) {
            renderMesh->ambientColor.red = 1.0f;
        }
        if (renderMesh->ambientColor.green > 1.0f) {
            renderMesh->ambientColor.green = 1.0f;
        }
        if (renderMesh->ambientColor.blue > 1.0f) {
            renderMesh->ambientColor.blue = 1.0f;
        }
    }
    return object;
}

/* Writes the locked vertex streams of a geometry's first morph target into its instanced data, in
 * the order of the vertex descriptors: positions, normals, prelit colours, then texture
 * coordinates. The node data is not used. */
static void _rxGCDefaultReinstance(RpGeometry *geometry, RpGameCubeInstanceData *instance,
                                   struct RxGameCubeAllInOneData *nodeData) {
    RwUInt32 numVertices;
    RwUInt32 flags;
    RwUInt32 size;
    RwInt32 index;
    RwUInt16 locked;
    RpGameCubeVertexFormat *format;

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
            size = _rwGCNVtxFmtInstPos3D(
                instance->vertexDescriptors[0].data, geometry->morphTarget->verts, format->posType,
                geometry->numVertices, instance->vertexDescriptors[0].stride, NULL,
                1 << format->posFrac);

            DCFlushRange(instance->vertexDescriptors[0].data, size);
        }
        index = 1;
    }
    if (flags & rpGEOMETRYNORMALS) {
        if (locked & rpGEOMETRYLOCKNORMALS) {
            size = _rwGCNVtxFmtInstNrm(instance->vertexDescriptors[index].data,
                                       geometry->morphTarget->normals, format->normalType,
                                       geometry->numVertices,
                                       instance->vertexDescriptors[index].stride);
            DCFlushRange(instance->vertexDescriptors[index].data, size);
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
            } else if (format->colorType > GX_RGBX8) {
                instance->flags |= rpGAMECUBEINSTANCEPRELITALPHA;
            } else {
                instance->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
            }

            size = _rwGCNVtxFmtInstClr(instance->vertexDescriptors[index].data, geometry->preLitLum,
                                       format->colorType, geometry->numVertices,
                                       instance->vertexDescriptors[index].stride);
            DCFlushRange(instance->vertexDescriptors[index].data, size);
        }
        index++;
    }
    if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        RwInt32 i;

        for (i = 0; i < geometry->numTexCoordSets; i++) {
            if ((rpGEOMETRYLOCKTEXCOORDS1 << i) & locked) {
                size = _rwGCNVtxFmtInstTex(
                    instance->vertexDescriptors[index].data, geometry->texCoords[i],
                    format->texCoordType[i], geometry->numVertices,
                    instance->vertexDescriptors[index].stride, 1 << format->texCoordFrac[i]);
                DCFlushRange(instance->vertexDescriptors[index].data, size);
            }
            index++;
        }
    }
    GXInvalidateVtxCache();
}

/* Rewrites the instanced data of an atomic whose geometry was locked, and of an atomic with
 * several morph targets whose interpolation changed, once the GPU is done with it */
RpAtomic *_rxGCAtomicDefaultReinstanceCallback(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh) {
    RpGeometry *geometry = atomic->geometry;
    RpGameCubeInstanceData *instance = (RpGameCubeInstanceData *)(renderMesh->repEntry + 1);

    if (geometry->lockedSinceLastInst != 0) {
        RPGAMECUBEWAITDRAWSYNC(instance->syncToken);
        _rxGCDefaultReinstance(geometry, instance, renderMesh->nodeData);
        geometry->lockedSinceLastInst = 0;
    }
    if (geometry->numMorphTargets != 1 &&
        (atomic->interpolator.flags & rpINTERPOLATORDIRTYINSTANCE)) {
        RPGAMECUBEWAITDRAWSYNC(instance->syncToken);
        _rxGCInstanceMorphUpdate(geometry, instance, &atomic->interpolator);
        atomic->interpolator.flags &= ~rpINTERPOLATORDIRTYINSTANCE;
    }
    return atomic;
}

/* Creates the instanced data of an atomic's geometry, owned by the atomic when it has several
 * morph targets */
void *_rxGCAtomicDefaultInstanceCallback(void *object, RpGameCubeRenderMesh *renderMesh) {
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
            renderMesh->repEntry = _rwDlGeometryInstanceOptimized(geometry, owner, ownerRef);
        } else {
            renderMesh->repEntry = _rwDlGeometryInstanceFast(geometry, owner, ownerRef);
        }
    } else {
        renderMesh->repEntry = _rwDlGeometryInstanceFast(geometry, owner, ownerRef);
    }
    geometry->lockedSinceLastInst = 0;
    return object;
}

/* The atomic all-in-one node body: instances the atomic's geometry, or reinstances and reuses its
 * existing instanced data, then lights and renders it */
static RwBool _rxGCAtomicAllInOneNode(RxPipelineNode *self, const RxPipelineNodeParam *params) {
    RpAtomic *atomic = params->dataParam;
    RxGameCubeAllInOneData *nodeData = self->privateData;
    RpGeometry *geometry;
    RpGameCubeRenderMesh renderMesh;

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
            renderMesh.repEntry = atomic->repEntry;
        } else {
            renderMesh.repEntry = geometry->repEntry;
        }
        renderMesh.meshHeader = geometry->mesh;
        renderMesh.geometryFlags = geometry->flags;

        /* instanced data of an older mesh is destroyed */
        if (renderMesh.repEntry != NULL &&
            ((RpGameCubeInstanceData *)(renderMesh.repEntry + 1))->serialNum !=
                meshHeader->serialNum) {
            RwResourcesFreeResEntry(renderMesh.repEntry);
            renderMesh.repEntry = NULL;
        }

        if (renderMesh.repEntry != NULL) {
            if (!RXGAMECUBEALLINONECALL(nodeData->reinstanceCallBack, atomic, &renderMesh)) {
                return FALSE;
            }
            RwResourcesUseResEntry(renderMesh.repEntry);
        } else {
            if (!RXGAMECUBEALLINONECALL(nodeData->instanceCallBack, atomic, &renderMesh)) {
                return FALSE;
            }
            if (!RXGAMECUBEALLINONECALL(nodeData->reinstanceCallBack, atomic, &renderMesh)) {
                return FALSE;
            }
        }
    } else {
        renderMesh.repEntry = geometry->repEntry;
        renderMesh.meshHeader = geometry->mesh;
        renderMesh.geometryFlags = geometry->flags;
        if (!RXGAMECUBEALLINONECALL(nodeData->reinstanceCallBack, atomic, &renderMesh)) {
            return FALSE;
        }
    }

    if (!RXGAMECUBEALLINONECALL(nodeData->lightingCallBack, atomic, &renderMesh)) {
        return FALSE;
    }
    if (!RXGAMECUBEALLINONECALL(nodeData->renderCallBack, atomic, &renderMesh)) {
        return FALSE;
    }
    return TRUE;
}

/* Installs the default callbacks in a new atomic all-in-one node */
static RwBool _rxGCAtomicAllInOnePipelineInit(RxPipelineNode *self) {
    RxGameCubeAllInOneData *nodeData = self->privateData;

    nodeData->instanceCallBack = _rxGCAtomicDefaultInstanceCallback;
    nodeData->reinstanceCallBack = (RxGameCubeAllInOneCallBack)_rxGCAtomicDefaultReinstanceCallback;
    nodeData->lightingCallBack = _rxGCAtomicDefaultLightingCallback;
    nodeData->renderCallBack = _rxGCDefaultRenderCallback;
    return TRUE;
}

RwChar lbl_8056D8B0[] = "GameCubeAtomicAllInOne.csl";

RxNodeDefinition *RxNodeDefinitionGetGameCubeAtomicAllInOne(void) {
    static RxNodeDefinition nodeGameCubeAtomicAllInOneCSL = {
        lbl_8056D8B0,
        {_rxGCAtomicAllInOneNode, NULL, NULL, _rxGCAtomicAllInOnePipelineInit, NULL, NULL, NULL},
        {0, NULL, NULL, 0, NULL},
        sizeof(RxGameCubeAllInOneData),
        rxNODEDEFCONST,
        0,
    };

    return &nodeGameCubeAtomicAllInOneCSL;
}
