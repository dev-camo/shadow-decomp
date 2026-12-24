#ifndef RW_RPUSRDAT_H
#define RW_RPUSRDAT_H

#include "rw/rpworld.h"
#include "layout_check.h"

/* RenderWare user data (plugin ID 0x11F): named arrays of integers, reals or strings that the
 * plugin keeps for geometries, world sectors, frames, cameras, lights, materials and textures and
 * carries through their streams. A debug build of another GameCube game with this version of the
 * library has the two records with these names and members. */

#ifdef __cplusplus
extern "C" {
#endif

#define rpID_USERDATAPLUGIN 0x11F

/* The element types of a user data array */
typedef enum RpUserDataFormat {
    rpNAUSERDATAFORMAT = 0,
    rpINTUSERDATA = 1,    /* RwInt32 elements */
    rpREALUSERDATA = 2,   /* RwReal elements */
    rpSTRINGUSERDATA = 3, /* RwChar * elements, each allocated */
    rpUSERDATAFORCEENUMSIZEINT = 0x7FFFFFFF
} RpUserDataFormat;

/* A named array of user data (0x10 bytes) */
typedef struct RpUserDataArray {
    /* 0x0 */ RwChar *name;
    /* 0x4 */ RpUserDataFormat format;
    /* 0x8 */ RwInt32 numElements;
    /* 0xC */ void *data;
} RpUserDataArray;
CHECK_SIZEOF(RpUserDataArray, 0x10);

/* The user data arrays of an object: the plugin data in each object type (8 bytes) */
typedef struct RpUserDataList {
    /* 0x0 */ RwInt32 numElements;
    /* 0x4 */ RpUserDataArray *userData;
} RpUserDataList;
CHECK_SIZEOF(RpUserDataList, 0x8);

/* object accessors (inferred) */
/* the number of arrays with data */
RwInt32 RpGeometryGetUserDataArrayCount(const RpGeometry *geometry);
RpUserDataArray *RpGeometryGetUserDataArray(const RpGeometry *geometry, RwInt32 index);
RwInt32 fn_80452C04(RpWorldSector *sector); /* the number of arrays with data */
RpUserDataArray *fn_80452C4C(RpWorldSector *sector, RwInt32 index);

/* array accessors (inferred) */
RwChar *RpUserDataArrayGetName(RpUserDataArray *array);     /* name */
RwInt32 fn_80452C80(RpUserDataArray *array);                /* format */
RwInt32 fn_80452C88(RpUserDataArray *array, RwInt32 index); /* int element */
RwInt32 RpUserDataGetFormatSize(RpUserDataFormat format);   /* element size */

/* attaches the plugin to the engine and all object types */
RwBool RpUserDataPluginAttach(void);

#ifdef __cplusplus
}
#endif

#endif
