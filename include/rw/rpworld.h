#ifndef RW_RPWORLD_H
#define RW_RPWORLD_H

#include "rw/rwcore.h"
#include <dolphin/gx/GXStruct.h>
#ifdef __cplusplus
#include <cstddef>
#else
#include <stddef.h>
#endif
#include "layout_check.h"

/* RenderWare world objects; only the members used by recovered code are mapped. Type and member
 * names follow RenderWare's conventions where the layout and the code correspond and are inferred
 * from the code that uses them otherwise. */

#ifdef __cplusplus
extern "C" {
#endif

/* The world's module IDs, which its modules are registered under, and its plugin IDs (inferred) */
#define rwID_MATERIALMODULE 0x501 /* owns the stream read index buffer */
#define rwID_MESHMODULE 0x502
#define rwID_GEOMETRYMODULE 0x503
#define rwID_CLUMPMODULE 0x504
#define rwID_LIGHTMODULE 0x505
#define rwID_WORLDMODULE 0x507
#define rwID_WORLDOBJMODULE 0x509
#define rwID_SECTORMODULE 0x50A
#define rwID_BINWORLDMODULE 0x50B  /* the world stream unit's module: counts its engine instances */
#define rwID_WORLDPIPEMODULE 0x50D /* the memory hint ID of instanced data and vertex formats */
#define rwID_BINMESHPLUGIN 0x50E
#define rwID_NATIVEDATAPLUGIN 0x510
#define rwID_VERTEXFMTPLUGIN 0x511 /* the vertex format geometry and world plugin */

/* the world plugin's ID, also used for its errors and its default pipelines (inferred) */
#define rwID_WORLDPLUGIN 2

/* Reports an error of the world plugin; args is the parenthesized error code and its arguments */
#define RPWORLDERROR(args) RWERRORPLUGIN(rwID_WORLDPLUGIN, args)

/* the deepest sector tree that the tree walks handle */
#define rpWORLDMAXBSPDEPTH 64

/* world render orders */
#define rpWORLDRENDERFRONT2BACK 1
#define rpWORLDRENDERBACK2FRONT 2

/* A coordinate of a vector, by its byte offset (a plane sector's type) */
#define GETCOORD(vector, offset) (*(RwReal *)((RwUInt8 *)&(vector) + (offset)))

#define rpGEOMETRY 8 /* RwObject type of a geometry */

typedef struct RpGeometry RpGeometry;

/* RpGeometry flags */
#define rpGEOMETRYTRISTRIP 0x1
#define rpGEOMETRYPOSITIONS 0x2
#define rpGEOMETRYTEXTURED 0x4
#define rpGEOMETRYPRELIT 0x8
#define rpGEOMETRYNORMALS 0x10
#define rpGEOMETRYLIGHT 0x20
#define rpGEOMETRYMODULATEMATERIALCOLOR 0x40
#define rpGEOMETRYTEXTURED2 0x80
#define rpGEOMETRYNATIVE 0x01000000 /* instanced in the platform's format */
#define rpGEOMETRYNATIVEINSTANCE 0x02000000

typedef struct RwSurfaceProperties {
    /* 0x0 */ RwReal ambient;
    /* 0x4 */ RwReal specular;
    /* 0x8 */ RwReal diffuse;
} RwSurfaceProperties;
CHECK_SIZEOF(RwSurfaceProperties, 0xC);

/* A material (0x1C bytes) */
typedef struct RpMaterial {
    /* 0x00 */ RwTexture *texture;
    /* 0x04 */ RwRGBA color;
    /* 0x08 */ RxPipeline *pipeline;
    /* 0x0C */ RwSurfaceProperties surfaceProps;
    /* 0x18 */ RwInt16 refCount;
    /* 0x1A */ RwInt16 pad;
} RpMaterial;
CHECK_SIZEOF(RpMaterial, 0x1C);

typedef RwUInt16 RxVertexIndex;

/* A mesh: the triangles of a geometry that share a material */
typedef struct RpMesh {
    /* 0x0 */ RxVertexIndex *indices;
    /* 0x4 */ RwUInt32 numIndices;
    /* 0x8 */ RpMaterial *material;
} RpMesh;
CHECK_SIZEOF(RpMesh, 0xC);

/* The header of a geometry's meshes, which follow it */
typedef struct RpMeshHeader {
    /* 0x0 */ RwUInt32 flags;
    /* 0x4 */ RwUInt16 numMeshes;
    /* 0x6 */ RwUInt16 serialNum;
    /* 0x8 */ RwUInt32 totalIndicesInMesh;
    /* 0xC */ RwUInt32 firstMeshOffset;
} RpMeshHeader;
CHECK_SIZEOF(RpMeshHeader, 0x10);

/* RpMeshHeader flags: the primitive type of the meshes */
#define rpMESHHEADERTRISTRIP 0x1
#define rpMESHHEADERTRIFAN 0x2
#define rpMESHHEADERLINELIST 0x4
#define rpMESHHEADERPOLYLINE 0x8
#define rpMESHHEADERPOINTLIST 0x10
#define rpMESHHEADERPRIMMASK 0xFF

typedef struct RpMorphTarget {
    /* 0x00 */ RpGeometry *parentGeom;
    /* 0x04 */ RwSphere boundingSphere;
    /* 0x14 */ RwV3d *verts;
    /* 0x18 */ RwV3d *normals;
} RpMorphTarget;
CHECK_SIZEOF(RpMorphTarget, 0x1C);

/* A triangle of a geometry or world sector (8 bytes). */
typedef struct RpTriangle {
    /* 0x0 */ RwUInt16 vertIndex[3];
    /* 0x6 */ RwUInt16 matIndex; /* 0xFFFF for none */
} RpTriangle;
CHECK_SIZEOF(RpTriangle, 0x8);

/* A list of materials (0xC bytes) */
typedef struct RpMaterialList {
    /* 0x0 */ RpMaterial **materials;
    /* 0x4 */ RwInt32 numMaterials;
    /* 0x8 */ RwInt32 space;
} RpMaterialList;
CHECK_SIZEOF(RpMaterialList, 0xC);

/* A geometry (0x60 bytes) */
struct RpGeometry {
    /* 0x00 */ RwObject object;
    /* 0x08 */ RwUInt32 flags;
    /* 0x0C */ RwUInt16 lockedSinceLastInst; /* rpGEOMETRYLOCK* */
    /* 0x0E */ RwInt16 refCount;
    /* 0x10 */ RwInt32 numTriangles;
    /* 0x14 */ RwInt32 numVertices;
    /* 0x18 */ RwInt32 numMorphTargets;
    /* 0x1C */ RwInt32 numTexCoordSets;
    /* 0x20 */ RpMaterialList matList;
    /* 0x2C */ RpTriangle *triangles;
    /* 0x30 */ RwRGBA *preLitLum;
    /* 0x34 */ RwTexCoords *texCoords[8]; /* numTexCoordSets sets */
    /* 0x54 */ RpMeshHeader *mesh;
    /* 0x58 */ RwResEntry *repEntry;
    /* 0x5C */ RpMorphTarget *morphTarget;
};
CHECK_SIZEOF(struct RpGeometry, 0x60);

typedef struct RpAtomic RpAtomic;

typedef RpAtomic *(*RpAtomicCallBackRender)(RpAtomic *atomic);

/* the atomic render callback installed when none is given (inferred) */
RpAtomic *fn_80455EB4(RpAtomic *atomic);

#define RpAtomicSetRenderCallBack(atomic, callback)                                                \
    do {                                                                                           \
        (atomic)->renderCallBack = (callback);                                                     \
        if ((atomic)->renderCallBack == NULL) {                                                    \
            (atomic)->renderCallBack = fn_80455EB4;                                                \
        }                                                                                          \
    } while (0)

typedef struct RpClump RpClump;

/* The morph target interpolation of an atomic (0x14 bytes) */
typedef struct RpInterpolator {
    /* 0x00 */ RwInt32 flags; /* rpINTERPOLATOR* */
    /* 0x04 */ RwInt16 startMorphTarget;
    /* 0x06 */ RwInt16 endMorphTarget;
    /* 0x08 */ RwReal time;
    /* 0x0C */ RwReal recipTime;
    /* 0x10 */ RwReal position;
} RpInterpolator;
CHECK_SIZEOF(RpInterpolator, 0x14);

/* RpInterpolator flags */
#define rpINTERPOLATORDIRTYINSTANCE 0x1
#define rpINTERPOLATORDIRTYSPHERE 0x2

/* RpAtomic flags (the object flags) */
#define rpATOMICCOLLISIONTEST 0x1
#define rpATOMICRENDER 0x4

#define rpATOMIC 1 /* RwObject type of an atomic */
#define rpCLUMP 2  /* RwObject type of a clump */

/* the private flag of a frame-attached object whose world bounding sphere is out of date */
#define rpATOMICSPHEREDIRTY 0x1

/* An atomic (0x70 bytes) */
struct RpAtomic {
    /* 0x00 */ RwObject object; /* the parent is the atomic's frame */
    /* 0x08 */ RwLLLink lFrame; /* in the frame's object list */
    /* 0x10 */ RwObjectHasFrameSyncFunction sync;
    /* 0x14 */ RwResEntry *repEntry;
    /* 0x18 */ RpGeometry *geometry;
    /* 0x1C */ RwSphere boundingSphere;
    /* 0x2C */ RwSphere worldBoundingSphere;
    /* 0x3C */ RpClump *clump;
    /* 0x40 */ RwLLLink inClumpLink;
    /* 0x48 */ RpAtomicCallBackRender renderCallBack;
    /* 0x4C */ RpInterpolator interpolator;
    /* 0x60 */ RwUInt16 renderFrame;
    /* 0x62 */ RwUInt16 pad;
    /* 0x64 */ RwLinkList llWorldSectorsInAtomic;
    /* 0x6C */ RxPipeline *pipeline;
};
CHECK_SIZEOF(struct RpAtomic, 0x70);

typedef RpClump *(*RpClumpCallBack)(RpClump *clump, void *data);

/* A clump: atomics, lights and cameras under one frame (0x2C bytes) */
struct RpClump {
    /* 0x00 */ RwObject object; /* the parent is the clump's frame */
    /* 0x08 */ RwLinkList atomicList;
    /* 0x10 */ RwLinkList lightList;
    /* 0x18 */ RwLinkList cameraList;
    /* 0x20 */ RwLLLink inWorldLink;
    /* 0x28 */ RpClumpCallBack callback;
};
CHECK_SIZEOF(struct RpClump, 0x2C);

/* The clump plugin data of a light or camera (0xC bytes) */
typedef struct RpClumpObjectExtension {
    /* 0x0 */ RpClump *clump;
    /* 0x4 */ RwLLLink inClumpLink;
} RpClumpObjectExtension;
CHECK_SIZEOF(RpClumpObjectExtension, 0xC);

/* A node of a world's sector tree: a plane sector (type: the split axis as a byte offset into an
 * RwV3d) or, with a negative type, a world sector. */
typedef struct RpSector {
    /* 0x0 */ RwInt32 type;
} RpSector;
CHECK_SIZEOF(RpSector, 0x4);

typedef struct RpPlaneSector {
    /* 0x00 */ RwInt32 type;
    /* 0x04 */ RwReal value;
    /* 0x08 */ RpSector *leftSubTree;
    /* 0x0C */ RpSector *rightSubTree;
    /* 0x10 */ RwReal leftValue;
    /* 0x14 */ RwReal rightValue;
} RpPlaneSector;
CHECK_SIZEOF(RpPlaneSector, 0x18);

/* A compressed vertex normal (4 bytes) */
typedef struct RpVertexNormal {
    /* 0x0 */ RwInt8 x;
    /* 0x1 */ RwInt8 y;
    /* 0x2 */ RwInt8 z;
    /* 0x3 */ RwUInt8 pad;
} RpVertexNormal;
CHECK_SIZEOF(RpVertexNormal, 0x4);

/* A leaf of a world's sector tree: the world's geometry inside its box (0x88 bytes) */
typedef struct RpWorldSector {
    /* 0x00 */ RwInt32 type; /* rpWORLDSECTORTYPE */
    /* 0x04 */ RpTriangle *triangles;
    /* 0x08 */ RwV3d *vertices;
    /* 0x0C */ RpVertexNormal *normals;
    /* 0x10 */ RwTexCoords *texCoords[8]; /* the world's numTexCoordSets sets */
    /* 0x30 */ RwRGBA *preLitLum;
    /* 0x34 */ RwResEntry *repEntry;
    /* 0x38 */ RwLinkList collAtomicsInWorldSector;
    /* 0x40 */ RwLinkList lightsInWorldSector;
    /* 0x48 */ RwBBox boundingBox;
    /* 0x60 */ RwBBox tightBoundingBox; /* as in the stream */
    /* 0x78 */ RpMeshHeader *mesh;
    /* 0x7C */ RxPipeline *pipeline;
    /* 0x80 */ RwUInt16 matListWindowBase;
    /* 0x82 */ RwUInt16 numVertices;
    /* 0x84 */ RwUInt16 numTriangles;
    /* 0x86 */ RwUInt16 pad;
} RpWorldSector;
CHECK_SIZEOF(RpWorldSector, 0x88);

#define rpWORLDSECTORTYPE (-1) /* the RpSector type of a world sector */

#define rpWORLD 7 /* RwObject type of a world */

/* RpWorld flags (the stream's format) */
#define rpWORLDTRISTRIP 0x1
#define rpWORLDPRELIT 0x8
#define rpWORLDNORMALS 0x10
#define rpWORLDTEXTURED 0x4
#define rpWORLDTEXTURED2 0x80
#define rpWORLDNATIVE 0x1000000
#define rpWORLDNATIVEINSTANCE 0x2000000
#define rpWORLDLIGHT 0x20
#define rpWORLDSECTORSOVERLAP 0x40000000 /* plane sectors keep separate left and right values */
#define rpWORLDTEXCOORDSETS(flags) (((flags) & 0xFF0000) >> 16)

/* RpWorld private flags */
#define rpWORLDSINGLEMALLOC 0x1 /* the world and its sectors are one allocation */

/* renders a world sector (inferred) */
typedef RpWorldSector *(*RpWorldSectorCallBackRender)(RpWorldSector *sector);

/* A world: a tree of plane sectors over world sectors, and the clumps and lights in it (0x70
 * bytes) */
typedef struct RpWorld {
    /* 0x00 */ RwObject object;
    /* 0x08 */ RwUInt32 flags; /* rpWORLD* */
    /* 0x0C */ RwInt32 renderOrder;
    /* 0x10 */ RpMaterialList matList;
    /* 0x1C */ RpSector *rootSector;
    /* 0x20 */ RwInt32 numTexCoordSets;
    /* 0x24 */ RwInt32 numClumpsInWorld;
    /* 0x28 */ RwLLLink *currentClumpLink;
    /* 0x2C */ RwLinkList clumpList;
    /* 0x34 */ RwLinkList lightList;
    /* 0x3C */ RwLinkList directionalLightList;
    /* 0x44 */ RwV3d worldOrigin;
    /* 0x50 */ RwBBox boundingBox;
    /* 0x68 */ RpWorldSectorCallBackRender renderCallBack; /* for each sector (fn_80460120) */
    /* 0x6C */ RxPipeline *pipeline;
} RpWorld;
CHECK_SIZEOF(RpWorld, 0x70);

extern RwPluginRegistry lbl_8056D880; /* world sector plugins */
extern RwPluginRegistry lbl_8056D898; /* world plugins */

/* worlds (inferred) */
RpWorld *fn_804556F4(RwStream *stream); /* stream read */
RwBool fn_8045FFA0(RpWorld *world);     /* destroy */
/* finishes a world read from a stream; the world, or NULL on failure */
RpWorld *fn_8045FDB0(RpWorld *world);
RpWorld *fn_8045FBA4(RpWorld *world);
RpWorld *fn_80460138(RwBBox *boundingBox); /* creates an empty world */
RpWorld *fn_8045FF5C(RpWorld *world);      /* renders the world in the current camera */
/* adds a world to the list of worlds, with the size of its allocation */
void fn_8045FCFC(RpWorld *world, RwUInt32 memorySize);
/* sets the world sector render callback, or the default one for NULL */
RpWorld *fn_80460120(RpWorld *world, RpWorldSectorCallBackRender fpCallBack);

/* A tie between an atomic and a world sector it is in (0x18 bytes) */
typedef struct RpTie {
    /* 0x00 */ RwLLLink lAtomicInWorldSector; /* in the sector's atomic list */
    /* 0x08 */ RpAtomic *apAtom;
    /* 0x0C */ RwLLLink lWorldSectorInAtomic; /* in the atomic's sector list */
    /* 0x14 */ RpWorldSector *worldSector;
} RpTie;
CHECK_SIZEOF(RpTie, 0x18);

/* The tie of a link in an atomic's sector list */
#define TIEFROMATOMICLINK(link)                                                                    \
    ((RpTie *)((RwUInt8 *)(link) - offsetof(RpTie, lWorldSectorInAtomic)))

/* A tie between a light and a world sector it lights (0x18 bytes) */
typedef struct RpLightTie {
    /* 0x00 */ RwLLLink lightInWorldSector; /* in the sector's light list */
    /* 0x08 */ struct RpLight *light;
    /* 0x0C */ RwLLLink WorldSectorInLight; /* in the light's sector list */
    /* 0x14 */ RpWorldSector *sect;
} RpLightTie;
CHECK_SIZEOF(RpLightTie, 0x18);

/* world sectors (inferred): destroying a sector tree in a world allocated as one block, or with
 * separate allocations */
void fn_8045F6E0(RpSector *sector);
void fn_8045F7D0(RpSector *sector);

/* renders a sector with the current world's sector render callback */
RpWorldSector *fn_8045F2C8(RpWorldSector *sector);

typedef RpWorldSector *(*RpWorldSectorCallBack)(RpWorldSector *sector, void *data);

/* calls back for each world sector until the callback returns NULL */
RpWorld *fn_804606F0(RpWorld *world, RpWorldSectorCallBack fpCallBack, void *pData);
/* calls back for each world sector in a camera's view frustum (inferred) */
RwCamera *fn_804624E8(RwCamera *camera, RpWorldSectorCallBack callBack, void *data);

/* engine plugin constructors and destructors of the world modules (inferred from their
 * registration in fn_8046080C) */
void *fn_8045B048(void *instance, RwInt32 offset, RwInt32 size);
void *fn_8045B0D8(void *instance, RwInt32 offset, RwInt32 size);
void *fn_8045BFBC(void *instance, RwInt32 offset, RwInt32 size);
void *fn_8045BF64(void *instance, RwInt32 offset, RwInt32 size);
void *fn_80458CF8(void *instance, RwInt32 offset, RwInt32 size);
void *fn_80458D10(void *instance, RwInt32 offset, RwInt32 size);
void *fn_80456A50(void *instance, RwInt32 offset, RwInt32 size);
void *fn_80456994(void *instance, RwInt32 offset, RwInt32 size);
void *fn_8045AE98(void *instance, RwInt32 offset, RwInt32 size);
void *fn_8045AE20(void *instance, RwInt32 offset, RwInt32 size);
void *fn_8045F2A0(void *instance, RwInt32 offset, RwInt32 size);
void *fn_8045F2B4(void *instance, RwInt32 offset, RwInt32 size);
void *fn_80455CF8(void *instance, RwInt32 offset, RwInt32 size);
void *fn_80455CE4(void *instance, RwInt32 offset, RwInt32 size);

/* plugin data stream callbacks: the clump's, the world's and the material's rights (inferred) */
RwStream *fn_80455D4C(RwStream *stream, RwInt32 length, void *object, RwInt32 offset, RwInt32 size);
RwStream *fn_80455DC8(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                      RwInt32 size);
RwInt32 fn_80455E44(const void *object, RwInt32 offset, RwInt32 size);
RwStream *fn_80454AA4(RwStream *stream, RwInt32 length, void *object, RwInt32 offset, RwInt32 size);
RwStream *fn_80454B20(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                      RwInt32 size);
RwInt32 fn_80454B9C(const void *object, RwInt32 offset, RwInt32 size);
RwStream *fn_80454BC4(RwStream *stream, RwInt32 length, void *object, RwInt32 offset, RwInt32 size);
RwStream *fn_80454C40(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                      RwInt32 size);
RwInt32 fn_80454CBC(const void *object, RwInt32 offset, RwInt32 size);
RwStream *fn_8045AF28(RwStream *stream, RwInt32 length, void *object, RwInt32 offset, RwInt32 size);
RwStream *fn_8045AFA4(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                      RwInt32 size);
RwInt32 fn_8045B020(const void *object, RwInt32 offset, RwInt32 size);

/* native geometry and world sector data in a stream (inferred) */
RwInt32 fn_8046510C(const RpGeometry *geometry);
RwStream *fn_80465138(RwStream *stream, const RpGeometry *geometry);
RpGeometry *fn_80465180(RwStream *stream, RpGeometry *geometry);
RwInt32 fn_804651AC(const RpWorldSector *sector);
RwStream *fn_80465200(RwStream *stream, const RpWorldSector *sector);
RpWorldSector *fn_80465260(RwStream *stream, RpWorldSector *sector);

/* the other world plugin attachments, each TRUE on success (inferred) */
RwBool fn_80456B48(void);
RwBool fn_80461E20(void);
RwBool fn_8046318C(void);

/* the pipeline module's open and close (inferred) */
RwBool fn_80462798(void);
void fn_80462770(void);

/* the platform pipelines (inferred): the open steps, each TRUE on success, and the close steps */
RwBool fn_804631CC(void);
RwBool fn_80463298(void);
RwBool fn_804631D8(void);
void fn_80463244(void);
void fn_80463308(void);
void fn_804631D4(void);

/* ties (inferred): unlink a tie from both its lists and free it */
RwBool fn_80460D80(RpLightTie *tie);
RwBool fn_80460DF0(RpTie *tie);

/* material lists (inferred) */
RpMaterialList *fn_8045B924(RwStream *stream, RpMaterialList *matList); /* stream read */

/* plugin registration (inferred): fn_80458B6C registers with the registry used by the object code
 * around fn_804566D0, which the intersection tests call on an atomic (the registry's 0x70-byte
 * object size alone does not identify it); fn_8045994C and fn_8045998C register with geometries
 * (0x60 bytes); fn_8045F2F8 and fn_8045F338 with world sectors (0x88), whose plugin data the
 * intersection tests read */
RwInt32 fn_80458B6C(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructor,
                    RwPluginObjectDestructor destructor, RwPluginObjectCopy copy);
RwInt32 fn_80458BEC(RwUInt32 pluginID, RwPluginDataChunkReadCallBack read,
                    RwPluginDataChunkWriteCallBack write, RwPluginDataChunkGetSizeCallBack getSize);
RwInt32 fn_80458C90(RwUInt32 pluginID); /* the atomic plugin offset of a plugin */
RwInt32 fn_8045994C(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructor,
                    RwPluginObjectDestructor destructor, RwPluginObjectCopy copy);
RwInt32 fn_8045998C(RwUInt32 pluginID, RwPluginDataChunkReadCallBack read,
                    RwPluginDataChunkWriteCallBack write, RwPluginDataChunkGetSizeCallBack getSize);
/* atomic stream callbacks that run on every load and for the plugin's rights (inferred) */
RwInt32 fn_80458C28(RwUInt32 pluginID,
                    RwBool (*callBack)(void *object, RwInt32 offset, RwInt32 size));
RwInt32 fn_80458C5C(RwUInt32 pluginID, RwBool (*callBack)(void *object, RwInt32 offset,
                                                          RwInt32 size, RwUInt32 extraData));

/* atomics (inferred from their use) */
RpAtomic *fn_80456DD8(void);                                                   /* create */
RwBool fn_80456FD8(RpAtomic *atomic);                                          /* destroy */
RpAtomic *fn_80456F0C(RpAtomic *atomic, RpGeometry *geometry, RwUInt32 flags); /* set geometry */
RpAtomic *fn_80458CBC(RpAtomic *atomic, RwFrame *frame);                       /* set frame */
RwSphere *fn_804566D0(RpAtomic *atomic); /* the world bounding sphere, updated */
RpWorld *fn_804622F0(RpAtomic *atomic);  /* the world the atomic is in, or NULL */
/* brings an atomic's bounding sphere up to date with its morph targets */
void fn_80456560(RpAtomic *atomic);

/* An atomic's local bounding sphere, updated first if its interpolator marks it dirty */
#define RpAtomicGetBoundingSphere(atomic)                                                          \
    ((((atomic)->interpolator.flags & rpINTERPOLATORDIRTYSPHERE) ? fn_80456560(atomic) : (void)0), \
     &(atomic)->boundingSphere)

/* RpAtomicSetGeometry flags */
#define rpATOMICSAMEBOUNDINGSPHERE 0x1

/* clumps (inferred) */
RpClump *fn_80456BC4(RpClump *clump);                   /* render */
RpClump *fn_804573A8(void);                             /* create */
RwBool fn_80457468(RpClump *clump);                     /* destroy */
RpClump *fn_80457090(RpClump *clump);                   /* clone */
RpClump *fn_80457608(RpClump *clump, RpAtomic *atomic); /* add an atomic */
RpClump *fn_80457698(RwStream *stream);                 /* stream read */

/* lights (inferred) */
/* A light (0x40 bytes): its object subtype is the light type and its private flag says whether its
 * colour is white */
typedef struct RpLight {
    /* 0x00 */ RwObject object; /* the parent is the light's frame */
    /* 0x08 */ RwLLLink lFrame;
    /* 0x10 */ RwObjectHasFrameSyncFunction sync;
    /* 0x14 */ RwReal radius;
    /* 0x18 */ RwRGBAReal color;
    /* 0x28 */ RwReal minusCosAngle;
    /* 0x2C */ RwLinkList WorldSectorsInLight;
    /* 0x34 */ RwLLLink inWorld;
    /* 0x3C */ RwUInt16 lightFrame;
    /* 0x3E */ RwUInt16 pad;
} RpLight;
CHECK_SIZEOF(RpLight, 0x40);

typedef RpMaterial *(*RpMaterialCallBack)(RpMaterial *material, void *data);
typedef RpAtomic *(*RpAtomicCallBack)(RpAtomic *atomic, void *data);
typedef RpLight *(*RpLightCallBack)(RpLight *light, void *data);
typedef RwCamera *(*RwCameraCallBack)(RwCamera *camera, void *data);

/* calling back for a clump's atomics, cameras and lights until the callback returns NULL */
RpClump *fn_80456C54(RpClump *clump, RpAtomicCallBack callBack, void *data);
RpClump *fn_80456CD0(RpClump *clump, RwCameraCallBack callBack, void *data);
RpClump *fn_80456D54(RpClump *clump, RpLightCallBack callBack, void *data);
RwInt32 fn_80458BAC(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructor,
                    RwPluginObjectDestructor destructor, RwPluginObjectCopy copy); /* clumps */

/* world objects (inferred) */
RpWorld *fn_8046066C(RpWorld *world, RpMaterialCallBack callBack, void *data);
RpWorld *fn_80462130(RpWorld *world, RwCamera *camera); /* adds a camera */
RpWorld *fn_80462184(RpWorld *world, RwCamera *camera); /* removes a camera */
RpWorld *fn_804621B0(const RwCamera *camera);           /* the camera's world */
RpWorld *fn_804621C0(RpWorld *world, RpAtomic *atomic); /* adds an atomic */
RpWorld *fn_8046221C(RpWorld *world, RpAtomic *atomic); /* removes an atomic */
RpWorld *fn_804622FC(RpWorld *world, RpClump *clump);   /* adds a clump */
RpWorld *fn_804623EC(RpWorld *world, RpClump *clump);   /* removes a clump */
RpWorld *fn_8046256C(const RpClump *clump);
RpWorld *fn_80462578(RpWorld *world, RpLight *light); /* adds a light */
RpWorld *fn_80462618(RpWorld *world, RpLight *light); /* removes a light */
/* attaches the pipeline plugin: nothing to attach, returns TRUE */
RwBool fn_80462884(void);
/* attaches the world plugins to the engine: TRUE on success (defined in rw/fn_8045F374.c) */
RwBool fn_8046080C(void);
RpWorld *fn_8045FEA0(const RpWorldSector *sector); /* the world a sector belongs to */
/* collects the world sectors in a camera's view frustum */
RpWorld *fn_80461658(RpWorld *world, RwCamera *camera);
#define rpLIGHT 3 /* RwObject type of a light */

/* RpLightType: a light's object subtype */
typedef enum RpLightType {
    rpNALIGHTTYPE = 0,
    rpLIGHTDIRECTIONAL = 1,
    rpLIGHTAMBIENT = 2,
    rpLIGHTPOINT = 0x80,
    rpLIGHTSPOT = 0x81,
    rpLIGHTSPOTSOFT = 0x82
} RpLightType;

#define RpLightGetType(light) ((RpLightType)(light)->object.subType)
#define RpLightGetFrame(light) ((RwFrame *)(light)->object.parent)

/* RpLight flags */
#define rpLIGHTLIGHTATOMICS 0x1
#define rpLIGHTLIGHTWORLD 0x2

#define rpLIGHTPRIVATENOCHROMA 0x1 /* the colour is white or grey */

RpLight *fn_8045AD34(RwInt32 type);       /* create */
RwReal fn_8045A818(const RpLight *light); /* the cone angle of a spot light, in radians */
RpLight *fn_8045AB1C(RwStream *stream);   /* stream read */
RwBool fn_8045ACD4(RpLight *light);       /* destroy */

/* Sets the radius of a light. */
RpLight *fn_8045A784(RpLight *light, RwReal radius);
/* Sets the colour of a light. */
RpLight *fn_8045A7C4(RpLight *light, const RwRGBAReal *color);
/* Sets the cone angle of a spot light: 0 to pi/2 radians, otherwise returns NULL. */
RpLight *fn_8045AA44(RpLight *light, RwReal angle);
/* The world a light is in. */
RpWorld *fn_804626EC(const RpLight *light);

/* The geometries of a clump stream (8 bytes) */
typedef struct RpGeometryList {
    /* 0x0 */ RpGeometry **geometries;
    /* 0x4 */ RwInt32 numGeoms;
} RpGeometryList;
CHECK_SIZEOF(RpGeometryList, 0x8);

RpGeometryList *fn_80455F18(RwStream *stream, RpGeometryList *geomList); /* stream read */
RpGeometry *fn_804599C8(RwStream *stream);                               /* geometry stream read */
RpGeometry *fn_8045984C(RpGeometry *geometry);                           /* add a reference */

/* RpGeometry lock flags */
#define rpGEOMETRYLOCKPOLYGONS 0x1
#define rpGEOMETRYLOCKVERTICES 0x2
#define rpGEOMETRYLOCKNORMALS 0x4
#define rpGEOMETRYLOCKPRELIGHT 0x8
#define rpGEOMETRYLOCKTEXCOORDS 0x10
/* texture coordinate set 1, the same flag as rpGEOMETRYLOCKTEXCOORDS; set n's flag is this
 * shifted left by n - 1 */
#define rpGEOMETRYLOCKTEXCOORDS1 0x10
#define rpGEOMETRYLOCKALL 0xFFF

/* the texture coordinate sets of an RpGeometry format */
#define rpGEOMETRYTEXCOORDSETS(flags) (((flags) & 0xFF0000) >> 16)

/* material lists (inferred) */
RpMaterialList *fn_8045B788(RpMaterialList *matList);                     /* initialise */
RpMaterialList *fn_8045B6F0(RpMaterialList *matList);                     /* deinitialise */
RpMaterial *fn_8045B79C(const RpMaterialList *matList, RwInt32 matIndex); /* at matIndex */
RwInt32 fn_8045B7AC(RpMaterialList *matList, RpMaterial *material); /* append: its index or -1 */
RwInt32 fn_8045B8EC(const RpMaterialList *matList, const RpMaterial *material); /* index or -1 */

/* A triangle of a mesh being built (0x14 bytes) */
typedef struct RpBuildMeshTriangle {
    /* 0x00 */ RxVertexIndex vertIndex[3];
    /* 0x08 */ RpMaterial *material;
    /* 0x0C */ RwUInt16 matIndex;
    /* 0x0E */ RwUInt16 textureIndex;
    /* 0x10 */ RwUInt16 rasterIndex;
    /* 0x12 */ RwUInt16 pipelineIndex;
} RpBuildMeshTriangle;
CHECK_SIZEOF(RpBuildMeshTriangle, 0x14);

/* A mesh being built from triangles (0xC bytes) */
typedef struct RpBuildMesh {
    /* 0x0 */ RwUInt32 triangleBufferSize; /* in triangles */
    /* 0x4 */ RwUInt32 numTriangles;
    /* 0x8 */ RpBuildMeshTriangle *meshTriangles;
} RpBuildMesh;
CHECK_SIZEOF(RpBuildMesh, 0xC);

/* meshes and mesh building (inferred) */
RwBool fn_8045C2D4(RpMeshHeader *mesh);          /* destroy */
RpBuildMesh *fn_8045C144(RwUInt32 numTriangles); /* create */
RwBool fn_8045C26C(RpBuildMesh *buildMesh);      /* destroy */
/* adds a triangle with its material and the indices of its texture, raster and pipeline */
RpBuildMesh *fn_8045C340(RpBuildMesh *buildMesh, RpMaterial *material, RwUInt16 vert0,
                         RwUInt16 vert1, RwUInt16 vert2, RwUInt16 matIndex, RwUInt16 textureIndex,
                         RwUInt16 rasterIndex, RwUInt16 pipelineIndex);
/* the mesh header of a built mesh, as triangle strips (flags rpGEOMETRYTRISTRIP) or a triangle
 * list; it destroys the build mesh */
RpMeshHeader *fn_8045F1FC(RpBuildMesh *buildMesh, RwUInt32 flags);

/* geometries (inferred from their use) */
RpGeometry *fn_80459464(RwInt32 numVertices, RwInt32 numTriangles, RwUInt32 format); /* create */
RwInt32 fn_80458DB0(RpGeometry *geometry, RwInt32 numMorphTargets); /* the first new one, or -1 */
RpGeometry *fn_804590E8(RpGeometry *geometry, RpMaterialCallBack callBack, void *data);
RpGeometry *fn_80458D24(RwReal radius);   /* an empty geometry with a bounding sphere of radius */
RwBool fn_8045985C(RpGeometry *geometry); /* destroy */
/* sets the material of a triangle, adding it to the geometry's material list */
RpGeometry *fn_8045905C(RpGeometry *geometry, RpTriangle *triangle, RpMaterial *material);

/* materials (inferred from their use) */
RpMaterial *fn_8045B13C(void);                                     /* create */
RwBool fn_8045B1F4(RpMaterial *material);                          /* destroy */
RpMaterial *fn_8045B270(RpMaterial *material, RwTexture *texture); /* set texture */
RpMaterial *fn_8045B348(RwStream *stream);                         /* stream read */

/* plugin registration with lights (inferred from RenderWare's attach order) and materials (the
 * registry is the one the material constructor fn_8045B13C uses) */
RwInt32 fn_8045AAA0(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructor,
                    RwPluginObjectDestructor destructor, RwPluginObjectCopy copy);
RwInt32 fn_8045AAE0(RwUInt32 pluginID, RwPluginDataChunkReadCallBack read,
                    RwPluginDataChunkWriteCallBack write, RwPluginDataChunkGetSizeCallBack getSize);
RwInt32 fn_8045B2CC(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructor,
                    RwPluginObjectDestructor destructor, RwPluginObjectCopy copy);
RwInt32 fn_8045B30C(RwUInt32 pluginID, RwPluginDataChunkReadCallBack read,
                    RwPluginDataChunkWriteCallBack write, RwPluginDataChunkGetSizeCallBack getSize);

/* The mesh module's globals in the engine (0x30 bytes) */
typedef struct RpMeshGlobals {
    /* 0x00 */ RwInt16 nextSerialNum;
    /* 0x04 */ RwFreeList *triStripListEntryFreeList; /* while triangle strips are built */
    /* the primitive type of each combination of rpMESHHEADER* primitive flags, and back */
    /* 0x08 */ RwUInt8 meshFlagsToPrimType[0x1F];
    /* 0x27 */ RwUInt8 primTypeToMeshFlags[7];
} RpMeshGlobals;
CHECK_SIZEOF(RpMeshGlobals, 0x30);

/* The mesh module (inferred) */
extern RwModuleInfo lbl_805F14F0;

#define RPMESHGLOBAL(var)                                                                          \
    (RWPLUGINOFFSET(RpMeshGlobals, lbl_805F15B4, lbl_805F14F0.globalsOffset)->var)

typedef RpMesh *(*RpMeshCallBack)(RpMesh *mesh, RpMeshHeader *meshHeader, void *data);

/* meshes (inferred from their use) */
RpMeshHeader *fn_8045BF30(RwUInt32 size); /* allocates a mesh header */
RwInt16 fn_8045CA20(void);                /* the next mesh serial number */
RpMeshHeader *fn_8045C4E4(RpMeshHeader *meshHeader, RpMeshCallBack callBack, void *data);
RwStream *fn_8045C56C(const RpMeshHeader *meshHeader, const void *object, RwStream *stream,
                      const RpMaterialList *matList); /* stream write */
RpMeshHeader *fn_8045C770(RwStream *stream, const void *object,
                          const RpMaterialList *matList);                /* stream read */
RwInt32 fn_8045C9C8(const RpMeshHeader *meshHeader, const void *object); /* stream size */

/* geometry locking (inferred: bracket every edit of a geometry's vertex streams) */
RpGeometry *fn_8045916C(RpGeometry *geometry, RwInt32 lockMode);
RpGeometry *fn_804591C4(RpGeometry *geometry);

/* plugin registration with world sectors, and with worlds */
RwInt32 fn_8045F2F8(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                    RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32 fn_8045F338(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                    RwPluginDataChunkWriteCallBack writeCB,
                    RwPluginDataChunkGetSizeCallBack getSizeCB);
RwInt32 fn_80460790(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                    RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32 fn_804607D0(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                    RwPluginDataChunkWriteCallBack writeCB,
                    RwPluginDataChunkGetSizeCallBack getSizeCB);

/* GameCube: the vertex format of a geometry (0x18 bytes, reference counted), kept in the geometry
 * plugin data at lbl_805F1520. The types are GX component types and the position and texture
 * coordinate fractions are GX fractional bits (inferred). */
typedef struct RpGameCubeVertexFormat {
    /* 0x00 */ RwUInt8 posType;
    /* 0x01 */ RwUInt8 normalType;
    /* 0x02 */ RwUInt8 texCoordType[8];
    /* 0x0A */ RwUInt8 colorType;
    /* 0x0B */ RwUInt8 field_0xB;
    /* 0x0C */ RwUInt8 posFrac;
    /* 0x0D */ RwUInt8 normalNbt; /* nonzero: normals, binormals and tangents (inferred) */
    /* 0x0E */ RwUInt8 texCoordFrac[8];
    /* 0x16 */ RwUInt16 refCount;
} RpGameCubeVertexFormat;
CHECK_SIZEOF(RpGameCubeVertexFormat, 0x18);

extern RwInt32 lbl_805F1520; /* geometry plugin offset of the vertex format */

#define GAMECUBEVERTEXFORMAT(geometry)                                                             \
    (*RWPLUGINOFFSET(RpGameCubeVertexFormat *, geometry, lbl_805F1520))

extern RwInt32 lbl_805F1524; /* world plugin offset of the vertex format */

/* the world plugin offset of a world's vertex format */
#define GAMECUBEWORLDVERTEXFORMAT(world)                                                           \
    (*RWPLUGINOFFSET(RpGameCubeVertexFormat *, world, lbl_805F1524))

/* GameCube: the component types of a vertex format's positions, normals and texture coordinates */
typedef enum RpGameCubeCompType {
    rpU8 = 0,
    rpS8 = 1,
    rpU16 = 2,
    rpS16 = 3,
    rpF32 = 4,
    rpGAMECUBECOMPFLAGSFORCEENUMSIZEINT = 0x7FFFFFFF
} RpGameCubeCompType;

/* GameCube: the component types of a vertex format's prelit colours */
typedef enum RpGameCubeColorCompType {
    rpRGB565 = 0,
    rpRGB8 = 1,
    rpRGBX8 = 2,
    rpRGBA4 = 3,
    rpRGBA6 = 4,
    rpRGBA8 = 5,
    rpGAMECUBECOLORCOMPFLAGSFORCEENUMSIZEINT = 0x7FFFFFFF
} RpGameCubeColorCompType;

/* vertex formats */
RpGameCubeVertexFormat *fn_8046301C(void);     /* create */
void fn_80462FAC(RpGameCubeVertexFormat *fmt); /* initializes */
void fn_80462F7C(RpGameCubeVertexFormat *fmt, RpGameCubeCompType type,
                 RwUInt8 frac);                                                     /* positions */
void fn_80462F88(RpGameCubeVertexFormat *fmt, RpGameCubeCompType type, RwBool nbt); /* normals */
void fn_80462FA4(RpGameCubeVertexFormat *fmt, RpGameCubeColorCompType type);        /* colors */
/* texture coordinates */
void fn_80462F94(RpGameCubeVertexFormat *fmt, RwTextureCoordinateIndex index,
                 RpGameCubeCompType type, RwUInt8 frac);
void fn_80463104(RpGeometry *geometry, RpGameCubeVertexFormat *fmt); /* attach */
void fn_804630C0(RpGameCubeVertexFormat *fmt);                       /* release */
/* attaches the plugin that holds the formats of geometries and worlds: TRUE on success */
RwBool fn_80462ED4(void);

/* GameCube: a vertex descriptor of instanced data: the buffer of one GX vertex attribute, the
 * attribute, its stride, and how it is sent (the GXSetVtxDesc mode); the component format comes
 * from the geometry's RpGameCubeVertexFormat */
typedef struct RpGameCubeVertexDescriptor {
    /* 0x0 */ void *data;
    /* 0x4 */ RwUInt8 attribute; /* GX_VA_* */
    /* 0x5 */ RwUInt8 stride;
    /* 0x6 */ RwUInt8 type; /* GXAttrType: the descriptor mode, e.g. GX_INDEX8 or GX_INDEX16 */
    /* 0x7 */ RwUInt8 field_0x7;
} RpGameCubeVertexDescriptor;
CHECK_SIZEOF(RpGameCubeVertexDescriptor, 0x8);

typedef struct RpGameCubeInstanceData RpGameCubeInstanceData;

/* GameCube: a built stream: its distinct values and their number (inferred) */
typedef struct RpGameCubeBuiltStream {
    /* 0x0 */ void *data;
    /* 0x4 */ RwUInt32 count;
} RpGameCubeBuiltStream;
CHECK_SIZEOF(RpGameCubeBuiltStream, 0x8);

/* GameCube: the type of a source vertex stream's elements. The names are those of the debug build of
 * another GameCube game with this version of the library. */
typedef enum rwDataType {
    rwNADATATYPE = 0,
    rwDATATYPE_INT8 = 1,
    rwDATATYPE_INT16 = 2,
    rwDATATYPE_INT24 = 3,
    rwDATATYPE_INT32 = 4,
    rwDATATYPE_INT64 = 5,
    rwDATATYPE_REAL = 6,
    rwDATATYPE_V2D = 7,
    rwDATATYPE_V3D = 8,
    rwDATATYPE_V4D = 9,
    rwDATATYPE_RGBA = 10
} rwDataType;

/* GameCube: a source vertex stream for building instanced data: its data, the type of its elements,
 * and the other streams whose indices go with it (-1 ends the list) (inferred) */
typedef struct RpGameCubeStreamSource {
    /* 0x00 */ void *data;
    /* 0x04 */ rwDataType type;
    /* 0x08 */ RwInt8 dependencies[16];
} RpGameCubeStreamSource;
CHECK_SIZEOF(RpGameCubeStreamSource, 0x18);

/* GameCube: the duplicate values of a source stream: for each vertex, the earlier vertex with an
 * equal value, or -1 for a distinct value, and the number of distinct values (inferred) */
typedef struct RpGameCubeStreamRemap {
    /* 0x0 */ RwInt32 *remap;
    /* 0x4 */ RwUInt32 numValues;
} RpGameCubeStreamRemap;
CHECK_SIZEOF(RpGameCubeStreamRemap, 0x8);

/* building instanced data from source streams (inferred) */
RpGameCubeStreamRemap *fn_80466194(RpGameCubeStreamSource *streams, RwUInt32 numStreams,
                                   RwUInt32 numVertices);
RpGameCubeBuiltStream *fn_80465ED4(RpGameCubeStreamRemap *remaps, RpGameCubeStreamSource *streams,
                                   RwUInt32 numStreams, RwUInt32 numVertices);
/* a stream's indices of a mesh, before and after they are remapped. A debug build of another
 * GameCube game with this version of the library has both records */
typedef struct rwGCNIndexData {
    /* 0x0 */ RxVertexIndex *indices;
} rwGCNIndexData;
CHECK_SIZEOF(rwGCNIndexData, 0x4);

typedef struct rwGCNIndexDataRemapped {
    /* 0x0 */ RxVertexIndex *indices;
} rwGCNIndexDataRemapped;
CHECK_SIZEOF(rwGCNIndexDataRemapped, 0x4);

/* each stream's indices into its built values for a mesh */
rwGCNIndexDataRemapped *fn_80465CDC(RpGameCubeStreamRemap *remaps, rwGCNIndexData *indices,
                                    RwUInt32 numStreams, RwUInt32 numIndices);
/* counts the strips that a triangle strip is split into at its degenerate triangles, and the
 * indices in them; with preserveWindingOrder some degenerate triangles stay, so that every strip
 * keeps its winding */
void fn_8046D8C8(RxVertexIndex *indices, RwUInt32 numIndices, RwUInt32 *numStripsOut,
                 RwUInt32 *numIndicesOut, RwBool preserveWindingOrder);
RpGameCubeVertexFormat *fn_80462E1C(void); /* the default vertex format */

/* GameCube: a builder of GX vertex descriptors and formats (0x20 bytes, inferred); the vertex
 * attribute format and descriptor are kept in the layouts of the GX VAT A, B and C registers and
 * the VCD low and high registers */
typedef struct RpGameCubeVertexDescBuilder {
    /* 0x00 */ RwInt32 vertexFormat; /* GXVtxFmt */
    /* 0x04 */ RwUInt32 vat[3];
    /* 0x10 */ RwUInt32 vcd[2];
    /* the colours, normals and texture coordinates of the GX XF vertex specification
     * (inferred) */
    /* 0x18 */ RwUInt32 xfSpecs;
    /* 0x1C */ RwUInt8 numAttributes; /* the vertex descriptors the instanced data takes */
    /* 0x1D */ RwUInt8 field_0x1D[0x3];
} RpGameCubeVertexDescBuilder;
CHECK_SIZEOF(RpGameCubeVertexDescBuilder, 0x20);

/* the byte sizes of a vertex's attributes in a builder's format */
RwUInt32 fn_8046693C(const RpGameCubeVertexDescBuilder *builder);                  /* position */
RwUInt32 fn_804669A0(const RpGameCubeVertexDescBuilder *builder);                  /* normal */
RwUInt32 fn_804669EC(const RpGameCubeVertexDescBuilder *builder, RwUInt8 channel); /* colour */
RwUInt32 fn_80466A54(const RpGameCubeVertexDescBuilder *builder,
                     RwUInt8 set); /* texture coordinates */

void fn_8046FC1C(RpGameCubeVertexDescBuilder *builder);                       /* initializes */
void fn_8046FC48(RpGameCubeVertexDescBuilder *builder, RwInt32 vertexFormat); /* starts */
void fn_8046FC50(RpGameCubeVertexDescBuilder *builder, RwInt32 attribute, RwInt32 count,
                 RwInt32 type, RwUInt8 frac); /* sets an attribute's format */
void fn_8046FF34(RpGameCubeVertexDescBuilder *builder, RwInt32 attribute,
                 RwInt32 mode); /* sets an attribute's descriptor mode */
void fn_8047046C(RpGameCubeVertexDescBuilder *builder, RwUInt8 numAttributes); /* finishes */

/* GameCube: the source of a geometry's vertex attributes, indexed by GX attribute (inferred) */
typedef struct RpGameCubeVertexSource {
    /* 0x00 */ RwUInt32 numElements[26];
    /* 0x68 */ void *data[26];
} RpGameCubeVertexSource;
CHECK_SIZEOF(RpGameCubeVertexSource, 0xD0);

/* GameCube: the indices of a mesh's vertex attributes, indexed by GX attribute (inferred) */
typedef struct RpGameCubeIndexSource {
    /* 0x00 */ void *indices[26];
} RpGameCubeIndexSource;
CHECK_SIZEOF(RpGameCubeIndexSource, 0x68);

/* GameCube: a mesh's display list (inferred) */
typedef struct RpGameCubeDisplayList {
    /* 0x0 */ void *data;
    /* 0x4 */ RwUInt32 size;
} RpGameCubeDisplayList;
CHECK_SIZEOF(RpGameCubeDisplayList, 0x8);

/* Whether an attribute is sent as an index into an array */
#define GAMECUBEATTRIBUTEINDEXED(type) ((type) == GX_INDEX8 || (type) == GX_INDEX16)

/* building GameCube instanced data and display lists (inferred) */
RwUInt32 fn_8046EE8C(RpGameCubeVertexDescBuilder *builder); /* the vertex data header size */
RwUInt32 fn_8046B094(const RpGameCubeVertexDescBuilder *builder, RwUInt32 numStrips,
                     RwUInt32 numIndices); /* a display list's size */
RwUInt32 fn_8046EEA0(RpGameCubeVertexDescBuilder *builder, RpGameCubeVertexSource *source);
void fn_8046B0E0(RpGameCubeDisplayList *displayList, RwInt32 meshIndex, RwUInt32 size, void *data);
/* the bytes of a vertex in a display list */
RwUInt32 fn_8046ACBC(const RpGameCubeVertexDescBuilder *builder);
/* writes a mesh's display list. removeDegen: whether the indices are a triangle strip that is to be
 * split at its degenerate triangles; preserveWindingOrder: whether the strips keep the winding of
 * the triangles in it; primTypeVAT: the byte that starts each strip, the GX primitive with the
 * vertex format in its low three bits (all callers pass format 0) */
void fn_8046E594(RpGameCubeVertexDescBuilder *vtxDesc, RpGameCubeDisplayList *displayList,
                 RpGameCubeIndexSource *displayListData, RwUInt32 numIndices, RwBool removeDegen,
                 RwUInt32 stride, RwBool preserveWindingOrder, RwUInt8 primTypeVAT,
                 const RwV3d *posOrigin);
void fn_8046F208(RpGameCubeVertexDescBuilder *builder, RpGameCubeInstanceData *instance,
                 RpGameCubeVertexSource *source, void *vertexData);
/* compressedNormals: the normals are RpVertexNormal rather than RwV3d (inferred) */
void fn_8046F6CC(RpGameCubeVertexDescBuilder *builder, RpGameCubeInstanceData *instance,
                 RpGameCubeVertexSource *source, RwBool compressedNormals, const RwV3d *origin);
/* the GX draw sync token last read back from GX, also stamped on instances and rasters. Volatile:
 * the token test (fn_8049A78C) stores it and rereads it with no store in between, which only a
 * volatile object explains */
extern volatile RwUInt16 lbl_805F1678;

/* GameCube: the instanced data of a geometry that follows its resource entry: its vertex
 * descriptors, then a display list record per mesh after the variable descriptor table; only the
 * mapped members are used (inferred) */
struct RpGameCubeInstanceData {
    /* 0x00 */ RwUInt16 syncToken; /* GX draw sync token of the last draw */
    /* 0x02 */ RwUInt16 serialNum; /* of the geometry's mesh header */
    /* 0x04 */ RwUInt32 flags;
    /* 0x08 */ RwInt32 numVertexDescriptors;
    /* 0x0C */ RpGameCubeVertexDescriptor vertexDescriptors[1]; /* numVertexDescriptors entries */
};
CHECK_SIZEOF(struct RpGameCubeInstanceData, 0x14);

/* RpGameCubeInstanceData flags: the instanced prelit colours have alpha (inferred) */
#define rpGAMECUBEINSTANCEPRELITALPHA 0x1

/* The display list records of the meshes, which follow the instance's vertex descriptors.
 *
 * Matching workaround: written as the second descriptor's address plus the remaining descriptors.
 * The natural form &vertexDescriptors[numVertexDescriptors] changes the code of all five
 * consumers (fn_8044CDC4, fn_80451A6C, fn_80464A94, fn_804A2C90, fn_804A6CDC). It is right only
 * while RpGameCubeVertexDescriptor and RpGameCubeDisplayList have the same size (both 8 bytes,
 * checked above). Revisit when the instance record is mapped beyond its first descriptor. */
#define RPGAMECUBEINSTANCEDISPLAYLISTS(instance)                                                   \
    ((RpGameCubeDisplayList *)&(instance)->vertexDescriptors[1] +                                  \
     ((instance)->numVertexDescriptors - 1))

/* the next GX draw sync token. Volatile: every function that issues a token rereads it after
 * comparing it, which only a volatile object explains */
extern volatile RwUInt16 lbl_805EDF40;

/* GX draw sync tokens wrap below this */
#define rwGAMECUBEMAXSYNCTOKEN 0xE000

/* Waits until the GPU is done with the draw that used a sync token, first issuing the token if it
 * is the current one */
#define RPGAMECUBEWAITDRAWSYNC(syncToken)                                                          \
    do {                                                                                           \
        if ((syncToken) == lbl_805EDF40) {                                                         \
            GXSetDrawSync(lbl_805EDF40);                                                           \
            lbl_805EDF40 = (lbl_805EDF40 + 1) % rwGAMECUBEMAXSYNCTOKEN;                            \
        }                                                                                          \
        while (!fn_8049A78C(syncToken)) {                                                          \
        }                                                                                          \
    } while (0)

/* the material color callback a render state needs (inferred) */
typedef void (*RpGameCubeMaterialColorCallBack)(RwRGBAReal *ambient, RwRGBA *color,
                                                RwReal ambientCoef);
RpGameCubeMaterialColorCallBack fn_804655D4(RwInt32 geometryFlags, RwUInt32 lightMask,
                                            RwBool hasAmbient, RwBool prelit);

struct RxGameCubeAllInOneData;

/* GameCube: what an all-in-one node passes to its callbacks: the instanced data, and what the
 * lighting callback leaves for the render callback */
typedef struct RpGameCubeRenderMesh {
    /* 0x00 */ RwResEntry *repEntry;
    /* 0x04 */ RpMeshHeader *meshHeader; /* of the geometry; its meshes follow it */
    /* 0x08 */ RwInt32 geometryFlags;
    /* 0x0C */ RwRGBAReal ambientColor; /* (inferred) */
    /* 0x1C */ RwBool hasAmbient;       /* (inferred) */
    /* 0x20 */ RwUInt32 lightMask;
    /* 0x24 */ RwInt32 numLights;
    /* 0x28 */ struct RxGameCubeAllInOneData *nodeData; /* the node's callbacks */
} RpGameCubeRenderMesh;
CHECK_SIZEOF(RpGameCubeRenderMesh, 0x2C);

typedef RpAtomic *(*RpGameCubeInstanceCallBack)(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh);
typedef void *(*RpGameCubeLightingCallBack)(void *object, RpGameCubeRenderMesh *renderMesh);
typedef RpAtomic *(*RpGameCubeRenderCallBack)(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh);

/* GameCube: a callback of an all-in-one pipeline node, for the atomic or world sector being
 * rendered (inferred) */
typedef void *(*RxGameCubeAllInOneCallBack)(void *object, RpGameCubeRenderMesh *renderMesh);

/* GameCube: the private data of an all-in-one pipeline node (inferred) */
typedef struct RxGameCubeAllInOneData {
    /* 0x0 */ RxGameCubeAllInOneCallBack instanceCallBack;
    /* 0x4 */ RxGameCubeAllInOneCallBack reinstanceCallBack;
    /* 0x8 */ RxGameCubeAllInOneCallBack lightingCallBack;
    /* 0xC */ RxGameCubeAllInOneCallBack renderCallBack;
} RxGameCubeAllInOneData;
CHECK_SIZEOF(RxGameCubeAllInOneData, 0x10);

/* Calls one of an all-in-one node's callbacks if it is set: FALSE when it fails */
#define RXGAMECUBEALLINONECALL(callBack, object, renderMesh)                                       \
    ((callBack) == NULL || (callBack)((object), (renderMesh)) == (object))

/* setting an all-in-one node's callbacks */
void fn_80462BF0(RxPipelineNode *node, RxGameCubeAllInOneCallBack callback); /* instance */
void fn_80462BFC(RxPipelineNode *node, RxGameCubeAllInOneCallBack callback); /* reinstance */
void fn_80462C08(RxPipelineNode *node, RxGameCubeAllInOneCallBack callback); /* lighting */
void fn_80462C14(RxPipelineNode *node, RxGameCubeAllInOneCallBack callback); /* render */

/* the default render callback of atomics and world sectors */
void *fn_80462914(void *object, RpGameCubeRenderMesh *pipeData);
/* the destroy callback of GameCube instanced data: waits until the GPU is done with the resource
 * entry's instanced data */
void fn_8046288C(RwResEntry *resEntry);

typedef RpWorldSector *(*RpGameCubeSectorCallBack)(RpWorldSector *sector,
                                                   RpGameCubeRenderMesh *renderMesh);

/* creates a world sector all-in-one pipeline (inferred) */
RxPipeline *fn_80463D28(RwUInt32 pluginID, RwUInt32 pluginData,
                        RpGameCubeSectorCallBack instanceCallBack,
                        RpGameCubeSectorCallBack reinstanceCallBack,
                        RpGameCubeSectorCallBack lightingCallBack,
                        RpGameCubeSectorCallBack renderCallBack);
RpWorldSector *fn_80463DF4(RpWorldSector *sector, RpGameCubeRenderMesh *renderMesh); /* lighting */
RpWorldSector *fn_80463F10(RpWorldSector *sector, RpGameCubeRenderMesh *renderMesh); /* instance */
RxNodeDefinition *fn_804641C0(void); /* the world sector all-in-one node definition */
/* build the instanced data of a world sector in a resource entry: with each stream's distinct
 * values (the two last parameters are not used), or with every stream indexed by vertex */
RwResEntry *fn_8046CB94(RpWorld *world, RpWorldSector *sector, void *owner,
                        RwResEntry **resEntryOwner);
RwResEntry *fn_8046D4C8(RpWorld *world, RpWorldSector *sector, void *owner,
                        RwResEntry **resEntryOwner);
void *fn_804639AC(void *object, RpGameCubeRenderMesh *renderMesh); /* atomic instance */
RwBool fn_804647C8(void); /* the light plugin attachment (inferred) */

/* creates an atomic all-in-one pipeline with the plugin's callbacks, which receive the atomic
 * being rendered (inferred) */
RxPipeline *fn_8046335C(RwUInt32 pluginID, RwUInt32 pluginData,
                        RpGameCubeInstanceCallBack instanceCallBack,
                        RpGameCubeInstanceCallBack reinstanceCallBack,
                        RpGameCubeLightingCallBack lightingCallBack,
                        RpGameCubeRenderCallBack renderCallBack);
void *fn_80463428(void *object, RpGameCubeRenderMesh *renderMesh); /* the default lighting */
/* instances an atomic's vertices into its instanced data (inferred) */
RpAtomic *fn_80463840(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh);
RxNodeDefinition *fn_80463D1C(void); /* the atomic all-in-one node definition */

/* GameCube lights (inferred from their use) */
/* loads the world's directional lights with the light flags into the mesh's hardware lights and
 * adds its ambient lights to the mesh's ambient colour */
void fn_804641CC(RwUInt32 lightFlags, RpGameCubeRenderMesh *renderMesh);
void fn_804643E8(RpLight *light, RpGameCubeRenderMesh *renderMesh); /* adds a light */

/* GameCube instanced data (inferred from their use) */
/* build the instanced data of a geometry in a resource entry of its owner, the atomic or the
 * geometry itself: with each stream's distinct values, or with every stream indexed by vertex */
RwResEntry *fn_8046B79C(RpGeometry *geometry, void *owner, RwResEntry **resEntryOwner);
RwResEntry *fn_8046C0D4(RpGeometry *geometry, void *owner, RwResEntry **resEntryOwner);
/* writes an atomic's interpolated morph targets into its instanced data */
void fn_80464814(RpGeometry *geometry, RpGameCubeInstanceData *instance,
                 RpInterpolator *interpolator);
/* write a stream into instanced data in a GX component type at a stride (0 for the component size)
 * and return the size written; positions are made relative to origin - fmod(origin, 1 / scale),
 * the origin truncated toward zero to a multiple of the fixed point step */
RwUInt32 fn_80466B58(void *data, RwV3d *positions, RwInt32 type, RwInt32 numVertices,
                     RwUInt32 stride, const RwV3d *origin, RwReal scale);
RwUInt32 fn_80467BC8(void *data, RwV3d *normals, RwInt32 type, RwInt32 numVertices,
                     RwUInt32 stride);
RwUInt32 fn_804683AC(void *data, RpVertexNormal *normals, RwInt32 type, RwInt32 numVertices,
                     RwUInt32 stride); /* from compressed normals */
/* normals of a format with binormals and tangents */
RwUInt32 fn_80468ADC(void *data, RwV3d *normals, RwInt32 type, RwInt32 numVertices,
                     RwUInt32 stride);
RwUInt32 fn_804692C0(void *data, RpVertexNormal *normals, RwInt32 type, RwInt32 numVertices,
                     RwUInt32 stride);
RwUInt32 fn_804699F0(void *data, RwRGBA *colors, RwInt32 type, RwInt32 numVertices,
                     RwUInt32 stride);
RwUInt32 fn_8046A270(void *data, RwTexCoords *texCoords, RwInt32 type, RwInt32 numVertices,
                     RwUInt32 stride, RwReal scale);

/* GameCube render helpers (inferred from their use) */
/* sets the vertex descriptors and formats for a vertex format and render mesh */
void fn_80462C30(RpGameCubeVertexFormat *fmt, RpGameCubeRenderMesh *pipeData);
extern RwInt32 lbl_805EDDD8;        /* the instancing optimisation mode (inferred) */
RwInt32 fn_80462C28(void);          /* returns it */
void fn_80462C20(RwInt32 optimize); /* sets it */

void fn_804950AC(RwMatrix *matrix, RwBool normals);    /* loads the position (and normal) matrix */
void fn_80499C38(RwTexture *texture, RwInt32 stage);   /* sets a texture */
void fn_80497778(RwBool opaque);                       /* sets alpha compare for opaque textures */
void fn_80499BC8(void);                                /* called when the device starts */
RwBool fn_80497668(RwBool enable);                     /* enables or disables fog */
void fn_804978C0(RwInt32 srcBlend, RwInt32 destBlend); /* sets the GX blend mode */
void fn_80497F24(RwInt32 comp0, RwUInt8 ref0, RwInt32 op, RwInt32 comp1,
                 RwUInt8 ref1); /* sets the alpha compare directly */
void fn_80497FB4(RwRect *rect); /* sets up GX to render a raster into the raster context */
void fn_80498344(RwRaster *raster, RwRect *rect, RwBool scaled,
                 RwBool blend); /* draws a raster into the raster context */
RwBool fn_804988D4(RwRaster *raster, RwRect *rect, RwBool scaled,
                   RwBool blend);   /* renders a raster */
void fn_80498AC4(RwRaster *raster); /* sets up GX to clear a raster */
RwBool fn_804990D4(RwRaster *raster, RwRect *rect,
                   RwInt32 color); /* clears a rectangle of the raster context */

/* sets and gets a texture's GX LOD parameters (inferred) */
void fn_8049A518(RwTexture *texture, RwReal lodBias, RwBool biasClamp, RwBool edgeLOD,
                 RwInt32 maxAniso);
void fn_8049A6E4(RwTexture *texture, RwReal *lodBias, RwBool *biasClamp, RwBool *edgeLOD,
                 RwInt32 *maxAniso);

/* The GameCube raster plugin data (0x34 bytes; names inferred): the palette's TLUT object, the GX
 * texture and TLUT formats, the flags (bit 0: the pixel format has alpha), the allocated memory and
 * the 32-byte aligned texels and palette within it, the texels of the locked mip level and the
 * linear buffer it is converted through, the texture cache region, the draw sync token of the last
 * use, the highest mip level (0xFF while unknown) and the locked mip level (0xFF while unlocked) */
typedef struct RwGameCubeRasterExt {
    /* 0x00 */ GXTlutObj tlutObj;
    /* 0x0C */ RwUInt32 texFormat;  /* GXTexFmt */
    /* 0x10 */ RwUInt32 tlutFormat; /* GXTlutFmt */
    /* 0x14 */ RwUInt32 flags;
    /* 0x18 */ void *memory;
    /* 0x1C */ RwUInt8 *texels;
    /* 0x20 */ RwUInt16 *palette;
    /* 0x24 */ RwUInt8 *lockedTexels;
    /* 0x28 */ RwUInt8 *lockBuffer;
    /* 0x2C */ GXTexRegion *texRegion;
    /* 0x30 */ RwUInt16 syncToken;
    /* 0x32 */ RwUInt8 maxLevel;
    /* 0x33 */ RwUInt8 lockedLevel;
} RwGameCubeRasterExt;
CHECK_SIZEOF(RwGameCubeRasterExt, 0x34);

/* The raster plugin data flag of pixel formats with alpha */
#define rwGAMECUBERASTERHASALPHA 0x1

extern RwInt32 lbl_805F1658;                             /* raster plugin offset */
RwInt32 fn_80495558(RwRaster *raster);                   /* the bytes of all its mip levels */
RwBool fn_80496A20(RwRaster *raster, RwUInt8 numLevels); /* allocates its texels and palette */

/* The GameCube texture plugin data (0x24 bytes; names inferred): the GX texture object built from
 * the texture's raster, and flags. The low 16 bits of the flags keep the filter mode and addressing
 * the object was built with, so a texture is rebuilt when they change. */
typedef struct RwGameCubeTextureExt {
    /* 0x00 */ GXTexObj texObj;
    /* 0x20 */ RwUInt32 flags;
} RwGameCubeTextureExt;
CHECK_SIZEOF(RwGameCubeTextureExt, 0x24);

/* Texture plugin data flags (inferred names): the filter mode and addressing the texture object was
 * built with; the texture object has not been built yet (set by the plugin constructor, cleared by
 * every build, and reported as the default LOD parameters); and the texture is loaded from its
 * raster's preloaded texture cache region (GXLoadTexObjPreLoaded), keeping its own TLUT. Nothing
 * in the game sets the last flag. */
#define rwGAMECUBETEXTUREFILTERADDRESSINGMASK (rwTEXTUREFILTERMODEMASK | rwTEXTUREADDRESSINGMASK)
#define rwGAMECUBETEXTURENOTBUILT 0x01000000
#define rwGAMECUBETEXTUREPRELOADED 0x02000000

/* The GameCube device's render state cache (0x50 bytes; names inferred): the depth test and write
 * and depth compare, the cull mode, the fog (enabled, type, packed and GX colors, whether its end
 * was given, and its start, end, near and far), the blend factors, whether alpha testing is off for
 * opaque drawing, and the alpha compare (both comparisons, the operation and both references, and
 * whether it was set directly) */
typedef struct RwGameCubeRenderState {
    /* 0x00 */ RwBool zWriteEnable;
    /* 0x04 */ RwBool zTestEnable;
    /* 0x08 */ RwInt32 zCompare; /* GXCompare */
    /* 0x0C */ RwInt32 cullMode;
    /* 0x10 */ RwBool fogEnable;
    /* 0x14 */ RwInt32 fogType;
    /* 0x18 */ RwUInt32 fogColor;
    /* 0x1C */ GXColor fogColorGX;
    /* 0x20 */ RwBool fogEndSet;
    /* 0x24 */ RwReal fogStart;
    /* 0x28 */ RwReal fogEnd;
    /* 0x2C */ RwReal fogNear;
    /* 0x30 */ RwReal fogFar;
    /* 0x34 */ RwInt32 srcBlend;
    /* 0x38 */ RwInt32 destBlend;
    /* 0x3C */ RwBool opaque;
    /* 0x40 */ RwInt32 alphaComp0; /* GXCompare */
    /* 0x44 */ RwInt32 alphaComp1; /* GXCompare */
    /* 0x48 */ RwInt32 alphaOp;    /* GXAlphaOp */
    /* 0x4C */ RwUInt8 alphaRef0;
    /* 0x4D */ RwUInt8 alphaRef1;
    /* 0x4E */ RwUInt8 alphaCompareSet;
} RwGameCubeRenderState;
CHECK_SIZEOF(RwGameCubeRenderState, 0x50);

extern RwGameCubeRenderState lbl_805E3210; /* the render state cache */

#ifdef __cplusplus
}
#endif

#endif
