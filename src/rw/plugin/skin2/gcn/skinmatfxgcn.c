/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the instance, reinstance and render
 * callbacks of the pipeline for skins with material effects. */
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"
#include <dolphin/gx.h>

/* Instances a skinned geometry for the material effects pipeline */
RpAtomic *_rpSkinMatFXAtomicInstanceCallBack(RpAtomic *object, RxGameCubePipeData *pipeData) {
    RwInt32 instOpt;

    if (_rpGameCubeMTPipeDataQueryNBTs(pipeData)) {
        if (GAMECUBEVERTEXFORMAT(object->geometry) == NULL) {
            RpGameCubeGeometrySetVtxFmt(object->geometry, _rpGCMatFXVtxFmtNBT);
        }
        instOpt = RxGameCubePreInstanceGetOptimize();
        if (instOpt == 1) {
            RxGameCubePreInstanceSetOptimize(0);
        }
        object = _rpSkinInstanceCallback(object, pipeData);
        if (instOpt == 1) {
            RxGameCubePreInstanceSetOptimize(1);
        }
        return object;
    }
    return _rpSkinInstanceCallback(object, pipeData);
}

/* Reinstances a skinned geometry for the material effects pipeline, rebuilding the material effects
 * data of geometries with binormals and tangents */
RpAtomic *_rpSkinMatFXAtomicReinstanceCallBack(RpAtomic *object, RxGameCubePipeData *pipeData) {
    RpGeometry *geometry;
    RpGameCubeVtxFmt *vtxFmt;

    if (_rpSkinAtomicReinstanceCallBack(object, pipeData) == NULL) {
        return NULL;
    }
    geometry = object->geometry;
    vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    if (RpSkinGeometryGetSkin(geometry)->vertexMaps.maxWeights > 1 && vtxFmt != NULL &&
        vtxFmt->nbt != 0 && (geometry->flags & rpGEOMETRYNORMALS)) {
        _rpGameCubeMTPipeDataCalcNBTs(pipeData, vtxFmt, geometry->numVertices);
    }
    return object;
}

/* Renders a skinned atomic with material effects */
RpAtomic *_rpSkinMatFXRenderCallback(RpAtomic *object, RxGameCubePipeData *pipeData) {
    RxGameCubeVertexBuffer *vbHeader = (RxGameCubeVertexBuffer *)(pipeData->resEntry + 1);
    RxGameCubeDisplayList *dList;
    RpMeshHeader *meshHeader;
    RpSkin *skin;
    RwMatrix *ltm;
    RpMesh *mesh;
    RwInt32 numMeshes;
    RwUInt32 index;
    RwUInt32 i;

    dList = RPGAMECUBEINSTANCEDISPLAYLISTS(vbHeader);
    vbHeader->token = _RwDlTokenCurrent;
    meshHeader = object->geometry->mesh;
    ltm = RwFrameGetLTM(object->object.object.parent);
    _rwDlVtxFmtSetup(GAMECUBEVERTEXFORMAT(object->geometry), pipeData);

    skin = RpSkinGeometryGetSkin(object->geometry);
    if (skin->vertexMaps.maxWeights > 1) {
        _rwDlTransformSetup(ltm, (pipeData->flags & rpGEOMETRYNORMALS) != 0);
    } else {
        GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    }

    /* rigid skins load all their bone matrices up front */
    if (skin->vertexMaps.maxWeights == 1 && skin->skinSplitData.numMeshes == 0) {
        for (i = 0, index = 0; i < skin->boneData.numUsedBones; index += 3, i++) {
            _rpSkinLoadMatrix(&_rpSkinGlobals.matrixCache.aligned[skin->boneData.usedBoneList[i]],
                              index, (pipeData->flags & rpGEOMETRYNORMALS) != 0);
        }
    }

    _rpDlMatFXStateCacheInit();
    numMeshes = meshHeader->numMeshes;
    mesh = (RpMesh *)(meshHeader + 1);
    while (numMeshes-- != 0) {
        if (skin->vertexMaps.maxWeights == 1 && skin->skinSplitData.numMeshes != 0) {
            _rpSkinLoadMatrixPalette(skin, pipeData->meshHeader->numMeshes - (numMeshes + 1),
                                     (pipeData->flags & rpGEOMETRYNORMALS) != 0);
        }
        _rpDlMatFXMeshRender(mesh, dList, object, ltm, pipeData);
        dList++;
        mesh++;
    }
    return object;
}
