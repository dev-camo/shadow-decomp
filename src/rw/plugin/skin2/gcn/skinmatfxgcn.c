/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the instance, reinstance and render
 * callbacks of the pipeline for skins with material effects. */
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"
#include <dolphin/gx.h>

/* Instances a skinned geometry for the material effects pipeline */
RpAtomic *fn_80451A6C(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh) {
    RwInt32 mode;

    if (fn_804A8478(renderMesh)) {
        if (GAMECUBEVERTEXFORMAT(atomic->geometry) == NULL) {
            RpGameCubeGeometrySetVtxFmt(atomic->geometry, lbl_805F16B8);
        }
        mode = RxGameCubePreInstanceGetOptimize();
        if (mode == 1) {
            RxGameCubePreInstanceSetOptimize(0);
        }
        atomic = fn_8044D924(atomic, renderMesh);
        if (mode == 1) {
            RxGameCubePreInstanceSetOptimize(1);
        }
        return atomic;
    }
    return fn_8044D924(atomic, renderMesh);
}

/* Reinstances a skinned geometry for the material effects pipeline, rebuilding the material effects
 * data of geometries with binormals and tangents */
RpAtomic *fn_80451B20(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh) {
    RpGeometry *geometry;
    RpGameCubeVertexFormat *format;

    if (fn_8044DA3C(atomic, renderMesh) == NULL) {
        return NULL;
    }
    geometry = atomic->geometry;
    format = GAMECUBEVERTEXFORMAT(geometry);
    if (fn_8044CCAC(geometry)->maxNumWeightsForVertex > 1 && format != NULL &&
        format->normalNbt != 0 && (geometry->flags & rpGEOMETRYNORMALS)) {
        fn_804A8120(renderMesh, format, geometry->numVertices);
    }
    return atomic;
}

/* Renders a skinned atomic with material effects */
RpAtomic *fn_80451BCC(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh) {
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

    skin = fn_8044CCAC(atomic->geometry);
    if (skin->maxNumWeightsForVertex > 1) {
        _rwDlTransformSetup(ltm, (renderMesh->geometryFlags & rpGEOMETRYNORMALS) != 0);
    } else {
        GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    }

    /* rigid skins load all their bone matrices up front */
    if (skin->maxNumWeightsForVertex == 1 && skin->skinSplitData.numMeshes == 0) {
        for (i = 0, index = 0; i < skin->numBoneIds; index += 3, i++) {
            fn_8044DC4C(&lbl_8056D708.matrixCache[skin->boneIds[i]], index,
                        (renderMesh->geometryFlags & rpGEOMETRYNORMALS) != 0);
        }
    }

    fn_804A2F08();
    numMeshes = meshHeader->numMeshes;
    mesh = (RpMesh *)(meshHeader + 1);
    while (numMeshes-- != 0) {
        if (skin->maxNumWeightsForVertex == 1 && skin->skinSplitData.numMeshes != 0) {
            fn_8044DD1C(skin, renderMesh->meshHeader->numMeshes - (numMeshes + 1),
                        (renderMesh->geometryFlags & rpGEOMETRYNORMALS) != 0);
        }
        fn_804A457C(mesh, displayList, atomic, ltm, renderMesh);
        displayList++;
        mesh++;
    }
    return atomic;
}
