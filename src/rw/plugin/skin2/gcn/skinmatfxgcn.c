/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the instance, reinstance and render
 * callbacks of the pipeline for skins with material effects. */
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"
#include <dolphin/gx.h>

/* Instances a skinned geometry for the material effects pipeline */
void *_rpSkinMatFXAtomicInstanceCallBack(void *object, RxGameCubePipeData *pipeData) {
    if (_rpGameCubeMTPipeDataQueryNBTs(pipeData)) {
        RwInt32 instOpt;
        RpGeometry *geom = ((RpAtomic *)object)->geometry;
        RpGameCubeVtxFmt *vtxFmt = GAMECUBEVERTEXFORMAT(geom);

        if (vtxFmt == NULL) {
            RpGameCubeGeometrySetVtxFmt(geom, _rpGCMatFXVtxFmtNBT);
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
void *_rpSkinMatFXAtomicReinstanceCallBack(void *object, RxGameCubePipeData *pipeData) {
    RpGeometry *geometry;
    RpSkin *skin;
    RpGameCubeVtxFmt *vtxFmt;

    if (_rpSkinAtomicReinstanceCallBack(object, pipeData) == NULL) {
        return NULL;
    }
    geometry = ((RpAtomic *)object)->geometry;
    vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    skin = RpSkinGeometryGetSkin(geometry);
    if (skin->vertexMaps.maxWeights > 1 && vtxFmt != NULL && vtxFmt->nbt != 0 &&
        (geometry->flags & rpGEOMETRYNORMALS)) {
        _rpGameCubeMTPipeDataCalcNBTs(pipeData, vtxFmt, geometry->numVertices);
    }
    return object;
}

/* Renders a skinned atomic with material effects */
void *_rpSkinMatFXRenderCallback(void *object, RxGameCubePipeData *pipeData) {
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
    meshHeader = ((RpAtomic *)object)->geometry->mesh;
    ltm = RwFrameGetLTM(((RpAtomic *)object)->object.object.parent);
    _rwDlVtxFmtSetup(GAMECUBEVERTEXFORMAT(((RpAtomic *)object)->geometry), pipeData);

    skin = RpSkinGeometryGetSkin(((RpAtomic *)object)->geometry);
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
