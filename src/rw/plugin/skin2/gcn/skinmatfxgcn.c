/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the instance, reinstance and render
 * callbacks of the pipeline for skins with material effects. */
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"
#include <dolphin/gx.h>

/* Instances a skinned geometry for the material effects pipeline */
RpAtomic *_rpSkinMatFXAtomicInstanceCallBack(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh) {
    RwInt32 mode;

    if (_rpGameCubeMTPipeDataQueryNBTs(renderMesh)) {
        if (GAMECUBEVERTEXFORMAT(atomic->geometry) == NULL) {
            RpGameCubeGeometrySetVtxFmt(atomic->geometry, _rpGCMatFXVtxFmtNBT);
        }
        mode = RxGameCubePreInstanceGetOptimize();
        if (mode == 1) {
            RxGameCubePreInstanceSetOptimize(0);
        }
        atomic = _rpSkinInstanceCallback(atomic, renderMesh);
        if (mode == 1) {
            RxGameCubePreInstanceSetOptimize(1);
        }
        return atomic;
    }
    return _rpSkinInstanceCallback(atomic, renderMesh);
}

/* Reinstances a skinned geometry for the material effects pipeline, rebuilding the material effects
 * data of geometries with binormals and tangents */
RpAtomic *_rpSkinMatFXAtomicReinstanceCallBack(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh) {
    RpGeometry *geometry;
    RpGameCubeVertexFormat *format;

    if (_rpSkinAtomicReinstanceCallBack(atomic, renderMesh) == NULL) {
        return NULL;
    }
    geometry = atomic->geometry;
    format = GAMECUBEVERTEXFORMAT(geometry);
    if (RpSkinGeometryGetSkin(geometry)->maxNumWeightsForVertex > 1 && format != NULL &&
        format->normalNbt != 0 && (geometry->flags & rpGEOMETRYNORMALS)) {
        _rpGameCubeMTPipeDataCalcNBTs(renderMesh, format, geometry->numVertices);
    }
    return atomic;
}

/* Renders a skinned atomic with material effects */
RpAtomic *_rpSkinMatFXRenderCallback(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh) {
    RpGameCubeInstanceData *instance = (RpGameCubeInstanceData *)(renderMesh->repEntry + 1);
    RpGameCubeDisplayList *displayList;
    RpMeshHeader *meshHeader;
    RpSkin *skin;
    RwMatrix *ltm;
    RpMesh *mesh;
    RwInt32 numMeshes;
    RwUInt32 index;
    RwUInt32 i;

    displayList = RPGAMECUBEINSTANCEDISPLAYLISTS(instance);
    instance->syncToken = _RwDlTokenCurrent;
    meshHeader = atomic->geometry->mesh;
    ltm = RwFrameGetLTM(atomic->object.parent);
    _rwDlVtxFmtSetup(GAMECUBEVERTEXFORMAT(atomic->geometry), renderMesh);

    skin = RpSkinGeometryGetSkin(atomic->geometry);
    if (skin->maxNumWeightsForVertex > 1) {
        _rwDlTransformSetup(ltm, (renderMesh->geometryFlags & rpGEOMETRYNORMALS) != 0);
    } else {
        GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    }

    /* rigid skins load all their bone matrices up front */
    if (skin->maxNumWeightsForVertex == 1 && skin->skinSplitData.numMeshes == 0) {
        for (i = 0, index = 0; i < skin->numBoneIds; index += 3, i++) {
            _rpSkinLoadMatrix(&_rpSkinGlobals.matrixCache[skin->boneIds[i]], index,
                              (renderMesh->geometryFlags & rpGEOMETRYNORMALS) != 0);
        }
    }

    _rpDlMatFXStateCacheInit();
    numMeshes = meshHeader->numMeshes;
    mesh = (RpMesh *)(meshHeader + 1);
    while (numMeshes-- != 0) {
        if (skin->maxNumWeightsForVertex == 1 && skin->skinSplitData.numMeshes != 0) {
            _rpSkinLoadMatrixPalette(skin, renderMesh->meshHeader->numMeshes - (numMeshes + 1),
                                     (renderMesh->geometryFlags & rpGEOMETRYNORMALS) != 0);
        }
        _rpDlMatFXMeshRender(mesh, displayList, atomic, ltm, renderMesh);
        displayList++;
        mesh++;
    }
    return atomic;
}
