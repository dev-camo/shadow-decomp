#ifndef RW_RTCHARSET_H
#define RW_RTCHARSET_H

#include "rw/rwcore.h"
#include "layout_check.h"

/* RenderWare character set toolkit: a raster holding a built-in bitmap font, and printing strings
 * with it as 2D immediate mode quads. The two records below and their members have the names of a
 * debug build of another GameCube game with this version of the library. */

#ifdef __cplusplus
extern "C" {
#endif

/* The toolkit's plugin ID, for its errors and memory hints (inferred) */
#define rwID_CHARSET 0x180

/* A character set is a raster holding the font's characters */
typedef RwRaster RtCharset;

/* The metrics of the font and its layout in the raster (0x1C bytes) */
typedef struct RtCharsetDesc {
    /* 0x00 */ RwInt32 width;           /* of a character */
    /* 0x04 */ RwInt32 height;          /* of a character */
    /* 0x08 */ RwInt32 width_internal;  /* of a character's cell in the raster */
    /* 0x0C */ RwInt32 height_internal; /* of a character's cell in the raster */
    /* 0x10 */ RwInt32 count;           /* the characters, from the space up */
    /* 0x14 */ RwInt32 tilewidth;       /* the cells across the raster */
    /* 0x18 */ RwInt32 tileheight;      /* the rows of cells in the raster */
} RtCharsetDesc;
CHECK_SIZEOF(RtCharsetDesc, 0x1C);

/* The buffered printing state, held between opening and closing the toolkit (0x14 bytes) */
typedef struct _RtCharsetBuffer {
    /* 0x00 */ RwBool initialised;
    /* 0x04 */ RtCharset *charSet;
    /* 0x08 */ RwUInt32 numChars;
    /* 0x0C */ RwIm2DVertex *vertices;
    /* 0x10 */ RwImVertexIndex *indices;
} RtCharsetBuffer;
CHECK_SIZEOF(RtCharsetBuffer, 0x14);

extern RtCharsetBuffer lbl_8056DD68;

/* the toolkit (inferred) */
RwInt32 fn_8047832C(const RwChar *string, RwUInt32 count, RtCharset *charSet, RwInt32 x, RwInt32 y,
                    RwIm2DVertex *vertices, RwImVertexIndex *indices, RwImVertexIndex baseIndex,
                    RwBool hideSpaces); /* fills a string's quads */
RtCharset *fn_80478700(RtCharset *charSet, const RwChar *string, RwInt32 x,
                       RwInt32 y); /* prints a string */
RtCharset *fn_80478AC8(RtCharset *charSet, const RwChar *string, RwInt32 x,
                       RwInt32 y); /* forwards to fn_80478700 */
const RwUInt8 *fn_80478AE8(RtCharsetDesc *desc,
                           RwInt32 *rasSize); /* the font, its metrics and raster size */
RtCharset *fn_80478B5C(RtCharset *charSet, RtCharsetDesc *desc); /* gets the metrics */
RtCharset *fn_80478C14(RtCharset *charSet, const RwRGBA *foreGround,
                       const RwRGBA *backGround); /* draws the font in two colours */
RwBool RtCharsetDestroy(RtCharset *charSet);
RtCharset *fn_80478DE0(const RwRGBA *foreGround, const RwRGBA *backGround); /* creates */
void fn_80478F00(void);                                                     /* closes */
RwBool fn_80478F74(void);                                                   /* opens */

#ifdef __cplusplus
}
#endif

#endif
