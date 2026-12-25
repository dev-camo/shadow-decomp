/* RenderWare GameCube world sector all-in-one pipeline: creating the pipeline, the default
 * lighting and instancing callbacks of world sectors, and the node that runs the callbacks. */
#include "rw/rpworld.h"

/* Creates a world sector all-in-one pipeline: one node that calls the given callbacks */
RxPipeline *_rpDlSectorPipelineCreate(RwUInt32 id, RwUInt32 type,
                                      RxGameCubeAllInOneCallBack instance,
                                      RxGameCubeAllInOneCallBack reinstance,
                                      RxGameCubeAllInOneCallBack lighting,
                                      RxGameCubeAllInOneCallBack render) {
    RxPipeline *pipe = RxPipelineCreate();
    RxPipeline *lpipe;
    RxNodeDefinition *nodeDfn;
    RxPipelineNode *node;

    pipe->pluginId = id;
    pipe->pluginData = type;
    lpipe = RxPipelineLock(pipe);
    nodeDfn = RxNodeDefinitionGetGameCubeWorldSectorAllInOne();
    lpipe = RxLockedPipeAddFragment(lpipe, NULL, nodeDfn, NULL);
    RxLockedPipeUnlock(lpipe);

    node = RxPipelineFindNodeByName(pipe, nodeDfn->name, NULL, NULL);
    _rxGameCubeAllInOneSetInstanceCallBack(node, instance);
    _rxGameCubeAllInOneSetReinstanceCallBack(node, reinstance);
    _rxGameCubeAllInOneSetLightingCallBack(node, lighting);
    RxGameCubeAllInOneSetRenderCallBack(node, render);
    return pipe;
}

/* Lights a world sector when the world is lit: by the world's directional and ambient lights
 * that light the world, then by each local light in the sector that lights the world. The ambient
 * colour is clamped to 1. */
void *_rxGCSectorDefaultLightingCallback(void *object, RxGameCubePipeData *pipeData) {
    RwUInt32 flags;

    pipeData->lightMask = 0;
    pipeData->ambientLightColor.red = 0.0f;
    pipeData->ambientLightColor.green = 0.0f;
    pipeData->ambientLightColor.blue = 0.0f;
    pipeData->ambientLightColor.alpha = 1.0f;
    pipeData->ambientLight = FALSE;
    pipeData->numLights = 0;

    flags = ((RpWorld *)RwEngineInstance->curWorld)->flags;
    if (flags & rpWORLDLIGHT) {
        RwLLLink *curLight;
        RwLLLink *endLight;
        RpWorldSector *sector = object;

        _rwGCLightsGlobalEnable(rpLIGHTLIGHTWORLD, pipeData);
        RwEngineInstance->lightFrame++;

        curLight = sector->lightsInWorldSector.link.next;
        endLight = &sector->lightsInWorldSector.link;
        while (curLight != endLight) {
            RpLight *light;
            RpLightTie *lightTie = (RpLightTie *)curLight;

            light = lightTie->light;
            if (light != NULL && (light->object.object.flags & rpLIGHTLIGHTWORLD)) {
                _rwGCLightsLocalEnable(lightTie->light, pipeData);
            }
            curLight = curLight->next;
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

/* Creates the instanced data of a world sector, owned by the sector */
void *_rxGCSectorDefaultInstanceCallback(void *object, RxGameCubePipeData *pipeData) {
    RpWorldSector *sector = object;
    RpWorld *world = RwEngineInstance->curWorld;

    if (world->flags & rpWORLDNATIVEINSTANCE) {
        if (_RwDlPreInstanceOptimize == 1) {
            pipeData->resEntry =
                _rwDlWorldSectorInstanceOptimized(world, sector, sector, &sector->repEntry);
        } else {
            pipeData->resEntry =
                _rwDlWorldSectorInstanceFast(world, sector, sector, &sector->repEntry);
        }
    } else {
        pipeData->resEntry = _rwDlWorldSectorInstanceFast(world, sector, sector, &sector->repEntry);
    }
    return object;
}

/* The world sector all-in-one node body: instances the sector, or reuses its existing instanced
 * data, then lights and renders it */
static RwBool _rxGCWorldSectorAllInOneNode(RxPipelineNode *self,
                                           const RxPipelineNodeParam *params) {
    RwUInt32 numMeshes;
    RwUInt32 numVerts;
    RpWorld *world;
    RpWorldSector *sector = params->dataParam;
    RpMeshHeader *meshHeader;
    RxGameCubeVertexBuffer *vbHeader;
    _rxGameCubeAllInOneNodeData *nodeData = self->privateData;
    RxGameCubePipeData pipeData;

    pipeData.nodeData = nodeData;
    world = RwEngineInstance->curWorld;
    if (!(world->flags & rpWORLDNATIVE)) {
        numVerts = sector->numVertices;
        if (numVerts == 0) {
            return TRUE;
        }
        meshHeader = sector->mesh;
        numMeshes = meshHeader->numMeshes;
        if (numMeshes == 0) {
            return TRUE;
        }

        pipeData.resEntry = sector->repEntry;
        pipeData.meshHeader = meshHeader;
        pipeData.flags = world->flags;

        /* instanced data of an older mesh is destroyed */
        if (pipeData.resEntry != NULL) {
            vbHeader = (RxGameCubeVertexBuffer *)(pipeData.resEntry + 1);
            if (vbHeader->serialNumber != meshHeader->serialNum) {
                RwResourcesFreeResEntry(pipeData.resEntry);
                pipeData.resEntry = NULL;
            }
        }

        if (pipeData.resEntry != NULL) {
            RwResourcesUseResEntry(pipeData.resEntry);
        } else if (!RXGAMECUBEALLINONECALL(nodeData->instanceCallback, sector, &pipeData)) {
            return FALSE;
        }
    } else {
        pipeData.resEntry = sector->repEntry;
        pipeData.meshHeader = sector->mesh;
        pipeData.flags = world->flags;
    }

    if (!RXGAMECUBEALLINONECALL(nodeData->lightingCallback, sector, &pipeData)) {
        return FALSE;
    }
    if (!RXGAMECUBEALLINONECALL(nodeData->renderCallback, sector, &pipeData)) {
        return FALSE;
    }
    return TRUE;
}

/* Installs the default callbacks in a new world sector all-in-one node; world sectors are not
 * reinstanced */
static RwBool _rxGCWorldSectorAllInOnePipelineInit(RxPipelineNode *node) {
    _rxGameCubeAllInOneNodeData *nodeData = node->privateData;

    nodeData->instanceCallback = _rxGCSectorDefaultInstanceCallback;
    nodeData->reinstanceCallback = NULL;
    nodeData->lightingCallback = _rxGCSectorDefaultLightingCallback;
    nodeData->renderCallback = _rxGCDefaultRenderCallback;
    return TRUE;
}

/* the node name, misspelt as in the original */
RwChar lbl_8056D910[] = "GamerCubeWorldSectorAllInOne.csl";

RxNodeDefinition *RxNodeDefinitionGetGameCubeWorldSectorAllInOne(void) {
    static RxNodeDefinition nodeGameCubeWorldSectorAllInOneCSL = {
        lbl_8056D910,
        {_rxGCWorldSectorAllInOneNode, NULL, NULL, _rxGCWorldSectorAllInOnePipelineInit, NULL, NULL,
         NULL},
        {0, NULL, NULL, 0, NULL},
        sizeof(_rxGameCubeAllInOneNodeData),
        rxNODEDEFCONST,
        0,
    };

    return &nodeGameCubeWorldSectorAllInOneCSL;
}
