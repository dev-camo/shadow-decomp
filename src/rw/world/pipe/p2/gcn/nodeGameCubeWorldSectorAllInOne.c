/* RenderWare GameCube world sector all-in-one pipeline: creating the pipeline, the default
 * lighting and instancing callbacks of world sectors, and the node that runs the callbacks. */
#include "rw/rpworld.h"

/* Creates a world sector all-in-one pipeline: one node that calls the given callbacks */
RxPipeline *_rpDlSectorPipelineCreate(RwUInt32 pluginID, RwUInt32 pluginData,
                                      RpGameCubeSectorCallBack instanceCallBack,
                                      RpGameCubeSectorCallBack reinstanceCallBack,
                                      RpGameCubeSectorCallBack lightingCallBack,
                                      RpGameCubeSectorCallBack renderCallBack) {
    RxPipeline *pipeline = RxPipelineCreate();
    RxPipeline *lockedPipeline;
    RxNodeDefinition *nodeDef;
    RxPipelineNode *node;

    pipeline->pluginId = pluginID;
    pipeline->pluginData = pluginData;
    lockedPipeline = RxPipelineLock(pipeline);
    nodeDef = RxNodeDefinitionGetGameCubeWorldSectorAllInOne();
    lockedPipeline = RxLockedPipeAddFragment(lockedPipeline, NULL, nodeDef, NULL);
    RxLockedPipeUnlock(lockedPipeline);

    node = RxPipelineFindNodeByName(pipeline, nodeDef->name, NULL, NULL);
    _rxGameCubeAllInOneSetInstanceCallBack(node, (RxGameCubeAllInOneCallBack)instanceCallBack);
    _rxGameCubeAllInOneSetReinstanceCallBack(node, (RxGameCubeAllInOneCallBack)reinstanceCallBack);
    _rxGameCubeAllInOneSetLightingCallBack(node, (RxGameCubeAllInOneCallBack)lightingCallBack);
    RxGameCubeAllInOneSetRenderCallBack(node, (RxGameCubeAllInOneCallBack)renderCallBack);
    return pipeline;
}

/* Lights a world sector when the world is lit: by the world's directional and ambient lights
 * that light the world, then by each local light in the sector that lights the world. The ambient
 * colour is clamped to 1. */
RpWorldSector *_rxGCSectorDefaultLightingCallback(RpWorldSector *sector,
                                                  RxGameCubePipeData *renderMesh) {
    renderMesh->lightMask = 0;
    renderMesh->ambientLightColor.red = 0.0f;
    renderMesh->ambientLightColor.green = 0.0f;
    renderMesh->ambientLightColor.blue = 0.0f;
    renderMesh->ambientLightColor.alpha = 1.0f;
    renderMesh->ambientLight = FALSE;
    renderMesh->numLights = 0;

    if (((RpWorld *)RwEngineInstance->curWorld)->flags & rpWORLDLIGHT) {
        RwLLLink *link;
        RwLLLink *end;

        _rwGCLightsGlobalEnable(rpLIGHTLIGHTWORLD, renderMesh);
        RwEngineInstance->lightFrame++;

        end = &sector->lightsInWorldSector.link;
        link = sector->lightsInWorldSector.link.next;
        while (link != end) {
            RpLight *light = ((RpLightTie *)link)->light;

            if (light != NULL && (light->object.object.flags & rpLIGHTLIGHTWORLD)) {
                _rwGCLightsLocalEnable(light, renderMesh);
            }
            link = link->next;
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
    return sector;
}

/* Creates the instanced data of a world sector, owned by the sector. The sector is passed on as
 * the generic object the all-in-one callbacks receive. */
RpWorldSector *_rxGCSectorDefaultInstanceCallback(RpWorldSector *sector,
                                                  RxGameCubePipeData *renderMesh) {
    void *object = sector;
    RpWorld *world = RwEngineInstance->curWorld;

    if (world->flags & rpWORLDNATIVEINSTANCE) {
        if (_RwDlPreInstanceOptimize == 1) {
            renderMesh->resEntry = _rwDlWorldSectorInstanceOptimized(
                world, object, object, &((RpWorldSector *)object)->repEntry);
        } else {
            renderMesh->resEntry = _rwDlWorldSectorInstanceFast(
                world, object, object, &((RpWorldSector *)object)->repEntry);
        }
    } else {
        renderMesh->resEntry = _rwDlWorldSectorInstanceFast(world, object, object,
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
    RxGameCubePipeData renderMesh;

    renderMesh.nodeData = nodeData;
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

        renderMesh.resEntry = sector->repEntry;
        renderMesh.meshHeader = meshHeader;
        renderMesh.flags = world->flags;

        /* instanced data of an older mesh is destroyed */
        if (renderMesh.resEntry != NULL &&
            ((RxGameCubeVertexBuffer *)(renderMesh.resEntry + 1))->serialNumber !=
                meshHeader->serialNum) {
            RwResourcesFreeResEntry(renderMesh.resEntry);
            renderMesh.resEntry = NULL;
        }

        if (renderMesh.resEntry != NULL) {
            RwResourcesUseResEntry(renderMesh.resEntry);
        } else if (!RXGAMECUBEALLINONECALL(nodeData->instanceCallback, sector, &renderMesh)) {
            return FALSE;
        }
    } else {
        renderMesh.resEntry = sector->repEntry;
        renderMesh.meshHeader = sector->mesh;
        renderMesh.flags = world->flags;
    }

    if (!RXGAMECUBEALLINONECALL(nodeData->lightingCallback, sector, &renderMesh)) {
        return FALSE;
    }
    if (!RXGAMECUBEALLINONECALL(nodeData->renderCallback, sector, &renderMesh)) {
        return FALSE;
    }
    return TRUE;
}

/* Installs the default callbacks in a new world sector all-in-one node; world sectors are not
 * reinstanced */
static RwBool _rxGCWorldSectorAllInOnePipelineInit(RxPipelineNode *self) {
    _rxGameCubeAllInOneNodeData *nodeData = self->privateData;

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
