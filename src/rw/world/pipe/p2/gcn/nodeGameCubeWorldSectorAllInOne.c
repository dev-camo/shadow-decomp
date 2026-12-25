/* RenderWare GameCube world sector all-in-one pipeline: creating the pipeline, the default
 * lighting and instancing callbacks of world sectors, and the node that runs the callbacks. */
#include "rw/rpworld.h"

/* Creates a world sector all-in-one pipeline: one node that calls the given callbacks */
RxPipeline *_rpDlSectorPipelineCreate(RwUInt32 id, RwUInt32 type, RpGameCubeSectorCallBack instance,
                                      RpGameCubeSectorCallBack reinstance,
                                      RpGameCubeSectorCallBack lighting,
                                      RpGameCubeSectorCallBack render) {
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
    _rxGameCubeAllInOneSetInstanceCallBack(node, (RxGameCubeAllInOneCallBack)instance);
    _rxGameCubeAllInOneSetReinstanceCallBack(node, (RxGameCubeAllInOneCallBack)reinstance);
    _rxGameCubeAllInOneSetLightingCallBack(node, (RxGameCubeAllInOneCallBack)lighting);
    RxGameCubeAllInOneSetRenderCallBack(node, (RxGameCubeAllInOneCallBack)render);
    return pipe;
}

/* Lights a world sector when the world is lit: by the world's directional and ambient lights
 * that light the world, then by each local light in the sector that lights the world. The ambient
 * colour is clamped to 1. */
RpWorldSector *_rxGCSectorDefaultLightingCallback(RpWorldSector *object,
                                                  RxGameCubePipeData *pipeData) {
    pipeData->lightMask = 0;
    pipeData->ambientLightColor.red = 0.0f;
    pipeData->ambientLightColor.green = 0.0f;
    pipeData->ambientLightColor.blue = 0.0f;
    pipeData->ambientLightColor.alpha = 1.0f;
    pipeData->ambientLight = FALSE;
    pipeData->numLights = 0;

    if (((RpWorld *)RwEngineInstance->curWorld)->flags & rpWORLDLIGHT) {
        RwLLLink *curLight;
        RwLLLink *endLight;

        _rwGCLightsGlobalEnable(rpLIGHTLIGHTWORLD, pipeData);
        RwEngineInstance->lightFrame++;

        endLight = &object->lightsInWorldSector.link;
        curLight = object->lightsInWorldSector.link.next;
        while (curLight != endLight) {
            RpLight *light = ((RpLightTie *)curLight)->light;

            if (light != NULL && (light->object.object.flags & rpLIGHTLIGHTWORLD)) {
                _rwGCLightsLocalEnable(light, pipeData);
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

/* Creates the instanced data of a world sector, owned by the sector. The sector is passed on as
 * the generic object the all-in-one callbacks receive. */
RpWorldSector *_rxGCSectorDefaultInstanceCallback(RpWorldSector *sector,
                                                  RxGameCubePipeData *pipeData) {
    void *object = sector;
    RpWorld *world = RwEngineInstance->curWorld;

    if (world->flags & rpWORLDNATIVEINSTANCE) {
        if (_RwDlPreInstanceOptimize == 1) {
            pipeData->resEntry = _rwDlWorldSectorInstanceOptimized(
                world, object, object, &((RpWorldSector *)object)->repEntry);
        } else {
            pipeData->resEntry = _rwDlWorldSectorInstanceFast(world, object, object,
                                                              &((RpWorldSector *)object)->repEntry);
        }
    } else {
        pipeData->resEntry = _rwDlWorldSectorInstanceFast(world, object, object,
                                                          &((RpWorldSector *)object)->repEntry);
    }
    return sector;
}

/* The world sector all-in-one node body: instances the sector, or reuses its existing instanced
 * data, then lights and renders it */
static RwBool _rxGCWorldSectorAllInOneNode(RxPipelineNode *self,
                                           const RxPipelineNodeParam *params) {
    RpWorldSector *sector = params->dataParam;
    _rxGameCubeAllInOneNodeData *nodeData = self->privateData;
    RpWorld *world;
    RxGameCubePipeData pipeData;

    pipeData.nodeData = nodeData;
    world = RwEngineInstance->curWorld;
    if (!(world->flags & rpWORLDNATIVE)) {
        RpMeshHeader *meshHeader;

        if (sector->numVertices == 0) {
            return TRUE;
        }
        meshHeader = sector->mesh;
        if (meshHeader->numMeshes == 0) {
            return TRUE;
        }

        pipeData.resEntry = sector->repEntry;
        pipeData.meshHeader = meshHeader;
        pipeData.flags = world->flags;

        /* instanced data of an older mesh is destroyed */
        if (pipeData.resEntry != NULL &&
            ((RxGameCubeVertexBuffer *)(pipeData.resEntry + 1))->serialNumber !=
                meshHeader->serialNum) {
            RwResourcesFreeResEntry(pipeData.resEntry);
            pipeData.resEntry = NULL;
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

    nodeData->instanceCallback = (RxGameCubeAllInOneCallBack)_rxGCSectorDefaultInstanceCallback;
    nodeData->reinstanceCallback = NULL;
    nodeData->lightingCallback = (RxGameCubeAllInOneCallBack)_rxGCSectorDefaultLightingCallback;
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
