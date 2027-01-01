#ifndef _DOLPHIN_GX_GXSTRUCT_H_
#define _DOLPHIN_GX_GXSTRUCT_H_

#include <dolphin/gx/GXEnum.h>
#include <dolphin/vi/vitypes.h>
#include "layout_check.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _GXRenderModeObj {
    /* 0x00 */ VITVMode viTVmode;
    /* 0x04 */ u16 fbWidth;
    /* 0x06 */ u16 efbHeight;
    /* 0x08 */ u16 xfbHeight;
    /* 0x0A */ u16 viXOrigin;
    /* 0x0C */ u16 viYOrigin;
    /* 0x0E */ u16 viWidth;
    /* 0x10 */ u16 viHeight;
    /* 0x14 */ VIXFBMode xFBmode;
    /* 0x18 */ u8 field_rendering;
    /* 0x19 */ u8 aa;
    /* 0x1A */ u8 sample_pattern[12][2];
    /* 0x32 */ u8 vfilter[7];
} GXRenderModeObj;
CHECK_SIZEOF_GC(GXRenderModeObj, 0x3C);

typedef struct _GXColor {
    u8 r, g, b, a;
} GXColor;
CHECK_SIZEOF(GXColor, 0x4);

typedef struct _GXColorS10 {
    s16 r, g, b, a;
} GXColorS10;
CHECK_SIZEOF(GXColorS10, 0x8);

typedef struct _GXTexObj {
    u32 dummy[8];
} GXTexObj;
CHECK_SIZEOF(GXTexObj, 0x20);

typedef struct _GXLightObj {
    u32 dummy[16];
} GXLightObj;
CHECK_SIZEOF(GXLightObj, 0x40);

typedef struct _GXTexRegion {
    u32 dummy[4];
} GXTexRegion;
CHECK_SIZEOF(GXTexRegion, 0x10);

typedef struct _GXTlutObj {
    u32 dummy[3];
} GXTlutObj;
CHECK_SIZEOF(GXTlutObj, 0xC);

typedef struct _GXTlutRegion {
    u32 dummy[4];
} GXTlutRegion;
CHECK_SIZEOF(GXTlutRegion, 0x10);

typedef struct _GXFogAdjTable {
    u16 r[10];
} GXFogAdjTable;
CHECK_SIZEOF(GXFogAdjTable, 0x14);

typedef struct _GXVtxDescList {
    GXAttr attr;
    GXAttrType type;
} GXVtxDescList;
CHECK_SIZEOF_GC(GXVtxDescList, 0x8);

typedef struct _GXVtxAttrFmtList {
    GXAttr attr;
    GXCompCnt cnt;
    GXCompType type;
    u8 frac;
} GXVtxAttrFmtList;
CHECK_SIZEOF_GC(GXVtxAttrFmtList, 0x10);

#ifdef __cplusplus
}
#endif

#endif
