/* RenderWare GameCube world pipelines: waiting for instanced data, the default render callback of
 * atomics and world sectors, the all-in-one node callbacks, and the instancing mode. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <math.h>

RwInt32 _RwDlPreInstanceOptimize = 1; /* the instancing optimisation mode */

void _rxGCResEntryWaitDone(RwResEntry *resEntry) {
    RxGameCubeVertexBuffer *vbHeader = (RxGameCubeVertexBuffer *)(resEntry + 1);

    _rwDlTokenWaitDone(vbHeader->token);
}

/* Renders an atomic's or world sector's meshes from their display lists. A world sector whose
 * positions are fixed point is drawn relative to its box's corner, truncated toward zero to a
 * multiple of the fixed point step (x - fmod(x, step)). */
void *_rxGCDefaultRenderCallback(void *object, RxGameCubePipeData *pipeData) {
    RwUInt32 numMeshes;
    RxGameCubeVertexBuffer *vbHeader = (RxGameCubeVertexBuffer *)(pipeData->resEntry + 1);
    RxGameCubeVertexAttr *vAttr = vbHeader->attr;
    RxGameCubeDisplayList *dList = (RxGameCubeDisplayList *)&vAttr[vbHeader->numAttrArrays];
    RpMesh *mesh;
    RwMatrix *ltm;
    RpGameCubeVtxFmt *vtxFmt;
    RpGameCubeMaterialColorCallBack matFunc;
    RwMatrix offsetMatrix;

    vbHeader->token = _rwDlTokenGetCurrent();
    if (((RwObject *)object)->type == rpATOMIC) {
        RpAtomic *atomic = object;

        ltm = RwFrameGetLTM(atomic->object.object.parent);
        vtxFmt = GAMECUBEVERTEXFORMAT(atomic->geometry);
    } else {
        vtxFmt = GAMECUBEWORLDVERTEXFORMAT(RwEngineInstance->curWorld);
        if (vtxFmt != NULL && vtxFmt->pos != rpF32) {
            RwReal scale;
            RwReal recipScale;
            RwV3d *inf;

            RwMatrixSetIdentity(&offsetMatrix);
            scale = 1 << vtxFmt->posFrac;
            recipScale = 1.0f / scale;
            inf = &((RpWorldSector *)object)->tightBoundingBox.inf;
            offsetMatrix.pos.x = inf->x - (RwReal)fmod(inf->x, recipScale);
            offsetMatrix.pos.y = inf->y - (RwReal)fmod(inf->y, recipScale);
            offsetMatrix.pos.z = inf->z - (RwReal)fmod(inf->z, recipScale);
            ltm = &offsetMatrix;
        } else {
            ltm = NULL;
        }
    }

    _rwDlVtxFmtSetup(vtxFmt, pipeData);
    if (pipeData->flags & rpGEOMETRYNORMALS) {
        _rwDlTransformSetup(ltm, TRUE);
    } else {
        _rwDlTransformSetup(ltm, FALSE);
    }
    matFunc = _rwDlObjectRenderSetup(pipeData->flags, pipeData->lightMask, pipeData->ambientLight,
                                     vbHeader->flags & rpGAMECUBEINSTANCEPRELITALPHA);
    numMeshes = pipeData->meshHeader->numMeshes;
    mesh = (RpMesh *)(pipeData->meshHeader + 1);

    if (pipeData->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        while (numMeshes-- != 0) {
            RwTexture *texture = mesh->material->texture;

            _rwDlTextureSet(texture, 0);
            if (texture != NULL && texture->raster != NULL) {
                RwGameCubeRasterExtension *rasExt = RWPLUGINOFFSET(
                    RwGameCubeRasterExtension, texture->raster->parent, _RwGameCubeRasterExtOffset);

                _rwDlRenderStateSetZCompLoc((rasExt->flags & rwGAMECUBERASTERHASALPHA) ? FALSE
                                                                                       : TRUE);
            } else {
                _rwDlRenderStateSetZCompLoc(TRUE);
            }
            if (matFunc != NULL) {
                matFunc(&pipeData->ambientLightColor, &mesh->material->color,
                        mesh->material->surfaceProps.ambient);
            }
            GXCallDisplayList(dList->displayList, dList->size);
            dList++;
            mesh++;
        }
    } else {
        _rwDlRenderStateSetZCompLoc(TRUE);
        while (numMeshes-- != 0) {
            if (matFunc != NULL) {
                matFunc(&pipeData->ambientLightColor, &mesh->material->color,
                        mesh->material->surfaceProps.ambient);
            }
            GXCallDisplayList(dList->displayList, dList->size);
            dList++;
            mesh++;
        }
    }
    return object;
}

void _rxGameCubeAllInOneSetInstanceCallBack(RxPipelineNode *node,
                                            RxGameCubeAllInOneCallBack callback) {
    _rxGameCubeAllInOneNodeData *nodeData = (_rxGameCubeAllInOneNodeData *)node->privateData;

    nodeData->instanceCallback = callback;
}

void _rxGameCubeAllInOneSetReinstanceCallBack(RxPipelineNode *node,
                                              RxGameCubeAllInOneCallBack callback) {
    _rxGameCubeAllInOneNodeData *nodeData = (_rxGameCubeAllInOneNodeData *)node->privateData;

    nodeData->reinstanceCallback = callback;
}

void _rxGameCubeAllInOneSetLightingCallBack(RxPipelineNode *node,
                                            RxGameCubeAllInOneCallBack callback) {
    _rxGameCubeAllInOneNodeData *nodeData = (_rxGameCubeAllInOneNodeData *)node->privateData;

    nodeData->lightingCallback = callback;
}

void RxGameCubeAllInOneSetRenderCallBack(RxPipelineNode *node,
                                         RxGameCubeAllInOneCallBack callback) {
    _rxGameCubeAllInOneNodeData *nodeData = (_rxGameCubeAllInOneNodeData *)node->privateData;

    nodeData->renderCallback = callback;
}

void RxGameCubePreInstanceSetOptimize(RwInt32 optimize) {
    _RwDlPreInstanceOptimize = optimize;
}

RwInt32 RxGameCubePreInstanceGetOptimize(void) {
    return _RwDlPreInstanceOptimize;
}
