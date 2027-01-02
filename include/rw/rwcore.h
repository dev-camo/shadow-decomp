#ifndef RW_RWCORE_H
#define RW_RWCORE_H

#include <dolphin/types.h>
#ifdef __cplusplus
/* MSL's headers, which the C++ units built with cflags_csd or cflags_game_cpp search in place of
 * include/libc, have no stdarg.h. */
#include <cstdarg>
#else
#include <stdarg.h>
#endif
#include "layout_check.h"

/* RenderWare Graphics 3.7 (stream chunk version 0x37002), linked into the game. Only what the
 * recovered RenderWare code uses is declared.
 *
 * This holds for the library's other headers and its source files too: source files, records, their
 * members, enumerations, functions with their parameters and variables, and global data have their
 * original names where public sources give them: the debug information of another GameCube game
 * with this version of the library (github.com/seilc/hidwarfs, the Ratatouille prototype of January
 * 18, 2006; "the debug build" in comments), the symbol maps of such games (seilc/rat,
 * seilc/incredibles, seilc/rotu and bfbbdecomp/tssm) and, for what these lack, symbol lists of
 * other games. docs/PROVENANCE.md credits all of them. The names of macros, of callback types and
 * of the records that these sources lack follow RenderWare's conventions or are inferred from the
 * code that uses them. Other functions and data keep placeholder names.
 *
 * The game's image does not have every function of these files: the compiler expanded many of them
 * where they are called, and the linker dropped their copies and the functions that nothing calls.
 * They have their names from the same sources. The comment of a function says so where the function
 * is inferred or known from another release of this game. */

#ifdef __cplusplus
extern "C" {
#endif

/* RenderWare's basic types */
typedef int RwInt32;
typedef unsigned int RwUInt32;
typedef short RwInt16;
typedef unsigned short RwUInt16;
typedef unsigned char RwUInt8;
typedef signed char RwInt8;
typedef long long RwInt64;
typedef unsigned long long RwUInt64;
typedef float RwReal;
typedef RwInt32 RwBool;

/* A real's bits, which compare like the real by sign (RenderWare's volatile members keep each test
 * reading memory) */
typedef union RwSplitBits {
    RwReal nReal;
    volatile RwInt32 nInt;
    volatile RwUInt32 nUInt;
} RwSplitBits;
CHECK_SIZEOF(RwSplitBits, 0x4);
typedef char RwChar;

/* The PS2 loads the rows of a matrix as quadwords (RwMatrixMultiply, 0x2269E8 in the PS2 release
 * (SLUS-21261)), so its matrices and 2D vertices are aligned to 16 bytes. */
#ifdef PLATFORM_PS2
#define RW_QUADWORD_ALIGN ATTRIBUTE_ALIGN(16)
#else
#define RW_QUADWORD_ALIGN
#endif

#define RW_STREAM_VERSION 0x37002
#define RW_STREAM_BUILD 0x37
#define rwLIBRARYBASEVERSION 0x35000 /* the oldest stream version that is read */

/* chunk IDs */
#define rwID_STRUCT 0x1
#define rwID_STRING 0x2
#define rwID_EXTENSION 0x3
#define rwID_CAMERA 0x5
#define rwID_TEXTURE 0x6
#define rwID_MATERIAL 0x7
#define rwID_MATLIST 0x8
#define rwID_ATOMICSECT 0x9
#define rwID_PLANESECT 0xA
#define rwID_WORLD 0xB
#define rwID_MATRIX 0xD
#define rwID_FRAMELIST 0xE
#define rwID_GEOMETRY 0xF
#define rwID_CLUMP 0x10
#define rwID_LIGHT 0x12
#define rwID_UNICODESTRING 0x13
#define rwID_ATOMIC 0x14
#define rwID_TEXTURENATIVE 0x15
#define rwID_TEXDICTIONARY 0x16
#define rwID_IMAGE 0x18
#define rwID_GEOMETRYLIST 0x1A
#define rwID_RIGHTTORENDER 0x1F
#define rwID_COREPLUGIN 0x1  /* the core's plugin ID, also used for its errors */
#define rwCHUNKHEADERSIZE 12 /* the bytes of a chunk header in a stream */

/* the core's module IDs, which the engine registers its modules' plugins under (inferred) */
#define rwID_VECTORMODULE 0x401
#define rwID_MATRIXMODULE 0x402
#define rwID_FRAMEMODULE 0x403
#define rwID_STREAMMODULE 0x404
#define rwID_CAMERAMODULE 0x405
#define rwID_IMAGEMODULE 0x406
#define rwID_RASTERMODULE 0x407
#define rwID_TEXTUREMODULE 0x408
#define rwID_PIPEMODULE 0x409
#define rwID_IMMEDIATEMODULE 0x40A
#define rwID_RESOURCESMODULE 0x40B
#define rwID_DEVICEMODULE 0x40C /* the raster and texture plugin data are registered with it */
#define rwID_COLORMODULE 0x40D
#define rwID_ERRORMODULE 0x40F
#define rwID_DRIVERMODULE 0x411 /* raster memory, the frame buffers and palette quantizer nodes */
#define rwID_CHUNKGROUPMODULE 0x412 /* only creates and destroys a free list of 33-byte entries */

/* RwObject types of the core's objects */
#define rwFRAME 0
#define rwCAMERA 4
#define rwTEXDICTIONARY 6

/* pi as a single precision constant */
#define rwPI 3.1415926535f

/* memory hints: how long an allocation lives, whether it is resized, and the chunk ID of what it
 * is for in the low bits */
#define rwMEMHINTDUR_FUNCTION 0x10000
#define rwMEMHINTDUR_EVENT 0x30000
#define rwMEMHINTDUR_GLOBAL 0x40000
#define rwMEMHINTFLAG_RESIZABLE 0x1000000

/* The platforms that platform-specific data is for */
typedef enum RwPlatformID {
    rwID_PCD3D7 = 1,
    rwID_PCOGL = 2,
    rwID_MAC = 3,
    rwID_PS2 = 4,
    rwID_XBOX = 5,
    rwID_GAMECUBE = 6,
    rwID_SOFTRAS = 7,
    rwID_PCD3D8 = 8,
    rwID_PCD3D9 = 9,
    rwPLATFROMIDFORCEENUMSIZEINT = 0x7FFFFFFF
} RwPlatformID;

/* Errors the core reports with its plugin ID. Names marked inferred are inferred from where the
 * codes are reported. */
#define E_RW_NOERROR 0x80000000            /* no error is pending */
#define E_RW_BADENGINESTATE 0x80000001     /* the engine is not in the needed status (inferred) */
#define E_RW_FILEOPEN 0x80000002           /* reported with the file name (inferred) */
#define E_RW_BADPARAM 0x80000003           /* an invalid argument, with a message (inferred) */
#define E_RW_BADVERSION 0x80000004         /* a chunk version that cannot be read */
#define E_RW_INVIMAGEDEPTH 0x80000008      /* an image depth is not supported (inferred) */
#define E_RW_INVIMAGEFORMAT 0x80000009     /* an image format is not supported (inferred) */
#define E_RW_INVIMAGESIZE 0x8000000A       /* the image and mask sizes differ (inferred) */
#define E_RW_INVRASTERDEPTH 0x8000000C     /* a raster depth is not supported (inferred) */
#define E_RW_INVRASTERFORMAT 0x8000000D    /* a raster format or type is not supported (inferred) */
#define E_RW_INVRASTERLOCKREQ 0x8000000E   /* a raster cannot be locked as requested (inferred) */
#define E_RW_INVRASTERUNLOCKREQ 0x80000011 /* a raster cannot be unlocked (inferred) */
#define E_RW_NOMEM 0x80000013              /* reported with the size that could not be allocated */
#define E_RW_NULLP 0x80000016              /* a required argument is NULL */
#define E_RW_PLUGININIT 0x80000017         /* plugins cannot be registered now (inferred) */
#define E_RW_PLUGINNOTINIT 0x80000018      /* used before its module is ready (inferred) */
#define E_RW_READ 0x8000001A               /* reading a stream failed */
#define E_RW_WRITE 0x8000001C              /* writing a file stream failed (inferred) */
#define E_RW_STRINGTRUNCATED 0x8000001E    /* with the string, its limit and the cut (inferred) */
#define E_RW_DEBUGMESSAGE 0x2              /* reported with a message (inferred) */
#define E_RW_ENDOFSTREAM 0x5               /* reading or skipping past the end (inferred) */
#define E_RW_RESOURCEENTRYALLOC 0xC        /* a resource entry could not be allocated (inferred) */
#define E_RW_BADACCESSTYPE 0xD             /* not one of RwStreamAccessType (inferred) */
#define E_RW_BADSTREAMTYPE 0xE             /* not one of RwStreamType (inferred) */
#define E_RW_READTEXMASK 0x16              /* a texture could not be read by its name and mask */
#define E_RW_DEVICEERROR 0x18              /* with the device request that failed (inferred) */
#define E_RW_ZEROLENGTH 0x19               /* normalizing a vector of length 0 (inferred) */

/* pipeline errors of the core (inferred from where they are reported) */
#define E_RX_CYCLICPIPELINE 0x1C
#define E_RX_DEP_DEPENDENCIESMISMATCH 0x1D /* an output does not create a required cluster */
#define E_RX_DEP_DUPLICATECLUSTERDEFS 0x1E /* a node lists a cluster of interest twice */
#define E_RX_DEP_NULLCLUSTERDEF 0x1F       /* a cluster of interest has no definition */
#define E_RX_DEP_OUTOFMEMORY 0x20          /* the dependency pass ran out of scratch space */
#define E_RX_FRAGMENTEDPIPELINE 0x22       /* a node other than the entry point has no input */
#define E_RX_IM3DNOTACTIVE 0x23            /* no immediate mode 3D transform is active */
#define E_RX_INVALIDENTRYPOINT 0x24
#define E_RX_INVALIDPRIMTYPE 0x25
#define E_RX_NODETOOMANYCLUSTERSOFINTEREST 0x28
#define E_RX_NODETOOMANYOUTPUTS 0x29
#define E_RX_PIPELINETOOMANYNODES 0x2A
#define E_RX_TOOMANYVERTS 0x32
#define E_RX_UNLOCKEDPIPE 0x34 /* the pipeline must be locked */

typedef struct RwFreeList RwFreeList;

/* The kinds of primitive */
typedef enum RwPrimitiveType {
    rwPRIMTYPENAPRIMTYPE = 0,
    rwPRIMTYPELINELIST = 1,
    rwPRIMTYPEPOLYLINE = 2,
    rwPRIMTYPETRILIST = 3,
    rwPRIMTYPETRISTRIP = 4,
    rwPRIMTYPETRIFAN = 5,
    rwPRIMTYPEPOINTLIST = 6,
    rwPRIMITIVETYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RwPrimitiveType;

typedef struct RwCamera RwCamera;

/* The render states (RwRenderStateSet/RwRenderStateGet) */
typedef enum RwRenderState {
    rwRENDERSTATENARENDERSTATE = 0,
    rwRENDERSTATETEXTURERASTER = 1,
    rwRENDERSTATETEXTUREADDRESS = 2,
    rwRENDERSTATETEXTUREADDRESSU = 3,
    rwRENDERSTATETEXTUREADDRESSV = 4,
    rwRENDERSTATETEXTUREPERSPECTIVE = 5,
    rwRENDERSTATEZTESTENABLE = 6,
    rwRENDERSTATESHADEMODE = 7,
    rwRENDERSTATEZWRITEENABLE = 8,
    rwRENDERSTATETEXTUREFILTER = 9,
    rwRENDERSTATESRCBLEND = 10,
    rwRENDERSTATEDESTBLEND = 11,
    rwRENDERSTATEVERTEXALPHAENABLE = 12,
    rwRENDERSTATEBORDERCOLOR = 13,
    rwRENDERSTATEFOGENABLE = 14,
    rwRENDERSTATEFOGCOLOR = 15,
    rwRENDERSTATEFOGTYPE = 16,
    rwRENDERSTATEFOGDENSITY = 17,
    rwRENDERSTATECULLMODE = 20,
    rwRENDERSTATESTENCILENABLE = 21,
    rwRENDERSTATESTENCILFAIL = 22,
    rwRENDERSTATESTENCILZFAIL = 23,
    rwRENDERSTATESTENCILPASS = 24,
    rwRENDERSTATESTENCILFUNCTION = 25,
    rwRENDERSTATESTENCILFUNCTIONREF = 26,
    rwRENDERSTATESTENCILFUNCTIONMASK = 27,
    rwRENDERSTATESTENCILFUNCTIONWRITEMASK = 28,
    rwRENDERSTATEALPHATESTFUNCTION = 29,
    rwRENDERSTATEALPHATESTFUNCTIONREF = 30,
    rwRENDERSTATEFORCEENUMSIZEINT = 0x7FFFFFFF
} RwRenderState;

/* How a texture is filtered (rwRENDERSTATETEXTUREFILTER) */
typedef enum RwTextureFilterMode {
    rwFILTERNAFILTERMODE = 0,
    rwFILTERNEAREST = 1,
    rwFILTERLINEAR = 2,
    rwFILTERMIPNEAREST = 3,
    rwFILTERMIPLINEAR = 4,
    rwFILTERLINEARMIPNEAREST = 5,
    rwFILTERLINEARMIPLINEAR = 6,
    rwTEXTUREFILTERMODEFORCEENUMSIZEINT = 0x7FFFFFFF
} RwTextureFilterMode;

/* What a texture shows beyond its edges (rwRENDERSTATETEXTUREADDRESS) */
typedef enum RwTextureAddressMode {
    rwTEXTUREADDRESSNATEXTUREADDRESS = 0,
    rwTEXTUREADDRESSWRAP = 1,
    rwTEXTUREADDRESSMIRROR = 2,
    rwTEXTUREADDRESSCLAMP = 3,
    rwTEXTUREADDRESSBORDER = 4,
    rwTEXTUREADDRESSMODEFORCEENUMSIZEINT = 0x7FFFFFFF
} RwTextureAddressMode;

/* How a triangle gets its colour from its vertices (rwRENDERSTATESHADEMODE) */
typedef enum RwShadeMode {
    rwSHADEMODENASHADEMODE = 0,
    rwSHADEMODEFLAT = 1,
    rwSHADEMODEGOURAUD = 2,
    rwSHADEMODEFORCEENUMSIZEINT = 0x7FFFFFFF
} RwShadeMode;

/* How the fog grows with the distance (rwRENDERSTATEFOGTYPE) */
typedef enum RwFogType {
    rwFOGTYPENAFOGTYPE = 0,
    rwFOGTYPELINEAR = 1,
    rwFOGTYPEEXPONENTIAL = 2,
    rwFOGTYPEEXPONENTIAL2 = 3,
    rwFOGTYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RwFogType;

/* The factors of the blended colours (rwRENDERSTATESRCBLEND, rwRENDERSTATEDESTBLEND) */
typedef enum RwBlendFunction {
    rwBLENDNABLEND = 0,
    rwBLENDZERO = 1,
    rwBLENDONE = 2,
    rwBLENDSRCCOLOR = 3,
    rwBLENDINVSRCCOLOR = 4,
    rwBLENDSRCALPHA = 5,
    rwBLENDINVSRCALPHA = 6,
    rwBLENDDESTALPHA = 7,
    rwBLENDINVDESTALPHA = 8,
    rwBLENDDESTCOLOR = 9,
    rwBLENDINVDESTCOLOR = 10,
    rwBLENDSRCALPHASAT = 11,
    rwBLENDFUNCTIONFORCEENUMSIZEINT = 0x7FFFFFFF
} RwBlendFunction;

/* Which triangles are left out (rwRENDERSTATECULLMODE) */
typedef enum RwCullMode {
    rwCULLMODENACULLMODE = 0,
    rwCULLMODECULLNONE = 1,
    rwCULLMODECULLBACK = 2,
    rwCULLMODECULLFRONT = 3,
    rwCULLMODEFORCEENUMSIZEINT = 0x7FFFFFFF
} RwCullMode;

/* The comparison of an alpha test: the state of rwRENDERSTATEALPHATESTFUNCTION */
typedef enum RwAlphaTestFunction {
    rwALPHATESTFUNCTIONNAALPHATESTFUNCTION = 0,
    rwALPHATESTFUNCTIONNEVER = 1,
    rwALPHATESTFUNCTIONLESS = 2,
    rwALPHATESTFUNCTIONEQUAL = 3,
    rwALPHATESTFUNCTIONLESSEQUAL = 4,
    rwALPHATESTFUNCTIONGREATER = 5,
    rwALPHATESTFUNCTIONNOTEQUAL = 6,
    rwALPHATESTFUNCTIONGREATEREQUAL = 7,
    rwALPHATESTFUNCTIONALWAYS = 8,
    rwALPHATESTFUNCTIONFORCEENUMSIZEINT = 0x7FFFFFFF
} RwAlphaTestFunction;

/* A set of texture coordinates, counted from 1 */
typedef enum RwTextureCoordinateIndex {
    rwNARWTEXTURECOORDINATEINDEX = 0,
    rwTEXTURECOORDINATEINDEX0 = 1,
    rwTEXTURECOORDINATEINDEX1 = 2,
    rwTEXTURECOORDINATEINDEX2 = 3,
    rwTEXTURECOORDINATEINDEX3 = 4,
    rwTEXTURECOORDINATEINDEX4 = 5,
    rwTEXTURECOORDINATEINDEX5 = 6,
    rwTEXTURECOORDINATEINDEX6 = 7,
    rwTEXTURECOORDINATEINDEX7 = 8,
    rwTEXTURECOORDINATEINDEXFORCEENUMSIZEINT = 0x7FFFFFFF
} RwTextureCoordinateIndex;

/* a texture's filter mode and addressing in its filterAddressing word */
#define rwTEXTUREFILTERMODEMASK 0x000000FF
#define rwTEXTUREADDRESSINGUMASK 0x00000F00
#define rwTEXTUREADDRESSINGVMASK 0x0000F000
#define rwTEXTUREADDRESSINGMASK 0x0000FF00

/* A texture's filter mode and addressing */
#define RwTextureSetFilterMode(texture, filtering)                                                 \
    ((texture)->filterAddressing = ((texture)->filterAddressing & ~rwTEXTUREFILTERMODEMASK) |      \
                                   ((filtering) & rwTEXTUREFILTERMODEMASK))
#define RwTextureGetFilterMode(texture)                                                            \
    ((RwTextureFilterMode)((texture)->filterAddressing & rwTEXTUREFILTERMODEMASK))
#define RwTextureSetAddressing(texture, addressing)                                                \
    ((texture)->filterAddressing = ((texture)->filterAddressing & ~rwTEXTUREADDRESSINGMASK) |      \
                                   ((((addressing) << 8) & rwTEXTUREADDRESSINGUMASK) |             \
                                    (((addressing) << 12) & rwTEXTUREADDRESSINGVMASK)))
#define RwTextureSetAddressingU(texture, addressing)                                               \
    ((texture)->filterAddressing = ((texture)->filterAddressing & ~rwTEXTUREADDRESSINGUMASK) |     \
                                   (((addressing) << 8) & rwTEXTUREADDRESSINGUMASK))
#define RwTextureSetAddressingV(texture, addressing)                                               \
    ((texture)->filterAddressing = ((texture)->filterAddressing & ~rwTEXTUREADDRESSINGVMASK) |     \
                                   (((addressing) << 12) & rwTEXTUREADDRESSINGVMASK))
#define RwTextureGetAddressingU(texture)                                                           \
    ((RwTextureAddressMode)(((texture)->filterAddressing & rwTEXTUREADDRESSINGUMASK) >> 8))
#define RwTextureGetAddressingV(texture)                                                           \
    ((RwTextureAddressMode)(((texture)->filterAddressing & rwTEXTUREADDRESSINGVMASK) >> 12))
/* The addressing of both directions, or rwTEXTUREADDRESSNATEXTUREADDRESS when they differ */
#define RwTextureGetAddressing(texture)                                                            \
    ((((texture)->filterAddressing & rwTEXTUREADDRESSINGUMASK) >> 8) ==                            \
             (((texture)->filterAddressing & rwTEXTUREADDRESSINGVMASK) >> 12)                      \
         ? RwTextureGetAddressingV(texture)                                                        \
         : rwTEXTUREADDRESSNATEXTUREADDRESS)

/* The pixel formats of rasters, and the flags for palettes and mipmaps */
typedef enum RwRasterFormat {
    rwRASTERFORMATDEFAULT = 0x0000,
    rwRASTERFORMAT1555 = 0x0100,
    rwRASTERFORMAT565 = 0x0200,
    rwRASTERFORMAT4444 = 0x0300,
    rwRASTERFORMATLUM8 = 0x0400,
    rwRASTERFORMAT8888 = 0x0500,
    rwRASTERFORMAT888 = 0x0600,
    rwRASTERFORMAT16 = 0x0700,
    rwRASTERFORMAT24 = 0x0800,
    rwRASTERFORMAT32 = 0x0900,
    rwRASTERFORMAT555 = 0x0A00,
    rwRASTERFORMATAUTOMIPMAP = 0x1000,
    rwRASTERFORMATPAL8 = 0x2000,
    rwRASTERFORMATPAL4 = 0x4000,
    rwRASTERFORMATMIPMAP = 0x8000,
    rwRASTERFORMATPIXELFORMATMASK = 0x0F00,
    rwRASTERFORMATMASK = 0xFF00,
    rwRASTERFORMATFORCEENUMSIZEINT = 0x7FFFFFFF
} RwRasterFormat;

#define rwRASTERFORMATPALMASK (rwRASTERFORMATPAL8 | rwRASTERFORMATPAL4)

/* the raster flag of rasters created without their own pixels */
#define rwRASTERDONTALLOCATE 0x80

/* raster types: the low bits of a raster's flags */
#define rwRASTERTYPENORMAL 0x0
#define rwRASTERTYPEZBUFFER 0x1
#define rwRASTERTYPECAMERA 0x2
#define rwRASTERTYPETEXTURE 0x4
#define rwRASTERTYPECAMERATEXTURE 0x5
#define rwRASTERTYPEMASK 0x7
#define rwRASTERFLAGSMASK 0xF8 /* the flags above the raster type */

/* A raster type RenderWare does not define; the driver's switches name it explicitly */
#define RASTERTYPEUNDEFINED 0x3

/* raster private flags: whether the pixels are gamma corrected and which parts of a raster are
 * locked */
#define rwRASTERGAMMACORRECTED 0x01
#define rwRASTERPIXELLOCKEDREAD 0x02
#define rwRASTERPIXELLOCKEDWRITE 0x04
#define rwRASTERPALETTELOCKEDREAD 0x08
#define rwRASTERPALETTELOCKEDWRITE 0x10
#define rwRASTERPIXELLOCKEDRAW 0x20
#define rwRASTERPIXELLOCKED (rwRASTERPIXELLOCKEDREAD | rwRASTERPIXELLOCKEDWRITE)
#define rwRASTERPALETTELOCKED (rwRASTERPALETTELOCKEDREAD | rwRASTERPALETTELOCKEDWRITE)

/* raster lock modes */
#define rwRASTERLOCKWRITE 0x1
#define rwRASTERLOCKREAD 0x2
#define rwRASTERLOCKNOFETCH 0x4
#define rwRASTERLOCKRAW 0x8

#define RwRasterGetFormat(raster) (((raster)->cFormat & (rwRASTERFORMATMASK >> 8)) << 8)

typedef struct RwIm2DVertex RwIm2DVertex;

/* The device the engine renders with (0x38 bytes) */
typedef struct RwDevice {
    /* 0x00 */ RwReal gammaCorrection;
    /* 0x04 */ RwBool (*fpSystem)(RwInt32 request, void *out, void *inOut, RwInt32 numIn);
    /* 0x08 */ RwReal zBufferNear; /* the screen depth of 2D immediate mode vertices */
    /* 0x0C */ RwReal zBufferFar;
    /* 0x10 */ RwBool (*fpRenderStateSet)(RwRenderState state, void *value);
    /* 0x14 */ RwBool (*fpRenderStateGet)(RwRenderState state, void *value);
    /* 0x18 */ RwBool (*fpIm2DRenderLine)(RwIm2DVertex *vertices, RwInt32 numVertices,
                                          RwInt32 vert1, RwInt32 vert2);
    /* 0x1C */ RwBool (*fpIm2DRenderTriangle)(RwIm2DVertex *vertices, RwInt32 numVertices,
                                              RwInt32 vert1, RwInt32 vert2, RwInt32 vert3);
    /* 0x20 */ RwBool (*fpIm2DRenderPrimitive)(RwPrimitiveType primType, RwIm2DVertex *vertices,
                                               RwInt32 numVertices);
    /* 0x24 */ RwBool (*fpIm2DRenderIndexedPrimitive)(RwPrimitiveType primType,
                                                      RwIm2DVertex *vertices, RwInt32 numVertices,
                                                      RwUInt16 *indices, RwInt32 numIndices);
    /* 0x28 */ RwBool (*fpIm3DRenderLine)(RwInt32 vert1, RwInt32 vert2);
    /* 0x2C */ RwBool (*fpIm3DRenderTriangle)(RwInt32 vert1, RwInt32 vert2, RwInt32 vert3);
    /* 0x30 */ RwBool (*fpIm3DRenderPrimitive)(RwPrimitiveType primType);
    /* 0x34 */ RwBool (*fpIm3DRenderIndexedPrimitive)(RwPrimitiveType primType, RwUInt16 *indices,
                                                      RwInt32 numIndices);
} RwDevice;
CHECK_SIZEOF(RwDevice, 0x38);

/* The string functions the engine uses (0x44 bytes) */
typedef struct RwStringFunctions {
    /* 0x00 */ RwInt32 (*vecSprintf)(RwChar *buffer, const RwChar *format, ...);
    /* 0x04 */ RwInt32 (*vecVsprintf)(RwChar *buffer, const RwChar *format, va_list argptr);
    /* 0x08 */ RwChar *(*vecStrcpy)(RwChar *dst, const RwChar *src);
    /* 0x0C */ RwChar *(*vecStrncpy)(RwChar *dst, const RwChar *src, size_t n);
    /* 0x10 */ RwChar *(*vecStrcat)(RwChar *dst, const RwChar *src);
    /* 0x14 */ RwChar *(*vecStrncat)(RwChar *dst, const RwChar *src, size_t n);
    /* 0x18 */ RwChar *(*vecStrrchr)(const RwChar *string, RwInt32 findThis);
    /* 0x1C */ RwChar *(*vecStrchr)(const RwChar *string, RwInt32 findThis);
    /* 0x20 */ RwChar *(*vecStrstr)(const RwChar *string, const RwChar *findThis);
    /* 0x24 */ RwInt32 (*vecStrcmp)(const RwChar *string1, const RwChar *string2);
    /* 0x28 */ RwInt32 (*vecStrncmp)(const RwChar *string1, const RwChar *string2, size_t n);
    /* 0x2C */ RwInt32 (*vecStricmp)(const RwChar *string1, const RwChar *string2);
    /* 0x30 */ size_t (*vecStrlen)(const RwChar *string);
    /* 0x34 */ RwChar *(*vecStrupr)(RwChar *string);
    /* 0x38 */ RwChar *(*vecStrlwr)(RwChar *string);
    /* 0x3C */ RwChar *(*vecStrtok)(RwChar *string, const RwChar *delimit);
    /* 0x40 */ RwInt32 (*vecSscanf)(const RwChar *buffer, const RwChar *format, ...);
} RwStringFunctions;
CHECK_SIZEOF(RwStringFunctions, 0x44);

/* The memory functions the engine allocates with */
typedef struct RwMemoryFunctions {
    /* 0x0 */ void *(*rwmalloc)(size_t size, RwUInt32 hint);
    /* 0x4 */ void (*rwfree)(void *mem);
    /* 0x8 */ void *(*rwrealloc)(void *mem, size_t newSize, RwUInt32 hint);
    /* 0xC */ void *(*rwcalloc)(size_t numObj, size_t sizeObj, RwUInt32 hint);
} RwMemoryFunctions;
CHECK_SIZEOF(RwMemoryFunctions, 0x10);

/* A link of a doubly linked list */
typedef struct RwLLLink {
    /* 0x0 */ struct RwLLLink *next;
    /* 0x4 */ struct RwLLLink *prev;
} RwLLLink;
CHECK_SIZEOF(RwLLLink, 0x8);

/* A doubly linked list: its link is the head and the tail sentinel */
typedef struct RwLinkList {
    /* 0x0 */ RwLLLink link;
} RwLinkList;
CHECK_SIZEOF(RwLinkList, 0x8);

/* A link of a singly linked list */
typedef struct RwSLLink {
    /* 0x0 */ struct RwSLLink *next;
} RwSLLink;
CHECK_SIZEOF(RwSLLink, 0x4);

/* A singly linked list: its link points to the first entry, and the last entry's to NULL */
typedef struct RwSingleList {
    /* 0x0 */ RwSLLink link;
} RwSingleList;
CHECK_SIZEOF(RwSingleList, 0x4);

/* A device's standard function (RwStandard): out, inOut and numIn depend on the function */
typedef RwBool (*RwStandardFunc)(void *out, void *inOut, RwInt32 numIn);

/* device system requests (RwCoreDeviceSystemFn) */
#define rwDEVICESYSTEMOPEN 0x00
#define rwDEVICESYSTEMCLOSE 0x01
#define rwDEVICESYSTEMSTART 0x02
#define rwDEVICESYSTEMSTOP 0x03
#define rwDEVICESYSTEMREGISTER 0x04
#define rwDEVICESYSTEMGETNUMMODES 0x05
#define rwDEVICESYSTEMGETMODEINFO 0x06
#define rwDEVICESYSTEMUSEMODE 0x07
#define rwDEVICESYSTEMFOCUS 0x08
#define rwDEVICESYSTEMINITPIPELINE 0x09
#define rwDEVICESYSTEMGETMODE 0x0A
#define rwDEVICESYSTEMSTANDARDS 0x0B
#define rwDEVICESYSTEMGETNUMSUBSYSTEMS 0x0D
#define rwDEVICESYSTEMGETSUBSYSTEMINFO 0x0E
#define rwDEVICESYSTEMGETCURRENTSUBSYSTEM 0x0F
#define rwDEVICESYSTEMSETSUBSYSTEM 0x10
#define rwDEVICESYSTEMFINALIZESTART 0x11
#define rwDEVICESYSTEMINITIATESTOP 0x12
#define rwDEVICESYSTEMGETMAXTEXTURESIZE 0x13
#define rwDEVICESYSTEMGETID 0x16

/* the device's standard functions: indices into RwGlobals::stdFunc */
#define rwSTANDARDCAMERABEGINUPDATE 1
#define rwSTANDARDRGBTOPIXEL 2
#define rwSTANDARDPIXELTORGB 3
#define rwSTANDARDRASTERCREATE 4
#define rwSTANDARDRASTERDESTROY 5
#define rwSTANDARDIMAGEGETRASTER 6
#define rwSTANDARDRASTERSETIMAGE 7
#define rwSTANDARDTEXTURESETRASTER 8
#define rwSTANDARDIMAGEFINDRASTERFORMAT 9
#define rwSTANDARDCAMERAENDUPDATE 10
#define rwSTANDARDSETRASTERCONTEXT 11
#define rwSTANDARDRASTERSUBRASTER 12
#define rwSTANDARDRASTERCLEARRECT 13
#define rwSTANDARDRASTERCLEAR 14
#define rwSTANDARDRASTERLOCK 15
#define rwSTANDARDRASTERUNLOCK 16
#define rwSTANDARDRASTERRENDER 17
#define rwSTANDARDRASTERRENDERSCALED 18
#define rwSTANDARDRASTERRENDERFAST 19
#define rwSTANDARDRASTERSHOWRASTER 20
#define rwSTANDARDCAMERACLEAR 21
#define rwSTANDARDHINTRENDERF2B 22 /* hints the world sector render order */
#define rwSTANDARDRASTERLOCKPALETTE 23
#define rwSTANDARDRASTERUNLOCKPALETTE 24
#define rwSTANDARDNATIVETEXTUREGETSIZE 25
#define rwSTANDARDNATIVETEXTUREREAD 26
#define rwSTANDARDNATIVETEXTUREWRITE 27
#define rwSTANDARDRASTERGETMIPLEVELS 28
#define rwSTANDARDNUMOFSTANDARD 29 /* the number of standard functions */

/* The engine's status */
typedef enum RwEngineStatus {
    rwENGINESTATUSIDLE = 0,    /* not initialized */
    rwENGINESTATUSINITED = 1,  /* initialized; can be opened */
    rwENGINESTATUSOPENED = 2,  /* opened on a device; can be started */
    rwENGINESTATUSSTARTED = 3, /* started; can render */
    rwENGINESTATUSFORCEENUMSIZEINT = 0x7FFFFFFF
} RwEngineStatus;

/* Counts of what the engine has rendered, uploaded and allocated */
typedef struct RwMetrics {
    /* 0x00 */ RwUInt32 numTriangles;
    /* 0x04 */ RwUInt32 numProcTriangles;
    /* 0x08 */ RwUInt32 numVertices;
    /* 0x0C */ RwUInt32 numTextureUploads;
    /* 0x10 */ RwUInt32 sizeTextureUploads;
    /* 0x14 */ RwUInt32 numResourceAllocs;
    /* 0x18 */ void *devSpecificMetrics;
} RwMetrics;
CHECK_SIZEOF(RwMetrics, 0x1C);

/* The engine globals */
typedef struct RwGlobals {
    /* 0x000 */ RwCamera *curCamera;
    /* 0x004 */ void *curWorld;
    /* 0x008 */ RwUInt16 renderFrame;
    /* 0x00A */ RwUInt16 lightFrame; /* lights are created one frame behind it */
    /* 0x00C */ RwUInt16 pad[2];
    /* 0x010 */ RwDevice dOpenDevice;
    /* 0x048 */ RwStandardFunc stdFunc[rwSTANDARDNUMOFSTANDARD];
    /* 0x0BC */ RwLinkList dirtyFrameList; /* the roots of hierarchies that need synchronizing */
    /* 0x0C4 */ RwStringFunctions stringFuncs;
    /* 0x108 */ RwMemoryFunctions memoryFuncs;
    /* 0x118 */ void *(*memoryAlloc)(RwFreeList *freeList, RwUInt32 hint);
    /* 0x11C */ RwFreeList *(*memoryFree)(RwFreeList *freeList, void *mem);
    /* 0x120 */ RwMetrics *metrics;
    /* 0x124 */ RwEngineStatus engineStatus;
    /* 0x128 */ RwUInt32 resArenaInitSize; /* the bytes of the resources heap (inferred) */
} RwGlobals;
CHECK_SIZEOF(RwGlobals, 0x12C);

#ifdef PLATFORM_PS2
/* The globals start an array that also holds the data of the engine's plugins: the engine's plugin
 * registry allows 0x4000 bytes (0x784CC8 in the PS2 release (SLUS-21261)). Code reaches a member by
 * its address and not through a pointer: 0x537564 loads fpRenderStateSet from 0x8A9650, and the
 * array is at 0x8A9630. The name is from an unstripped PS2 binary of Sonic Heroes. */
extern RwUInt8 ourGlobals[0x4000];
#define RwEngineInstance ((RwGlobals *)ourGlobals)
#else
extern RwGlobals *RwEngineInstance;
#endif

#define RwMalloc(size, hint) (RwEngineInstance->memoryFuncs.rwmalloc((size), (hint)))
#define RwFree(mem) (RwEngineInstance->memoryFuncs.rwfree(mem))
#define RwRealloc(mem, newSize, hint)                                                              \
    (RwEngineInstance->memoryFuncs.rwrealloc((mem), (newSize), (hint)))
#define RwCalloc(numObj, sizeObj, hint)                                                            \
    (RwEngineInstance->memoryFuncs.rwcalloc((numObj), (sizeObj), (hint)))
#define RwFreeListAlloc(freeList, hint) (RwEngineInstance->memoryAlloc((freeList), (hint)))
#define RwFreeListFree(freeList, mem) (RwEngineInstance->memoryFree((freeList), (mem)))
#define rwstrlen(string) (RwEngineInstance->stringFuncs.vecStrlen(string))
#define rwstrcpy(dst, src) (RwEngineInstance->stringFuncs.vecStrcpy((dst), (src)))
#define rwstrncpy(dst, src, n) (RwEngineInstance->stringFuncs.vecStrncpy((dst), (src), (n)))
#define rwstrcat(dst, src) (RwEngineInstance->stringFuncs.vecStrcat((dst), (src)))
#define rwstrncat(dst, src, n) (RwEngineInstance->stringFuncs.vecStrncat((dst), (src), (n)))
#define rwstrrchr(string, findThis) (RwEngineInstance->stringFuncs.vecStrrchr((string), (findThis)))
#define rwstrchr(string, findThis) (RwEngineInstance->stringFuncs.vecStrchr((string), (findThis)))
#define rwstrcmp(string1, string2) (RwEngineInstance->stringFuncs.vecStrcmp((string1), (string2)))
#define rwstricmp(string1, string2) (RwEngineInstance->stringFuncs.vecStricmp((string1), (string2)))
#define rwstrupr(string) (RwEngineInstance->stringFuncs.vecStrupr(string))
#define rwstrlwr(string) (RwEngineInstance->stringFuncs.vecStrlwr(string))
#define rwsprintf RwEngineInstance->stringFuncs.vecSprintf
#define rwsscanf RwEngineInstance->stringFuncs.vecSscanf
#define RwRenderStateSet(state, value)                                                             \
    (RwEngineInstance->dOpenDevice.fpRenderStateSet((state), (value)))
#define RwRenderStateGet(state, value)                                                             \
    (RwEngineInstance->dOpenDevice.fpRenderStateGet((state), (value)))
#define RwIm2DGetNearScreenZ() (RwEngineInstance->dOpenDevice.zBufferNear)
#define RwIm2DGetFarScreenZ() (RwEngineInstance->dOpenDevice.zBufferFar)
/* The GameCube's 2D vertex has no member for the camera space depth, so the value is dropped.
 * Inferred from the PlayStation 2 RW3 screen-effect constructors and AllocateGrid (SLUS_212.61
 * 0x5C47B8, 0x5C641C, 0x5CB74C, 0x5CCF50, 0x5CE3B0, 0x5CE744 and 0x5CF800), which store
 * camera->nearPlane at offset 0x0C between z and recipZ. */
#ifdef PLATFORM_PS2
#define RwIm2DVertexSetCameraZ(vert, camz) ((vert)->cameraZ = (camz))
#else
#define RwIm2DVertexSetCameraZ(vert, camz)
#endif
/* The GameCube's 2D vertex has no member for the reciprocal of the camera space depth, so the value
 * is dropped. Inferred from CharsetProcessString, whose PlayStation 2 version computes it
 * (0x0021D30C) and stores it in each vertex (0x0021D53C), and from the constructor of
 * Effect::RW3::ScreenColor, which does the same in the North American Xbox release (0x3218B0). */
#ifdef PLATFORM_PS2
#define RwIm2DVertexSetRecipCameraZ(vert, recipz) ((vert)->recipZ = (recipz))
#else
#define RwIm2DVertexSetRecipCameraZ(vert, recipz)
#endif
/* Sets the color of a 2D vertex. Inferred from Effect::RW3::VolumeShadow::EndPass, which stores the
 * four values as one packed color in the North American Xbox release (0x321340): each platform
 * defines the macro for its own vertex. */
#define RwIm2DVertexSetIntRGBA(vert, red, green, blue, alpha)                                      \
    do {                                                                                           \
        (vert)->r = (red);                                                                         \
        (vert)->g = (green);                                                                       \
        (vert)->b = (blue);                                                                        \
        (vert)->a = (alpha);                                                                       \
    } while (0)
/* Sets the color of a 2D vertex from real values. Inferred from Weapon::LockonMarkImpl::BuildQuad:
 * the PS2 release (SLUS-21261), whose vertex has real-valued colors, stores the values as they are
 * (0x3DE810). The GameCube converts even the constant 255.0f at run time (USA (GUPE8P) 0x800623D4),
 * which needs the temporaries. */
#ifdef PLATFORM_PS2
#define RwIm2DVertexSetRealRGBA(vert, red, green, blue, alpha)                                     \
    do {                                                                                           \
        (vert)->r = (red);                                                                         \
        (vert)->g = (green);                                                                       \
        (vert)->b = (blue);                                                                        \
        (vert)->a = (alpha);                                                                       \
    } while (0)
#else
#define RwIm2DVertexSetRealRGBA(vert, red, green, blue, alpha)                                     \
    do {                                                                                           \
        RwReal _rwIm2DVertexRed = (red);                                                           \
        RwReal _rwIm2DVertexGreen = (green);                                                       \
        RwReal _rwIm2DVertexBlue = (blue);                                                         \
        RwReal _rwIm2DVertexAlpha = (alpha);                                                       \
        (vert)->r = (RwInt32)_rwIm2DVertexRed;                                                     \
        (vert)->g = (RwInt32)_rwIm2DVertexGreen;                                                   \
        (vert)->b = (RwInt32)_rwIm2DVertexBlue;                                                    \
        (vert)->a = (RwInt32)_rwIm2DVertexAlpha;                                                   \
    } while (0)
#endif
#define RwIm2DRenderPrimitive(primType, vertices, numVertices)                                     \
    (RwEngineInstance->dOpenDevice.fpIm2DRenderPrimitive((primType), (vertices), (numVertices)))
#define RwIm2DRenderIndexedPrimitive(primType, vertices, numVertices, indices, numIndices)         \
    (RwEngineInstance->dOpenDevice.fpIm2DRenderIndexedPrimitive(                                   \
        (primType), (vertices), (numVertices), (indices), (numIndices)))

/* A module's registration with the engine: where its globals are and how many engines have
 * opened it */
typedef struct RwModuleInfo {
    /* 0x0 */ RwInt32 globalsOffset;
    /* 0x4 */ RwInt32 numInstances;
} RwModuleInfo;
CHECK_SIZEOF(RwModuleInfo, 0x8);

/* plugin data at offset in an object (offsets are assigned at plugin registration) */
#define RWPLUGINOFFSET(type, base, offset) ((type *)((RwUInt8 *)(base) + (offset)))

typedef struct RwStream RwStream;

/* plugin callbacks: object construction, destruction and copying, and the plugin's stream chunk */
typedef void *(*RwPluginObjectConstructor)(void *object, RwInt32 offset, RwInt32 size);
typedef void *(*RwPluginObjectDestructor)(void *object, RwInt32 offset, RwInt32 size);
typedef void *(*RwPluginObjectCopy)(void *dst, const void *src, RwInt32 offset, RwInt32 size);
typedef RwStream *(*RwPluginDataChunkReadCallBack)(RwStream *stream, RwInt32 length, void *object,
                                                   RwInt32 offset, RwInt32 size);
typedef RwStream *(*RwPluginDataChunkWriteCallBack)(RwStream *stream, RwInt32 length,
                                                    const void *object, RwInt32 offset,
                                                    RwInt32 size);
typedef RwInt32 (*RwPluginDataChunkGetSizeCallBack)(const void *object, RwInt32 offset,
                                                    RwInt32 size);

typedef struct RwFrame RwFrame;

typedef RwFrame *(*RwFrameCallBack)(RwFrame *frame, void *data);

/* An error reported with RwErrorSet: the reporting plugin and its error code. */
typedef struct RwError {
    /* 0x0 */ RwInt32 pluginID;
    /* 0x4 */ RwInt32 errorCode;
} RwError;
CHECK_SIZEOF(RwError, 0x8);

typedef struct RwV3d {
    /* 0x0 */ RwReal x;
    /* 0x4 */ RwReal y;
    /* 0x8 */ RwReal z;
} RwV3d;
CHECK_SIZEOF(RwV3d, 0xC);

typedef struct RwBBox {
    /* 0x00 */ RwV3d sup;
    /* 0x0C */ RwV3d inf;
} RwBBox;
CHECK_SIZEOF(RwBBox, 0x18);

RwBBox *RwBBoxCalculate(RwBBox *boundBox, const RwV3d *verts, RwInt32 numVerts);

typedef struct RwRGBA {
    /* 0x0 */ RwUInt8 red;
    /* 0x1 */ RwUInt8 green;
    /* 0x2 */ RwUInt8 blue;
    /* 0x3 */ RwUInt8 alpha;
} RwRGBA;
CHECK_SIZEOF(RwRGBA, 0x4);

typedef struct RwTexCoords {
    /* 0x0 */ RwReal u;
    /* 0x4 */ RwReal v;
} RwTexCoords;
CHECK_SIZEOF(RwTexCoords, 0x8);

typedef struct RwV2d {
    /* 0x0 */ RwReal x;
    /* 0x4 */ RwReal y;
} RwV2d;
CHECK_SIZEOF(RwV2d, 0x8);

typedef struct RwRGBAReal {
    /* 0x0 */ RwReal red;
    /* 0x4 */ RwReal green;
    /* 0x8 */ RwReal blue;
    /* 0xC */ RwReal alpha;
} RwRGBAReal;
CHECK_SIZEOF(RwRGBAReal, 0x10);

/* Converts a color with components 0 to 1 to bytes, rounding */
#define RwRGBAFromRwRGBAReal(result, source)                                                       \
    do {                                                                                           \
        RwInt32 quantize;                                                                          \
                                                                                                   \
        quantize = (RwInt32)((source)->red * 255.0f + 0.5f);                                       \
        (result)->red = (RwUInt8)quantize;                                                         \
        quantize = (RwInt32)((source)->green * 255.0f + 0.5f);                                     \
        (result)->green = (RwUInt8)quantize;                                                       \
        quantize = (RwInt32)((source)->blue * 255.0f + 0.5f);                                      \
        (result)->blue = (RwUInt8)quantize;                                                        \
        quantize = (RwInt32)((source)->alpha * 255.0f + 0.5f);                                     \
        (result)->alpha = (RwUInt8)quantize;                                                       \
    } while (0)

/* Converts a color with byte components to components 0 to 1 */
#define RwRGBARealFromRwRGBA(result, source)                                                       \
    do {                                                                                           \
        (result)->red = (RwReal)(source)->red * (1.0f / 255.0f);                                   \
        (result)->green = (RwReal)(source)->green * (1.0f / 255.0f);                               \
        (result)->blue = (RwReal)(source)->blue * (1.0f / 255.0f);                                 \
        (result)->alpha = (RwReal)(source)->alpha * (1.0f / 255.0f);                               \
    } while (0)

#define RwRGBARealScale(result, source, scalar)                                                    \
    do {                                                                                           \
        (result)->red = (source)->red * (scalar);                                                  \
        (result)->green = (source)->green * (scalar);                                              \
        (result)->blue = (source)->blue * (scalar);                                                \
        (result)->alpha = (source)->alpha * (scalar);                                              \
    } while (0)

#define RwRGBARealAdd(result, source1, source2)                                                    \
    do {                                                                                           \
        (result)->red = (source1)->red + (source2)->red;                                           \
        (result)->green = (source1)->green + (source2)->green;                                     \
        (result)->blue = (source1)->blue + (source2)->blue;                                        \
        (result)->alpha = (source1)->alpha + (source2)->alpha;                                     \
    } while (0)

#define RwRGBARealSub(result, source1, source2)                                                    \
    do {                                                                                           \
        (result)->red = (source1)->red - (source2)->red;                                           \
        (result)->green = (source1)->green - (source2)->green;                                     \
        (result)->blue = (source1)->blue - (source2)->blue;                                        \
        (result)->alpha = (source1)->alpha - (source2)->alpha;                                     \
    } while (0)

/* A 16.16 fixed point number */
typedef long RwFixed;

/* The header of every engine object: its type and the object it is attached to */
typedef struct RwObject {
    /* 0x0 */ RwUInt8 type;
    /* 0x1 */ RwUInt8 subType;
    /* 0x2 */ RwUInt8 flags;
    /* 0x3 */ RwUInt8 privateFlags;
    /* 0x4 */ void *parent;
} RwObject;
CHECK_SIZEOF(RwObject, 0x8);

/* Initialises an object header: its type and subtype, no flags and no parent */
#define RWOBJECTINITIALIZE(object, objectType, objectSubType)                                      \
    do {                                                                                           \
        (object)->type = (objectType);                                                             \
        (object)->subType = (objectSubType);                                                       \
        (object)->flags = 0;                                                                       \
        (object)->privateFlags = 0;                                                                \
        (object)->parent = NULL;                                                                   \
    } while (0)

/* Copies an object header's type, subtype and flags; the copy has no parent */
#define RWOBJECTCOPY(dst, src)                                                                     \
    do {                                                                                           \
        (dst)->type = (src)->type;                                                                 \
        (dst)->subType = (src)->subType;                                                           \
        (dst)->flags = (src)->flags;                                                               \
        (dst)->privateFlags = (src)->privateFlags;                                                 \
        (dst)->parent = NULL;                                                                      \
    } while (0)

/* A matrix: three axes and a position (0x40 bytes). The alignment for the PS2 belongs to the
 * typedef: in the PS2 release (SLUS-21261) the matrices of BatteryArmy and other classes are at
 * multiples of 16, while ToRwMatrix (0x2B0F90) copies one in words. CodeWarrior copies a structure
 * that is aligned itself in quadwords. It also rejects a second typedef without the alignment, so
 * headers that do not include this one declare struct RwMatrixTag. */
struct RwMatrixTag {
    /* 0x00 */ RwV3d right;
    /* 0x0C */ RwUInt32 flags;
    /* 0x10 */ RwV3d up;
    /* 0x1C */ RwUInt32 pad1;
    /* 0x20 */ RwV3d at;
    /* 0x2C */ RwUInt32 pad2;
    /* 0x30 */ RwV3d pos;
    /* 0x3C */ RwUInt32 pad3;
};
typedef struct RwMatrixTag RwMatrix RW_QUADWORD_ALIGN;
CHECK_SIZEOF(RwMatrix, 0x40);

/* A rectangle */
typedef struct RwRect {
    /* 0x0 */ RwInt32 x;
    /* 0x4 */ RwInt32 y;
    /* 0x8 */ RwInt32 w;
    /* 0xC */ RwInt32 h;
} RwRect;
CHECK_SIZEOF(RwRect, 0x10);

/* A raster; a sub-raster's parent is the raster that owns its pixels */
typedef struct RwRaster {
    /* 0x00 */ struct RwRaster *parent;
    /* 0x04 */ RwUInt8 *cpPixels;
    /* 0x08 */ RwUInt8 *palette;
    /* 0x0C */ RwInt32 width;
    /* 0x10 */ RwInt32 height;
    /* 0x14 */ RwInt32 depth;
    /* 0x18 */ RwInt32 stride;
    /* 0x1C */ RwInt16 nOffsetX;
    /* 0x1E */ RwInt16 nOffsetY;
    /* 0x20 */ RwUInt8 cType;
    /* 0x21 */ RwUInt8 cFlags;
    /* 0x22 */ RwUInt8 privateFlags;
    /* 0x23 */ RwUInt8 cFormat; /* the rwRASTERFORMAT* bits above the low byte */
    /* 0x24 */ RwUInt8 *originalPixels;
    /* 0x28 */ RwInt32 originalWidth;
    /* 0x2C */ RwInt32 originalHeight;
    /* 0x30 */ RwInt32 originalStride;
} RwRaster;
CHECK_SIZEOF(RwRaster, 0x34);

/* A free list: fixed size entries allocated in blocks. Each block is a link in blockList, then a
 * bitmap with a bit per entry, set while the entry is in use, then the entries at the alignment. */
struct RwFreeList {
    /* 0x00 */ RwUInt32 entrySize; /* rounded up to the alignment */
    /* 0x04 */ RwUInt32 entriesPerBlock;
    /* 0x08 */ RwUInt32 heapSize; /* the bytes of each block's bitmap */
    /* 0x0C */ RwUInt32 alignment;
    /* 0x10 */ RwLinkList blockList;
    /* 0x18 */ RwUInt32 flags;
    /* 0x1C */ RwLLLink link; /* in the list of all free lists */
};
CHECK_SIZEOF(struct RwFreeList, 0x24);

/* A plane: points p with dot(normal, p) == distance */
typedef struct RwPlane {
    /* 0x0 */ RwV3d normal;
    /* 0xC */ RwReal distance;
} RwPlane;
CHECK_SIZEOF(RwPlane, 0x10);

/* A plane of a camera's view frustum, with the corner of a box nearest to it (0x14 bytes) */
typedef struct RwFrustumPlane {
    /* 0x00 */ RwPlane plane;
    /* 0x10 */ RwUInt8 closestX; /* each 0 or 1: which of a box's two corners */
    /* 0x11 */ RwUInt8 closestY;
    /* 0x12 */ RwUInt8 closestZ;
    /* 0x13 */ RwUInt8 pad;
} RwFrustumPlane;
CHECK_SIZEOF(RwFrustumPlane, 0x14);

typedef struct RwObjectHasFrame RwObjectHasFrame;
typedef RwObjectHasFrame *(*RwObjectHasFrameSyncFunction)(RwObjectHasFrame *object);

/* The header of an object attached to a frame: it is in the frame's object list, and its sync
 * function runs when the frame's hierarchy is synchronized */
struct RwObjectHasFrame {
    /* 0x00 */ RwObject object;
    /* 0x08 */ RwLLLink lFrame;
    /* 0x10 */ RwObjectHasFrameSyncFunction sync;
};
CHECK_SIZEOF(RwObjectHasFrame, 0x14);
typedef RwCamera *(*RwCameraBeginUpdateFunc)(RwCamera *camera);
typedef RwCamera *(*RwCameraEndUpdateFunc)(RwCamera *camera);

/* camera clear modes */
#define rwCAMERACLEARIMAGE 0x1
#define rwCAMERACLEARZ 0x2

/* The projections of a camera */
typedef enum RwCameraProjection {
    rwNACAMERAPROJECTION = 0,
    rwPERSPECTIVE = 1,
    rwPARALLEL = 2,
    rwCAMERAPROJECTIONFORCEENUMSIZEINT = 0x7FFFFFFF
} RwCameraProjection;

/* A camera; only the members in use are mapped */
struct RwCamera {
    /* 0x000 */ RwObjectHasFrame object;
    /* 0x014 */ RwCameraProjection projectionType;
    /* 0x018 */ RwCameraBeginUpdateFunc beginUpdate;
    /* 0x01C */ RwCameraEndUpdateFunc endUpdate;
    /* 0x020 */ RwMatrix viewMatrix; /* from the world into the camera's view */
    /* 0x060 */ RwRaster *frameBuffer;
    /* 0x064 */ RwRaster *zBuffer;
    /* 0x068 */ RwV2d viewWindow;
    /* 0x070 */ RwV2d recipViewWindow;
    /* 0x078 */ RwV2d viewOffset;
    /* 0x080 */ RwReal nearPlane;
    /* 0x084 */ RwReal farPlane;
    /* 0x088 */ RwReal fogPlane;
    /* 0x08C */ RwReal zScale; /* maps a reciprocal depth into the device's depth range */
    /* 0x090 */ RwReal zShift;
    /* 0x094 */ RwFrustumPlane frustumPlanes[6];
    /* 0x10C */ RwBBox frustumBoundBox;
    /* 0x124 */ RwV3d frustumCorners[8];
};
CHECK_SIZEOF_GC(struct RwCamera, 0x184);
CHECK_SIZEOF_PS2(struct RwCamera, 0x190);

/* Makes a list empty */
#define rwLinkListInitialize(list)                                                                 \
    do {                                                                                           \
        (list)->link.next = &(list)->link;                                                         \
        (list)->link.prev = &(list)->link;                                                         \
    } while (0)

/* Adds a link at the head of a list */
#define rwLinkListAddLLLink(list, linkvar)                                                         \
    do {                                                                                           \
        (linkvar)->next = (list)->link.next;                                                       \
        (linkvar)->prev = &(list)->link;                                                           \
        (list)->link.next->prev = (linkvar);                                                       \
        (list)->link.next = (linkvar);                                                             \
    } while (0)

/* Takes a link out of its list */
#define rwLinkListRemoveLLLink(linkvar)                                                            \
    do {                                                                                           \
        (linkvar)->prev->next = (linkvar)->next;                                                   \
        (linkvar)->next->prev = (linkvar)->prev;                                                   \
    } while (0)

/* The plugin extensions of an object type (0x18 bytes) */
typedef struct RwPluginRegistry {
    /* 0x00 */ RwInt32 sizeOfStruct; /* with the plugins' data */
    /* 0x04 */ RwInt32 origSizeOfStruct;
    /* 0x08 */ RwInt32 maxSizeOfStruct;
    /* 0x0C */ RwInt32 staticAlloc;
    /* 0x10 */ struct RwPluginRegEntry *firstRegEntry;
    /* 0x14 */ struct RwPluginRegEntry *lastRegEntry;
} RwPluginRegistry;
CHECK_SIZEOF(RwPluginRegistry, 0x18);

typedef RwBool (*RwPluginDataChunkAlwaysCallBack)(void *object, RwInt32 offset, RwInt32 size);
typedef RwBool (*RwPluginDataChunkRightsCallBack)(void *object, RwInt32 offset, RwInt32 size,
                                                  RwUInt32 extraData);

/* A plugin's registration in a registry (0x3C bytes) */
typedef struct RwPluginRegEntry {
    /* 0x00 */ RwInt32 offset; /* of the plugin's data in the object */
    /* 0x04 */ RwInt32 size;
    /* 0x08 */ RwUInt32 pluginID;
    /* 0x0C */ RwPluginDataChunkReadCallBack readCB;
    /* 0x10 */ RwPluginDataChunkWriteCallBack writeCB;
    /* 0x14 */ RwPluginDataChunkGetSizeCallBack getSizeCB;
    /* 0x18 */ RwPluginDataChunkAlwaysCallBack alwaysCB;
    /* 0x1C */ RwPluginDataChunkRightsCallBack rightsCB;
    /* 0x20 */ RwPluginObjectConstructor constructCB;
    /* 0x24 */ RwPluginObjectDestructor destructCB;
    /* 0x28 */ RwPluginObjectCopy copyCB;
    /* 0x2C */ void *(*errStrCB)(void *);
    /* 0x30 */ struct RwPluginRegEntry *nextRegEntry;
    /* 0x34 */ struct RwPluginRegEntry *prevRegEntry;
    /* 0x38 */ RwPluginRegistry *parentRegistry;
} RwPluginRegEntry;
CHECK_SIZEOF(RwPluginRegEntry, 0x3C);

/* plugin registries */
/* each returns the registry, or NULL on failure */
/* constructs the plugins' data */
const RwPluginRegistry *_rwPluginRegistryInitObject(const RwPluginRegistry *reg, void *object);
/* reads an object's plugin data chunks */
const RwPluginRegistry *_rwPluginRegistryReadDataChunks(const RwPluginRegistry *reg,
                                                        RwStream *stream, void *object);
/* calls the rights callback of the plugin with the ID */
const RwPluginRegistry *_rwPluginRegistryInvokeRights(const RwPluginRegistry *reg, RwUInt32 id,
                                                      void *obj, RwUInt32 extraData);
/* destructs and copies the plugins' data */
const RwPluginRegistry *_rwPluginRegistryDeInitObject(const RwPluginRegistry *reg, void *object);
const RwPluginRegistry *_rwPluginRegistryCopyObject(const RwPluginRegistry *reg, void *dstObject,
                                                    const void *srcObject);
/* registering plugins: the plugin's offset in the object (or stream), or -1 */
RwInt32 _rwPluginRegistryAddPlugin(RwPluginRegistry *reg, RwInt32 size, RwUInt32 pluginID,
                                   RwPluginObjectConstructor constructCB,
                                   RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32 _rwPluginRegistryAddPluginStream(RwPluginRegistry *reg, RwUInt32 pluginID,
                                         RwPluginDataChunkReadCallBack readCB,
                                         RwPluginDataChunkWriteCallBack writeCB,
                                         RwPluginDataChunkGetSizeCallBack getSizeCB);
RwInt32 _rwPluginRegistryAddPlgnStrmlwysCB(RwPluginRegistry *reg, RwUInt32 pluginID,
                                           RwPluginDataChunkAlwaysCallBack alwaysCB);
RwInt32 _rwPluginRegistryAddPlgnStrmRightsCB(RwPluginRegistry *reg, RwUInt32 pluginID,
                                             RwPluginDataChunkRightsCallBack rightsCB);
RwInt32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry *reg, RwUInt32 pluginID);
/* the size of an object's plugin data chunks */
RwInt32 _rwPluginRegistryGetSize(const RwPluginRegistry *reg, const void *object);
/* writes and skips an object's plugin data chunks */
const RwPluginRegistry *_rwPluginRegistryWriteDataChunks(const RwPluginRegistry *reg,
                                                         RwStream *stream, const void *object);
const RwPluginRegistry *_rwPluginRegistrySkipDataChunks(const RwPluginRegistry *reg,
                                                        RwStream *stream);
RwBool _rwPluginRegistryOpen(void);  /* opens plugin registration */
RwBool _rwPluginRegistryClose(void); /* closes plugin registration */

RwUInt32 _rwGetNumEngineInstances(void);

/* The pipeline heap: a scratch heap that pipeline nodes allocate packet data from during one
 * execution. It is carved out of superblocks; every block, used or free, starts with a header. */
typedef struct rxHeapFreeBlock rxHeapFreeBlock;
typedef struct rxHeapSuperBlockDescriptor rxHeapSuperBlockDescriptor;
typedef struct rxHeapBlockHeader rxHeapBlockHeader;

/* An entry of the heap's free block table */
struct rxHeapFreeBlock {
    /* 0x0 */ RwUInt32 size;
    /* 0x4 */ rxHeapBlockHeader *ptr;
};
CHECK_SIZEOF(struct rxHeapFreeBlock, 0x8);

/* A superblock: one allocation the heap carves its blocks out of */
struct rxHeapSuperBlockDescriptor {
    /* 0x0 */ void *start;
    /* 0x4 */ RwUInt32 size;
    /* 0x8 */ rxHeapSuperBlockDescriptor *next;
};
CHECK_SIZEOF(struct rxHeapSuperBlockDescriptor, 0xC);

typedef struct RxHeap {
    /* 0x00 */ RwUInt32 superBlockSize; /* how much the heap grows by */
    /* 0x04 */ rxHeapSuperBlockDescriptor *head;
    /* 0x08 */ rxHeapBlockHeader *headBlock;
    /* 0x0C */ rxHeapFreeBlock *freeBlocks;
    /* 0x10 */ RwUInt32 entriesAlloced; /* of the free block table */
    /* 0x14 */ RwUInt32 entriesUsed;
    /* 0x18 */ RwBool dirty; /* whether anything was allocated since the last reset */
} RxHeap;
CHECK_SIZEOF(RxHeap, 0x1C);

/* The header of a heap block (0x20 bytes, so that block data stays 32-byte aligned) */
struct rxHeapBlockHeader {
    /* 0x00 */ rxHeapBlockHeader *prev;
    /* 0x04 */ rxHeapBlockHeader *next;
    /* 0x08 */ RwUInt32 size;
    /* 0x0C */ rxHeapFreeBlock *freeEntry; /* NULL while the block is in use */
    /* 0x10 */ RwUInt32 pad[4];
};
CHECK_SIZEOF(struct rxHeapBlockHeader, 0x20);

typedef struct RxPipeline RxPipeline;
typedef struct RxPipelineNode RxPipelineNode;
typedef struct RxNodeDefinition RxNodeDefinition;

/* A cluster definition: a named kind of per-vertex or per-primitive data that flows through a
 * pipeline */
typedef struct RxClusterDefinition {
    /* 0x0 */ RwChar *name;
    /* 0x4 */ RwUInt32 defaultStride;
    /* 0x8 */ RwUInt32 defaultAttributes;
    /* 0xC */ const RwChar *attributeSet;
} RxClusterDefinition;
CHECK_SIZEOF(RxClusterDefinition, 0x10);

/* What a node requires of a cluster on input */
typedef enum RxClusterValidityReq {
    rxCLREQ_DONTWANT = 0,
    rxCLREQ_REQUIRED = 1,
    rxCLREQ_OPTIONAL = 2,
    rxCLUSTERVALIDITYREQFORCEENUMSIZEINT = 0x7FFFFFFF
} RxClusterValidityReq;

/* What becomes of a cluster on one of a node's outputs */
typedef enum RxClusterValid {
    rxCLVALID_NOCHANGE = 0,
    rxCLVALID_VALID = 1,
    rxCLVALID_INVALID = 2,
    rxCLUSTERVALIDFORCEENUMSIZEINT = 0x7FFFFFFF
} RxClusterValid;

/* One of a node's outputs: the state of its clusters of interest, and of all other clusters */
typedef struct RxOutputSpec {
    /* 0x0 */ RwChar *name;
    /* 0x4 */ RxClusterValid *outputClusters; /* per cluster of interest */
    /* 0x8 */ RxClusterValid allOtherClusters;
} RxOutputSpec;
CHECK_SIZEOF(RxOutputSpec, 0xC);

/* Whether a node needs a cluster to be there even when no earlier node creates it */
typedef enum RxClusterForcePresent {
    rxCLALLOWABSENT = 0,
    rxCLFORCEPRESENT = 1,
    rxCLUSTERFORCEPRESENTFORCEENUMSIZEINT = 0x7FFFFFFF
} RxClusterForcePresent;

/* A cluster a node is interested in */
typedef struct RxClusterRef {
    /* 0x0 */ RxClusterDefinition *clusterDef;
    /* create the cluster even when no earlier node does */
    /* 0x4 */ RxClusterForcePresent forcePresent;
    /* 0x8 */ RwUInt32 reserved;
} RxClusterRef;
CHECK_SIZEOF(RxClusterRef, 0xC);

/* A node's inputs and outputs */
typedef struct RxIoSpec {
    /* 0x00 */ RwUInt32 numClustersOfInterest;
    /* 0x04 */ RxClusterRef *clustersOfInterest;
    /* 0x08 */ RxClusterValidityReq *inputRequirements; /* one per cluster of interest */
    /* 0x0C */ RwUInt32 numOutputs;
    /* 0x10 */ RxOutputSpec *outputs;
} RxIoSpec;
CHECK_SIZEOF(RxIoSpec, 0x14);

/* A pipeline cluster: a cluster of interest as one pipeline uses it */
typedef struct RxPipelineCluster {
    /* 0x0 */ RxClusterDefinition *clusterRef;
    /* 0x4 */ RwUInt32 creationAttributes;
} RxPipelineCluster;
CHECK_SIZEOF(RxPipelineCluster, 0x8);

/* RxCluster flags */
#define rxCLFLAGS_CLUSTERVALID 0x0001
#define rxCLFLAGS_EXTERNAL 0x0002 /* the data is not the heap's, so it is not freed */

/* A cluster of a packet: its data, the elements allocated and used, and a cursor */
typedef struct RxCluster {
    /* 0x00 */ RwUInt16 flags; /* rxCLFLAGS_* */
    /* 0x02 */ RwUInt16 stride;
    /* 0x04 */ void *data;
    /* 0x08 */ void *currentData;
    /* 0x0C */ RwUInt32 numAlloced;
    /* 0x10 */ RwUInt32 numUsed;
    /* 0x14 */ RxPipelineCluster *clusterRef; /* NULL while the slot is empty */
    /* 0x18 */ RwUInt32 attributes;
} RxCluster;
CHECK_SIZEOF(RxCluster, 0x1C);
/* _rxPacketDestroy clears flags and stride together with one 32-bit store. */
CHECK_OFFSETOF(RxCluster, flags, 0x0);
CHECK_OFFSETOF(RxCluster, stride, 0x2);

/* A packet: what passes from node to node during an execution. It has a cluster for each slot of
 * the pipeline, so it is allocated with numClusters clusters. */
typedef struct RxPacket {
    /* 0x00 */ RwUInt16 flags;
    /* 0x02 */ RwUInt16 numClusters;
    /* 0x04 */ RxPipeline *pipeline;
    /* 0x08 */ RwUInt32 *inputToClusterSlot;
    /* 0x0C */ RwUInt32 *slotsContinue;
    /* 0x10 */ RxPipelineCluster **slotClusterRefs;
    /* 0x14 */ RxCluster clusters[1];
} RxPacket;
CHECK_SIZEOF(RxPacket, 0x30);

/* The parameters a node body receives */
typedef struct RxPipelineNodeParam {
    /* 0x0 */ void *dataParam; /* the object being rendered */
    /* 0x4 */ RxHeap *heap;    /* the heap of the execution */
} RxPipelineNodeParam;
CHECK_SIZEOF(RxPipelineNodeParam, 0x8);

/* the node methods */
typedef RwBool (*RxNodeBodyFn)(RxPipelineNode *self, const RxPipelineNodeParam *params);
typedef RwBool (*RxNodeInitFn)(RxNodeDefinition *self);
typedef void (*RxNodeTermFn)(RxNodeDefinition *self);
typedef RwBool (*RxPipelineNodeInitFn)(RxPipelineNode *self);
typedef void (*RxPipelineNodeTermFn)(RxPipelineNode *self);
typedef RwBool (*RxPipelineNodeConfigFn)(RxPipelineNode *self, RxPipeline *pipeline);
typedef RwUInt32 (*RxConfigMsgHandlerFn)(RxPipelineNode *self, RwUInt32 msg, RwUInt32 intparam,
                                         void *ptrparam);

/* What a node does: its body runs for every execution; the node definition is initialised when
 * the first unlocked pipeline uses it and terminated after the last, and each pipeline node is
 * initialised and terminated with its pipeline */
typedef struct RxNodeMethods {
    /* 0x00 */ RxNodeBodyFn nodeBody;
    /* 0x04 */ RxNodeInitFn nodeInit;
    /* 0x08 */ RxNodeTermFn nodeTerm;
    /* 0x0C */ RxPipelineNodeInitFn pipelineNodeInit;
    /* 0x10 */ RxPipelineNodeTermFn pipelineNodeTerm;
    /* 0x14 */ RxPipelineNodeConfigFn pipelineNodeConfig;
    /* 0x18 */ RxConfigMsgHandlerFn configMsgHandler;
} RxNodeMethods;
CHECK_SIZEOF(RxNodeMethods, 0x1C);

/* Whether pipelines may change their copy of a node definition */
typedef enum RxNodeDefEditable {
    rxNODEDEFCONST = 0,
    rxNODEDEFEDITABLE = 1,
    rxNODEDEFEDITABLEFORCEENUMSIZEINT = 0x7FFFFFFF
} RxNodeDefEditable;

/* The definition of a pipeline node */
struct RxNodeDefinition {
    /* 0x00 */ RwChar *name;
    /* 0x04 */ RxNodeMethods nodeMethods;
    /* 0x20 */ RxIoSpec io;
    /* 0x34 */ RwUInt32 pipelineNodePrivateDataSize;
    /* 0x38 */ RxNodeDefEditable editable; /* whether the definition was allocated */
    /* 0x3C */ RwInt32 InputPipesCnt;      /* the unlocked pipelines that use it */
};
CHECK_SIZEOF(struct RxNodeDefinition, 0x40);

/* the requirements of a node during the dependency pass (inferred) */
typedef struct rxReq rxReq;

/* What the dependency pass keeps for a node while it sorts the pipeline */
typedef struct RxPipelineNodeTopSortData {
    /* 0x0 */ RwUInt32 numIns;
    /* 0x4 */ RwUInt32 numInsVisited;
    /* 0x8 */ rxReq *req; /* the requirements being propagated (inferred) */
} RxPipelineNodeTopSortData;
CHECK_SIZEOF(RxPipelineNodeTopSortData, 0xC);

/* The most outputs a node can have; a locked pipeline gives each node an output array of this
 * size in its superblock */
#define RXNODEMAXOUTPUTS 32
#define RXNODEMAXCLUSTERSOFINTEREST 32 /* the most clusters of interest a node can have */

/* A node of a pipeline. The nodes of an unlocked pipeline are sorted so that every node comes
 * before the nodes its outputs lead to; outputs are node indices, -1 for none. */
struct RxPipelineNode {
    /* 0x00 */ RxNodeDefinition *nodeDef;
    /* 0x04 */ RwUInt32 numOutputs;
    /* 0x08 */ RwUInt32 *outputs;
    /* 0x0C */ RxPipelineCluster **slotClusterRefs; /* the pipeline cluster of each packet slot */
    /* 0x10 */ RwUInt32 *slotsContinue;             /* which slots persist through each output */
    /* 0x14 */ void *privateData;
    /* 0x18 */ RwUInt32 *inputToClusterSlot; /* the packet slot of each cluster of interest */
    /* 0x1C */ RxPipelineNodeTopSortData *topSortData;
    /* 0x20 */ void *initializationData; /* kept so the node can be initialised again */
    /* 0x24 */ RwUInt32 initializationDataSize;
};
CHECK_SIZEOF(struct RxPipelineNode, 0x28);

/* The state of a pipeline's embedded packet */
typedef enum rxEmbeddedPacketState {
    rxPKST_PACKETLESS = 0, /* not created */
    rxPKST_UNUSED = 1,     /* created and destroyed */
    rxPKST_INUSE = 2,      /* created and not yet destroyed */
    rxPKST_PENDING = 3,    /* dispatched and not yet fetched */
    rxEMBEDDEDPACKETSTATEFORCEENUMSIZEINT = 0x7FFFFFFF
} rxEmbeddedPacketState;

/* The pipeline being executed and its node */
typedef struct RxExecutionContext {
    /* 0x00 */ RxPipeline *pipeline;
    /* 0x04 */ RxPipelineNode *currentNode;
    /* 0x08 */ RwInt32 exitCode;
    /* 0x0C */ RwUInt32 pad;
    /* 0x10 */ RxPipelineNodeParam params;
} RxExecutionContext;
CHECK_SIZEOF(RxExecutionContext, 0x18);

/* A cluster an unlocked pipeline needs on input, and the packet slot it occupies */
typedef struct RxPipelineRequiresCluster {
    /* 0x0 */ RxClusterDefinition *clusterDef;
    /* 0x4 */ RxClusterValidityReq rqdOrOpt;
    /* 0x8 */ RwUInt32 slotIndex;
} RxPipelineRequiresCluster;
CHECK_SIZEOF(RxPipelineRequiresCluster, 0xC);

/* A rendering pipeline */
struct RxPipeline {
    /* 0x00 */ RwBool locked; /* whether it is locked for editing */
    /* 0x04 */ RwUInt32 numNodes;
    /* 0x08 */ RxPipelineNode *nodes;
    /* 0x0C */ RwUInt32 packetNumClusterSlots;
    /* 0x10 */ rxEmbeddedPacketState embeddedPacketState;
    /* 0x14 */ RxPacket *embeddedPacket;
    /* 0x18 */ RwUInt32 numInputRequirements;
    /* 0x1C */ RxPipelineRequiresCluster *inputRequirements;
    /* 0x20 */ void *superBlock; /* one allocation for the nodes' arrays and private data */
    /* 0x24 */ RwUInt32 superBlockSize;
    /* 0x28 */ RwUInt32 entryPoint; /* the index of the first node to execute */
    /* 0x2C */ RwUInt32 pluginId;   /* the plugin that owns it, 0 for none */
    /* 0x30 */ RwUInt32 pluginData; /* the owner plugin's data */
};
CHECK_SIZEOF(struct RxPipeline, 0x34);

/* RxRenderStateVector flags */
#define rxRENDERSTATEFLAG_TEXTUREPERSPECTIVE 0x00000001
#define rxRENDERSTATEFLAG_ZTESTENABLE 0x00000002
#define rxRENDERSTATEFLAG_ZWRITEENABLE 0x00000004
#define rxRENDERSTATEFLAG_VERTEXALPHAENABLE 0x00000008
#define rxRENDERSTATEFLAG_FOGENABLE 0x00000010

/* A complete set of the render states that pipelines render with */
typedef struct RxRenderStateVector {
    /* 0x00 */ RwUInt32 Flags; /* rxRENDERSTATEFLAG_* */
    /* 0x04 */ RwShadeMode ShadeMode;
    /* 0x08 */ RwBlendFunction SrcBlend;
    /* 0x0C */ RwBlendFunction DestBlend;
    /* 0x10 */ RwRaster *TextureRaster;
    /* 0x14 */ RwTextureAddressMode AddressModeU;
    /* 0x18 */ RwTextureAddressMode AddressModeV;
    /* 0x1C */ RwTextureFilterMode FilterMode;
    /* 0x20 */ RwRGBA BorderColor;
    /* 0x24 */ RwFogType FogType;
    /* 0x28 */ RwRGBA FogColor;
} RxRenderStateVector;
CHECK_SIZEOF(RxRenderStateVector, 0x2C);

/* The pipeline module's globals in the engine: the free list pipelines are allocated from, the
 * default render states, and the current, generic and platform pipelines of atomics, world sectors
 * and materials */
typedef struct rwPipeGlobals {
    /* 0x00 */ RwFreeList *pipesFreeList;
    /* 0x04 */ RxRenderStateVector defaultRenderState;
    /* 0x30 */ RwLinkList allPipelines; /* cleared when the module opens */
    /* 0x38 */ RwUInt32 maxNodesPerPipe;
    /* 0x3C */ RxPipeline *currentAtomicPipeline;
    /* 0x40 */ RxPipeline *currentWorldSectorPipeline;
    /* 0x44 */ RxPipeline *currentMaterialPipeline;
    /* 0x48 */ RxPipeline *genericAtomicPipeline;
    /* 0x4C */ RxPipeline *genericWorldSectorPipeline;
    /* 0x50 */ RxPipeline *genericMaterialPipeline;
    /* 0x54 */ RxPipeline *platformAtomicPipeline;
    /* 0x58 */ RxPipeline *platformWorldSectorPipeline;
    /* 0x5C */ RxPipeline *platformMaterialPipeline;
} rwPipeGlobals;
CHECK_SIZEOF(rwPipeGlobals, 0x60);

extern RwInt32 _rxPipelineGlobalsOffset; /* engine plugin offset of the pipeline module's globals */

#define RXPIPELINEGLOBAL(var)                                                                      \
    (RWPLUGINOFFSET(rwPipeGlobals, RwEngineInstance, _rxPipelineGlobalsOffset)->var)

/* the heap pipelines execute with */
extern RxHeap *_rxHeapGlobal;

/* the context of the pipeline being executed */
extern RxExecutionContext _rxExecCtxGlobal;

/* the pipeline heap */
RxHeap *RxHeapCreate(RwUInt32 size); /* creates a heap of at least size bytes */
void RxHeapDestroy(RxHeap *heap);
RwBool _rxHeapReset(RxHeap *heap);          /* frees every block; FALSE on failure */
void RxHeapFree(RxHeap *heap, void *block); /* frees a block */

/* Resets a heap if anything was allocated from it since its last reset; FALSE on failure */
#define RxHeapReset(heap) ((heap)->dirty == FALSE ? TRUE : _rxHeapReset(heap))

void _rxPacketDestroy(RxPacket *packet);

/* opening and closing the pipeline library; each returns TRUE on success */
RwBool _rxPipelineOpen(void);
RwBool _rxPipelineClose(void);

/* creating, executing and destroying pipelines */
RxPipeline *RxPipelineCreate(void);
void _rxPipelineDestroy(RxPipeline *Pipeline);
/* destroys a node of a pipeline; in a locked pipeline the node is also removed from the node
 * array */
RxPipelineNode *PipelineNodeDestroy(RxPipelineNode *node, RxPipeline *pipeline);
RxHeap *RxHeapGetGlobalHeap(void); /* the heap pipelines execute with */
/* executes a pipeline on an object, first resetting the heap if heapReset is set; NULL on
 * failure */
RxPipeline *RxPipelineExecute(RxPipeline *pipeline, void *data, RwBool heapReset);

/* editing pipelines */
RxPipeline *RxPipelineLock(RxPipeline *pipeline); /* locks a pipeline for editing */
RwUInt32 *RxPipelineNodeFindOutputByIndex(RxPipelineNode *node, RwUInt32 outputindex);
RxPipelineNode *RxPipelineNodeFindInput(RxPipelineNode *node);
RxPipeline *RxLockedPipeUnlock(RxPipeline *pipeline);
/* adds a fragment of the NULL-terminated node definitions to a locked pipeline */
RxPipeline *RxLockedPipeAddFragment(RxPipeline *pipeline, RwUInt32 *firstIndex,
                                    RxNodeDefinition *nodeDef0, ...);
RxPipelineNode *RxPipelineFindNodeByName(RxPipeline *pipeline, const RwChar *name,
                                         RxPipelineNode *start, RwInt32 *nodeIndex);
/* connects an unconnected output of a node of a locked pipeline to another of its nodes; NULL on
 * failure */
RxPipeline *RxLockedPipeAddPath(RxPipeline *pipeline, RwUInt32 *out, RxPipelineNode *in);

/* the dependency pass of unlocking a pipeline: scratch space taken from the top and
 * the bottom of the free part of the superblock (NULL when it runs out), the number of distinct
 * cluster definitions of the nodes, and the pass itself, which returns 0 or the error code of
 * the problem it found */
void *StalacTiteAlloc(RwUInt32 size);
void *StalacMiteAlloc(RwUInt32 size);
RwUInt32 PipelineCalcNumUniqueClusters(RxPipeline *pipeline);
RwUInt32 _rxChaseDependencies(RxPipeline *pipeline);

/* sorts numElements records of elementSize bytes into ascending order of the unsigned key word at
 * elementKeyOffset in each, whose values lie between keyLo and keyHi */
void _rx_rxRadixExchangeSort(void *elements, RwUInt32 numElements, RwUInt32 elementSize,
                             RwUInt32 elementKeyOffset, RwUInt32 keyLo, RwUInt32 keyHi);

/* sets a render state vector to the default render states; NULL on failure */
RxRenderStateVector *RxRenderStateVectorSetDefaultRenderStateVector(RxRenderStateVector *rsvp);

typedef struct RwResEntry RwResEntry;
typedef void (*RwResEntryDestroyNotify)(RwResEntry *resEntry);

/* A resource entry: instanced data that the engine caches for an object, which follows it */
struct RwResEntry {
    /* 0x00 */ RwLLLink link; /* in the resources' use order */
    /* 0x08 */ RwInt32 size;
    /* 0x0C */ void *owner;
    /* 0x10 */ RwResEntry **ownerRef;
    /* 0x14 */ RwResEntryDestroyNotify destroyNotify;
};
CHECK_SIZEOF(struct RwResEntry, 0x18);

/* The resources module's globals in the engine. Entries are in one of two lists, used this frame
 * or before it; the lists swap roles each frame. */
typedef struct rwResources {
    /* 0x00 */ RwInt32 maxSize;     /* the bytes of the heap */
    /* 0x04 */ RwInt32 currentSize; /* the bytes of the entries in the heap */
    /* 0x08 */ RwInt32 reusageSize; /* the bytes of entries used this frame that were freed */
    /* 0x0C */ void *memHeap;       /* NULL when the heap size is 0 */
    /* 0x10 */ RwLinkList entriesA;
    /* 0x18 */ RwLinkList entriesB;
    /* 0x20 */ RwLinkList *freeEntries; /* the entries used before this frame */
    /* 0x24 */ RwLinkList *usedEntries; /* the entries used this frame, newest first */
} rwResources;
CHECK_SIZEOF(rwResources, 0x28);

extern RwModuleInfo resourcesModule;

#define RWRESOURCESGLOBAL(var)                                                                     \
    (RWPLUGINOFFSET(rwResources, RwEngineInstance, resourcesModule.globalsOffset)->var)

/* Moves a resource entry to the front of the use order */
#define RwResourcesUseResEntry(entry)                                                              \
    do {                                                                                           \
        if ((entry)->link.next != NULL) {                                                          \
            (entry)->link.prev->next = (entry)->link.next;                                         \
            (entry)->link.next->prev = (entry)->link.prev;                                         \
            (entry)->link.next = RWRESOURCESGLOBAL(usedEntries)->link.next;                        \
            (entry)->link.prev = &RWRESOURCESGLOBAL(usedEntries)->link;                            \
            RWRESOURCESGLOBAL(usedEntries)->link.next->prev = &(entry)->link;                      \
            RWRESOURCESGLOBAL(usedEntries)->link.next = &(entry)->link;                            \
        }                                                                                          \
    } while (0)

/* resources */
RwResEntry *RwResourcesAllocateResEntry(void *owner, RwResEntry **ownerRef, RwInt32 size,
                                        RwResEntryDestroyNotify destroyNotify);
RwBool RwResourcesFreeResEntry(RwResEntry *entry);
void _rwResourcesPurge(void);       /* starts a frame */
RwBool RwResourcesEmptyArena(void); /* frees all entries */

/* the resources heap */
RwBool _rwResHeapInit(void *resHeap, RwUInt32 size); /* initializes a heap of size bytes */
RwBool _rwResHeapClose(void *heap);                  /* destroys a heap */
void _rwResHeapFree(void *memory);                   /* frees a heap block */
void *_rwResHeapAlloc(void *resHeap, RwUInt32 size); /* allocates a heap block */

/* The characters of a texture name, with its terminator */
#define rwTEXTUREBASENAMELENGTH 32

typedef struct RwTexDictionary RwTexDictionary;

/* What the chunk of a texture says about it */
typedef enum RwTextureStreamFlags {
    rwNATEXTURESTREAMFLAG = 0,
    rwTEXTURESTREAMFLAGSUSERMIPMAPS = 1, /* its mipmaps were not generated */
    rwTEXTURESTREAMFLAGSFORCEENUMSIZEINT = 0x7FFFFFFF
} RwTextureStreamFlags;

/* A texture: its raster, the dictionary it is in, its names, filtering and addressing, and its
 * reference count (0x58 bytes) */
typedef struct RwTexture {
    /* 0x00 */ RwRaster *raster;
    /* 0x04 */ RwTexDictionary *dict;
    /* 0x08 */ RwLLLink lInDictionary;
    /* 0x10 */ RwChar name[rwTEXTUREBASENAMELENGTH];
    /* 0x30 */ RwChar mask[rwTEXTUREBASENAMELENGTH];
    /* 0x50 */ RwUInt32 filterAddressing; /* the filter mode in the low byte */
    /* 0x54 */ RwInt32 refCount;
} RwTexture;
CHECK_SIZEOF(RwTexture, 0x58);

/* A texture dictionary: the textures in it and its link in the list of dictionaries (0x18 bytes) */
struct RwTexDictionary {
    /* 0x00 */ RwObject object;
    /* 0x08 */ RwLinkList texturesInDict;
    /* 0x10 */ RwLLLink lInInstance;
};
CHECK_SIZEOF(struct RwTexDictionary, 0x18);

typedef struct RwLine {
    /* 0x00 */ RwV3d start;
    /* 0x0C */ RwV3d end;
} RwLine;
CHECK_SIZEOF(RwLine, 0x18);

/* A frame (while a hierarchy is being cloned, each frame's root holds its clone) */
struct RwFrame {
    /* 0x00 */ RwObject object;
    /* 0x08 */ RwLLLink inDirtyListLink;
    /* 0x10 */ RwMatrix modelling;
    /* 0x50 */ RwMatrix ltm;
    /* 0x90 */ RwLinkList objectList;
    /* 0x98 */ struct RwFrame *child;
    /* 0x9C */ struct RwFrame *next;
    /* 0xA0 */ struct RwFrame *root;
};
CHECK_SIZEOF_GC(struct RwFrame, 0xA4);
CHECK_SIZEOF_PS2(struct RwFrame, 0xB0);

/* The squared errors a matrix may have and still count as normal, orthogonal or the identity */
typedef struct RwMatrixTolerance {
    /* 0x0 */ RwReal Normal;
    /* 0x4 */ RwReal Orthogonal;
    /* 0x8 */ RwReal Identity;
} RwMatrixTolerance;
CHECK_SIZEOF(RwMatrixTolerance, 0xC);

/* optimises a matrix's flags, with a tolerance or the default one for NULL */
RwMatrix *RwMatrixOptimize(RwMatrix *matrix, const RwMatrixTolerance *tolerance);

/* The frame that a camera is attached to */
#define RwCameraGetFrame(camera) ((RwFrame *)(camera)->object.object.parent)

/* Stores a camera's fog distance and yields the camera; the camera expression is evaluated a second
 * time for the result (TFogSet's update calls CameraScreenManager::Instance again after the store
 * and drops the result) */
#define RwCameraSetFogDistance(camera, distance) (((camera)->fogPlane = (distance)), (camera))

#define rwMATRIXTYPENORMAL 0x1
#define rwMATRIXTYPEORTHOGONAL 0x2
#define rwMATRIXTYPEORTHONORMAL (rwMATRIXTYPENORMAL | rwMATRIXTYPEORTHOGONAL)
#define rwMATRIXINTERNALIDENTITY 0x20000

#define RwMatrixSetIdentity(m)                                                                     \
    do {                                                                                           \
        (m)->right.x = (m)->up.y = (m)->at.z = 1.0f;                                               \
        (m)->right.y = (m)->right.z = (m)->up.x = 0.0f;                                            \
        (m)->up.z = (m)->at.x = (m)->at.y = 0.0f;                                                  \
        (m)->pos.x = (m)->pos.y = (m)->pos.z = 0.0f;                                               \
        (m)->flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;                          \
    } while (0)

/* How a matrix operation combines with the matrix */
typedef enum RwOpCombineType {
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT = 1,
    rwCOMBINEPOSTCONCAT = 2,
    rwOPCOMBINETYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RwOpCombineType;

/* matrices */
RwMatrix *RwMatrixCreate(void);
RwBool RwMatrixDestroy(RwMatrix *matrix);
RwMatrix *RwMatrixUpdate(RwMatrix *matrix); /* clears the identity and orthonormal flags */
RwMatrix *RwMatrixTranslate(RwMatrix *matrix, const RwV3d *translation, RwOpCombineType combineOp);
RwMatrix *RwMatrixScale(RwMatrix *matrix, const RwV3d *scale, RwOpCombineType combineOp);
RwMatrix *RwMatrixMultiply(RwMatrix *dst, const RwMatrix *src1, const RwMatrix *src2);
RwMatrix *RwMatrixInvert(RwMatrix *dst, const RwMatrix *src);
RwMatrix *RwMatrixRotate(RwMatrix *matrix, const RwV3d *axis, RwReal angle,
                         RwOpCombineType combineOp);
RwMatrix *RwMatrixTransform(RwMatrix *matrix, const RwMatrix *transform, RwOpCombineType combineOp);
RwReal _rwMatrixDeterminant(const RwMatrix *matrix);
RwReal _rwMatrixOrthogonalError(const RwMatrix *matrix);
RwReal _rwMatrixNormalError(const RwMatrix *matrix);
RwReal _rwMatrixIdentityError(const RwMatrix *matrix);
void *_rwMatrixClose(void *instance, RwInt32 offset, RwInt32 size); /* closes the module */
void *_rwMatrixOpen(void *instance, RwInt32 offset, RwInt32 size);  /* opens the module */
/* sets the default tolerance */
RwBool RwEngineSetMatrixTolerances(const RwMatrixTolerance *const tolerance);
RwMatrix *RwMatrixOrthoNormalize(RwMatrix *dst, const RwMatrix *src);
RwMatrix *RwMatrixRotateOneMinusCosineSine(RwMatrix *matrix, const RwV3d *unitAxis,
                                           RwReal oneMinusCosine, RwReal sine,
                                           RwOpCombineType combineOp);

typedef struct RwSphere {
    /* 0x0 */ RwV3d center;
    /* 0xC */ RwReal radius;
} RwSphere;
CHECK_SIZEOF(RwSphere, 0x10);

/* A stream chunk's header, decoded (0x14 bytes) */
typedef struct RwChunkHeaderInfo {
    /* 0x00 */ RwUInt32 type;
    /* 0x04 */ RwUInt32 length;
    /* 0x08 */ RwUInt32 version;
    /* 0x0C */ RwUInt32 buildNum;
    /* 0x10 */ RwBool isComplex; /* whether the chunk holds other chunks */
} RwChunkHeaderInfo;
CHECK_SIZEOF(RwChunkHeaderInfo, 0x14);

/* streams */
RwBool _rwStreamReadChunkHeader(RwStream *stream, RwUInt32 *type, RwUInt32 *length,
                                RwUInt32 *version, RwUInt32 *buildNum);
RwStream *_rwStreamWriteVersionedChunkHeader(RwStream *stream, RwInt32 type, RwInt32 size,
                                             RwUInt32 version, RwUInt32 buildNum);
RwInt32 RwStreamFindChunk(RwStream *stream, RwUInt32 type, RwUInt32 *lengthOut,
                          RwUInt32 *versionOut);
void *RwMemLittleEndian32(void *mem, RwUInt32 size);
void *RwMemLittleEndian16(void *mem, RwUInt32 size);
void *RwMemNative32(void *mem, RwUInt32 size);
void *RwMemNative16(void *mem, RwUInt32 size);
/* Converts reals read from a stream to the engine real type, which already is a 32-bit float */
#define RwMemFloat32ToReal(mem, size) (mem)
RwStream *RwStreamWriteReal(RwStream *stream, const RwReal *reals, RwUInt32 numBytes);
RwStream *RwStreamWriteInt32(RwStream *stream, const RwInt32 *ints, RwUInt32 numBytes);
RwStream *RwStreamWriteInt16(RwStream *stream, const RwInt16 *ints, RwUInt32 numBytes);
RwStream *RwStreamReadInt16(RwStream *stream, RwInt16 *ints, RwUInt32 numBytes);
RwStream *RwStreamReadReal(RwStream *stream, RwReal *reals, RwUInt32 numBytes);
RwStream *RwStreamReadInt32(RwStream *stream, RwInt32 *ints, RwUInt32 numBytes);
RwStream *RwStreamReadChunkHeaderInfo(RwStream *stream, RwChunkHeaderInfo *chunkHeaderInfo);

/* What a stream reads from or writes to */
typedef enum RwStreamType {
    rwNASTREAM = 0,
    rwSTREAMFILE = 1,     /* an open file */
    rwSTREAMFILENAME = 2, /* a file the stream opens by name */
    rwSTREAMMEMORY = 3,
    rwSTREAMCUSTOM = 4,
    rwSTREAMTYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RwStreamType;

/* What a stream is opened for */
typedef enum RwStreamAccessType {
    rwNASTREAMACCESS = 0,
    rwSTREAMREAD = 1,
    rwSTREAMWRITE = 2,
    rwSTREAMAPPEND = 3,
    rwSTREAMACCESSTYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RwStreamAccessType;

/* A block of memory a memory stream reads, or receives what one wrote */
typedef struct RwMemory {
    /* 0x0 */ RwUInt8 *start;
    /* 0x4 */ RwUInt32 length;
} RwMemory;
CHECK_SIZEOF(RwMemory, 0x8);

/* A memory stream's state */
typedef struct RwStreamMemory {
    /* 0x0 */ RwUInt32 position;
    /* 0x4 */ RwUInt32 nSize; /* the bytes of memBlock */
    /* 0x8 */ RwUInt8 *memBlock;
} RwStreamMemory;
CHECK_SIZEOF(RwStreamMemory, 0xC);

/* A custom stream's functions and their data (0x14 bytes) */
typedef struct RwStreamCustom {
    /* 0x00 */ RwBool (*sfnclose)(void *data);
    /* 0x04 */ RwUInt32 (*sfnread)(void *data, void *buffer, RwUInt32 length);
    /* 0x08 */ RwBool (*sfnwrite)(void *data, const void *buffer, RwUInt32 length);
    /* 0x0C */ RwBool (*sfnskip)(void *data, RwUInt32 offset);
    /* 0x10 */ void *data;
} RwStreamCustom;
CHECK_SIZEOF(RwStreamCustom, 0x14);

/* The file of a file stream, or the file of a file name stream */
typedef union RwStreamFile {
    void *fpFile;
    const void *constfpFile;
} RwStreamFile;
CHECK_SIZEOF(RwStreamFile, 0x4);

/* What a stream reads and writes, by its type */
typedef union RwStreamUnion {
    RwStreamMemory memory;
    RwStreamFile file;
    RwStreamCustom custom;
} RwStreamUnion;
CHECK_SIZEOF(RwStreamUnion, 0x14);

/* A stream (0x24 bytes) */
struct RwStream {
    /* 0x00 */ RwStreamType type;
    /* 0x04 */ RwStreamAccessType accessType;
    /* 0x08 */ RwInt32 position;
    /* 0x0C */ RwStreamUnion Type;
    /* 0x20 */ RwBool rwOwned; /* whether the stream is from the stream free list */
};
CHECK_SIZEOF(struct RwStream, 0x24);

RwUInt32 RwStreamRead(RwStream *stream, void *buffer, RwUInt32 length);
RwStream *RwStreamWrite(RwStream *stream, const void *buffer, RwUInt32 length);
RwStream *RwStreamSkip(RwStream *stream, RwUInt32 offset);
/* close; data receives a written memory block */
RwBool RwStreamClose(RwStream *stream, void *pData);
RwStream *RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, const void *pData);

/* frames */
RwMatrix *RwFrameGetLTM(RwFrame *frame); /* the local-to-world matrix */

/* maths and intersection tests */
#ifdef PLATFORM_PS2
/* The PS2 has an instruction for the square root, and the PS2 release (SLUS-21261) has it in place:
 * 0x3F5CD4 in UpdateBoundingSphereCallBack and 0x2B8810 in SweepSphereInWorld, which divides only
 * if the root is positive. _rwInvSqrt repeats the instruction because the game's files expand one
 * level of inline functions. */
inline RwReal _rwSqrt(RwReal num) {
    register RwReal value = num;
    register RwReal root;
    // clang-format off
    asm {
        sqrt.s root, value
    }
    // clang-format on
    return root;
}
inline RwReal _rwInvSqrt(RwReal num) {
    register RwReal value = num;
    register RwReal root;
    // clang-format off
    asm {
        sqrt.s root, value
    }
    // clang-format on
    return root > 0.0f ? 1.0f / root : root;
}
#else
RwReal _rwSqrt(RwReal num);    /* sqrt(x) */
RwReal _rwInvSqrt(RwReal num); /* 1 / sqrt(x) */
#endif
RwReal RwV3dNormalize(RwV3d *out, const RwV3d *in); /* normalizes, returning the length */
RwReal RwV3dLength(const RwV3d *in);                /* the length of a vector */

/* Vector arithmetic. The debug build that the names come from (see the top of this file) has
 * functions for it; this build has the steps in place, so they are macros, which evaluate their
 * arguments more than once: with functions, which evaluate them once, SweepSphereTriangle and
 * TestSphereTriangle (USA (GUPE8P)) are 37 and 60 instructions shorter than the original. out may
 * be an operand of all but the cross product. */
#define RwV3dAdd(out, ina, inb)                                                                    \
    do {                                                                                           \
        (out)->x = (ina)->x + (inb)->x;                                                            \
        (out)->y = (ina)->y + (inb)->y;                                                            \
        (out)->z = (ina)->z + (inb)->z;                                                            \
    } while (0)
#define RwV3dSub(out, ina, inb)                                                                    \
    do {                                                                                           \
        (out)->x = (ina)->x - (inb)->x;                                                            \
        (out)->y = (ina)->y - (inb)->y;                                                            \
        (out)->z = (ina)->z - (inb)->z;                                                            \
    } while (0)
#define RwV3dScale(out, in, scalar)                                                                \
    do {                                                                                           \
        (out)->x = (in)->x * (scalar);                                                             \
        (out)->y = (in)->y * (scalar);                                                             \
        (out)->z = (in)->z * (scalar);                                                             \
    } while (0)
#define RwV3dNegate(out, in)                                                                       \
    do {                                                                                           \
        (out)->x = -(in)->x;                                                                       \
        (out)->y = -(in)->y;                                                                       \
        (out)->z = -(in)->z;                                                                       \
    } while (0)
#define RwV3dIncrementScaled(out, in, scalar)                                                      \
    do {                                                                                           \
        (out)->x += (in)->x * (scalar);                                                            \
        (out)->y += (in)->y * (scalar);                                                            \
        (out)->z += (in)->z * (scalar);                                                            \
    } while (0)
#define RwV3dCrossProduct(out, ina, inb)                                                           \
    do {                                                                                           \
        (out)->x = (ina)->y * (inb)->z - (ina)->z * (inb)->y;                                      \
        (out)->y = (ina)->z * (inb)->x - (ina)->x * (inb)->z;                                      \
        (out)->z = (ina)->x * (inb)->y - (ina)->y * (inb)->x;                                      \
    } while (0)
#define RwV3dDotProduct(ina, inb) ((ina)->x * (inb)->x + (ina)->y * (inb)->y + (ina)->z * (inb)->z)
/* Normalizes a vector and sets recip to the reciprocal of its length. Name inferred: that debug
 * build has the steps in place too, with length2 once for each. */
#define RwV3dNormalizeRecip(recip, out, in)                                                        \
    do {                                                                                           \
        RwReal length2 = RwV3dDotProduct(in, in);                                                  \
                                                                                                   \
        (recip) = _rwInvSqrt(length2);                                                             \
        RwV3dScale(out, in, recip);                                                                \
    } while (0)

/* whether a triangle meets a box */
RwBool RtIntersectionBBoxTriangle(const RwBBox *bbox, const RwV3d *v0, const RwV3d *v1,
                                  const RwV3d *v2);

/* whether a triangle meets a sphere, with the triangle's normal and the distance of the sphere's
 * center from its plane */
RwBool RtIntersectionSphereTriangle(const RwSphere *sphere, const RwV3d *v0, const RwV3d *v1,
                                    const RwV3d *v2, RwV3d *normal, RwReal *distance);

/* Where a sphere is with regard to a camera's view frustum */
typedef enum RwFrustumTestResult {
    rwSPHEREOUTSIDE = 0,
    rwSPHEREBOUNDARY = 1,
    rwSPHEREINSIDE = 2,
    rwFRUSTUMTESTRESULTFORCEENUMSIZEINT = 0x7FFFFFFF
} RwFrustumTestResult;

RwFrustumTestResult RwCameraFrustumTestSphere(const RwCamera *camera, const RwSphere *sphere);

/* free lists */
void _rwFreeListEnable(RwBool enabled); /* whether free lists may preallocate blocks */
RwFreeList *RwFreeListCreate(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment,
                             RwUInt32 hint);
RwFreeList *RwFreeListCreateAndPreallocateSpace(RwInt32 entrySize, RwInt32 entriesPerBlock,
                                                RwInt32 alignment, RwInt32 numBlocksToPreallocate,
                                                RwFreeList *inPlaceSpaceForFreeListStruct,
                                                RwUInt32 hint);
RwBool RwFreeListDestroy(RwFreeList *freeList);
void *_rwFreeListAllocReal(RwFreeList *freeList, RwUInt32 hint);    /* allocates an entry */
RwFreeList *_rwFreeListFreeReal(RwFreeList *freeList, void *entry); /* frees an entry */

/* The parameters an engine is opened with */
typedef struct RwEngineOpenParams {
    /* 0x0 */ void *displayID; /* the device's display (inferred) */
} RwEngineOpenParams;
CHECK_SIZEOF(RwEngineOpenParams, 0x4);

/* The flags of a video mode */
typedef enum RwVideoModeFlag {
    rwVIDEOMODEEXCLUSIVE = 0x1,
    rwVIDEOMODEINTERLACE = 0x2,
    rwVIDEOMODEFFINTERLACE = 0x4,
    rwVIDEOMODE_PS2_FSAASHRINKBLIT = 0x100,
    rwVIDEOMODE_PS2_FSAAREADCIRCUIT = 0x200,
    rwVIDEOMODE_XBOX_WIDESCREEN = 0x100,
    rwVIDEOMODE_XBOX_PROGRESSIVE = 0x200,
    rwVIDEOMODE_XBOX_FIELD = 0x400,
    rwVIDEOMODE_XBOX_10X11PIXELASPECT = 0x800,
    rwVIDEOMODEFLAGFORCEENUMSIZEINT = 0x7FFFFFFF
} RwVideoModeFlag;

/* A video mode (0x18 bytes) */
typedef struct RwVideoMode {
    /* 0x00 */ RwInt32 width;
    /* 0x04 */ RwInt32 height;
    /* 0x08 */ RwInt32 depth;
    /* 0x0C */ RwVideoModeFlag flags;
    /* 0x10 */ RwInt32 refRate;
    /* 0x14 */ RwInt32 format;
} RwVideoMode;
CHECK_SIZEOF(RwVideoMode, 0x18);

/* The device the engine opens on */
RwDevice *_rwDeviceGetHandle(void);
RwBool _rwDeviceRegisterPlugin(void);
/* sets the gamma correction */
RwBool RwImageSetGamma(RwReal gammaValue);
/* the pipeline library's plugin attach step: it has nothing to attach and returns TRUE,
 * which the engine ORs into its plugin offsets */
RwBool _rwPipeAttach(void);

/* the opening and closing callbacks of the core modules the engine registers */
void *_rwVectorClose(void *instance, RwInt32 offset, RwInt32 size); /* closes the vector module */
void *_rwVectorOpen(void *instance, RwInt32 offset, RwInt32 size);  /* opens the vector module */
void *_rwFrameOpen(void *instance, RwInt32 offset, RwInt32 size);   /* opens the frame module */
void *_rwFrameClose(void *instance, RwInt32 offset, RwInt32 size);  /* closes the frame module */
void *_rwStreamModuleOpen(void *instance, RwInt32 offset, RwInt32 size);
void *_rwStreamModuleClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwCameraOpen(void *instance, RwInt32 offset, RwInt32 size);   /* opens the camera module */
void *_rwCameraClose(void *instance, RwInt32 offset, RwInt32 size);  /* closes the camera module */
void *_rwImageOpen(void *instance, RwInt32 offset, RwInt32 size);    /* opens the image module */
void *_rwImageClose(void *instance, RwInt32 offset, RwInt32 size);   /* closes the image module */
void *_rwRasterOpen(void *instance, RwInt32 offset, RwInt32 size);   /* opens the raster module */
void *_rwRasterClose(void *instance, RwInt32 offset, RwInt32 size);  /* closes the raster module */
void *_rwTextureOpen(void *instance, RwInt32 offset, RwInt32 size);  /* opens the texture module */
void *_rwTextureClose(void *instance, RwInt32 offset, RwInt32 size); /* closes the texture module */
/* opens the pipeline module */
void *_rwRenderPipelineOpen(void *instance, RwInt32 offset, RwInt32 size);
/* closes the pipeline module */
void *_rwRenderPipelineClose(void *instance, RwInt32 offset, RwInt32 size);
/* opens the chunk group module */
void *_rwChunkGroupOpen(void *instance, RwInt32 offset, RwInt32 size);
/* closes the chunk group module */
void *_rwChunkGroupClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwIm3DOpen(void *instance, RwInt32 offset, RwInt32 size);  /* opens the immediate module */
void *_rwIm3DClose(void *instance, RwInt32 offset, RwInt32 size); /* closes the immediate module */
/* opens the resources module */
void *_rwResourcesOpen(void *instance, RwInt32 offset, RwInt32 size);
/* closes the resources module */
void *_rwResourcesClose(void *instance, RwInt32 offset, RwInt32 size);
RwBool _rwStringOpen(void); /* sets the engine's string functions */
void _rwStringClose(void);  /* does nothing */

/* memory */
RwBool _rwMemoryOpen(const RwMemoryFunctions *memFuncs); /* open; NULL uses the C library */
void _rwMemoryClose(void);
RwMemoryFunctions *RwOsGetMemoryInterface(void); /* the engine's memory functions */

RwBool _rwpathisabsolute(const RwChar *path); /* whether a file path is absolute */

/* frames */
extern RwPluginRegistry frameTKList; /* the frame plugin registry */
RwInt32 RwFrameRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                    RwPluginDataChunkWriteCallBack writeCB,
                                    RwPluginDataChunkGetSizeCallBack getSizeCB);
RwInt32 RwFrameRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                              RwPluginObjectConstructor constructCB,
                              RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwFrame *RwFrameUpdateObjects(RwFrame *frame);
RwFrame *_rwFrameCloneAndLinkClones(RwFrame *root); /* clones a hierarchy */
RwFrame *_rwFramePurgeClone(RwFrame *root);         /* forgets the clones made of a hierarchy */
RwBool RwFrameDirty(const RwFrame *frame);          /* whether the frame's hierarchy is dirty */
RwBool RwFrameDestroyHierarchy(RwFrame *frame);
RwFrame *RwFrameCreate(void);
RwFrame *RwFrameGetRoot(const RwFrame *frame);
RwFrame *RwFrameAddChildNoUpdate(RwFrame *parent, RwFrame *child);
RwFrame *RwFrameAddChild(RwFrame *parent, RwFrame *child); /* adds a child and marks it dirty */
RwBool RwFrameDestroy(RwFrame *frame);
RwFrame *RwFrameRemoveChild(RwFrame *child); /* removes a child from its parent */
RwFrame *
RwFrameForAllChildren(RwFrame *frame, RwFrameCallBack callBack,
                      void *data); /* calls a function for each child, until it returns NULL */
RwFrame *RwFrameTranslate(RwFrame *frame, const RwV3d *translation, RwOpCombineType combineOp);
RwFrame *RwFrameScale(RwFrame *frame, const RwV3d *scale, RwOpCombineType combine);
RwFrame *RwFrameTransform(RwFrame *frame, const RwMatrix *transform, RwOpCombineType combineOp);
RwFrame *RwFrameRotate(RwFrame *frame, const RwV3d *axis, RwReal angle, RwOpCombineType combineOp);
RwFrame *RwFrameSetIdentity(RwFrame *frame);   /* sets the modelling matrix to the identity */
void _rwFrameSyncHierarchyLTM(RwFrame *frame); /* synchronizes a dirty hierarchy's LTMs */

/* A frame's private flags: what of its hierarchy (on the root) or its subtree needs
 * synchronizing */
#define rwFRAMEPRIVATEHIERARCHYSYNCLTM 0x01
#define rwFRAMEPRIVATEHIERARCHYSYNCOBJ 0x02
#define rwFRAMEPRIVATESUBTREESYNCLTM 0x04
#define rwFRAMEPRIVATESUBTREESYNCOBJ 0x08

/* The frames of a stream (8 bytes) */
typedef struct rwFrameList {
    /* 0x0 */ RwFrame **frames;
    /* 0x4 */ RwInt32 numFrames;
} rwFrameList;
CHECK_SIZEOF(rwFrameList, 0x8);

rwFrameList *_rwFrameListStreamRead(RwStream *stream, rwFrameList *frameList);
rwFrameList *_rwFrameListDeinitialize(rwFrameList *frameList); /* deinitialise */

/* objects attached to frames */
void _rwObjectHasFrameSetFrame(void *object, RwFrame *frame);
void _rwObjectHasFrameReleaseFrame(void *object);

/* textures */
RwTexture *RwTextureStreamRead(RwStream *stream);
RwBool RwTextureDestroy(RwTexture *texture); /* destroy (releases a reference) */
RwTexture *RwTextureRead(const RwChar *name, const RwChar *maskName);
RwTexture *RwTextureCreate(RwRaster *raster);
RwTexture *RwTextureSetName(RwTexture *texture, const RwChar *name);
RwTexture *RwTextureSetMaskName(RwTexture *texture, const RwChar *maskName);
RwTexture *RwTextureSetRaster(RwTexture *texture, RwRaster *raster);
RwTexture *RwTexDictionaryFindNamedTexture(RwTexDictionary *dict, const RwChar *name);
RwBool RwTexDictionaryForAllTexDictionaries(RwTexDictionary *(*callBack)(RwTexDictionary *dict,
                                                                         void *data),
                                            void *data); /* calls a function for each dictionary */
RwBool RwTextureGenerateMipmapName(RwChar *name, RwChar *maskName, RwUInt8 mipLevel,
                                   RwInt32 format); /* a mip level's names */

/* texture dictionaries */
RwTexDictionary *RwTexDictionaryCreate(void);
RwBool RwTexDictionaryDestroy(RwTexDictionary *dict);
RwTexDictionary *RwTexDictionarySetCurrent(RwTexDictionary *dict);
RwTexDictionary *RwTexDictionaryGetCurrent(void);
const RwTexDictionary *
RwTexDictionaryForAllTextures(const RwTexDictionary *dict,
                              RwTexture *(*fpCallBack)(RwTexture *texture, void *data),
                              void *pData); /* calls a function for each texture */
RwTexture *RwTexDictionaryAddTexture(RwTexDictionary *dict, RwTexture *texture);
extern RwPluginRegistry textureTKList; /* the texture plugin registry */
extern RwPluginRegistry texDictTKList; /* the texture dictionary plugin registry */

/* texture mipmapping settings */
RwBool RwTextureSetMipmapping(RwBool enable);     /* sets whether new textures are mipmapped */
RwBool RwTextureGetMipmapping(void);              /* whether new textures are mipmapped */
RwBool RwTextureSetAutoMipmapping(RwBool enable); /* sets whether their mipmaps are generated */
RwBool RwTextureGetAutoMipmapping(void);          /* whether their mipmaps are generated */

/* strings in streams */
RwUInt32 _rwStringStreamGetSize(const RwChar *string);                      /* the chunk size */
const RwChar *_rwStringStreamWrite(const RwChar *string, RwStream *stream); /* writes a chunk */
RwChar *_rwStringStreamFindAndRead(RwChar *string, RwStream *stream);       /* reads a chunk */

/* texture streams */
RwInt32 RwTextureRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                      RwPluginDataChunkWriteCallBack writeCB,
                                      RwPluginDataChunkGetSizeCallBack getSizeCB);
RwUInt32 RwTextureStreamGetSize(const RwTexture *texture);
const RwTexture *RwTextureStreamWrite(const RwTexture *texture, RwStream *stream);
RwTexDictionary *RwTexDictionaryStreamRead(RwStream *stream); /* texture dictionary stream read */

RwBool _rwDeviceSystemRequest(RwDevice *device, RwInt32 requestID, void *pOut, void *pInOut,
                              RwInt32 numIn);

/* RwImage flags */
#define rwIMAGEALLOCATED 0x1      /* the image owns its pixels */
#define rwIMAGEGAMMACORRECTED 0x2 /* the pixels are gamma corrected */

/* An image (inferred) */
typedef struct RwImage {
    /* 0x00 */ RwInt32 flags;
    /* 0x04 */ RwInt32 width;
    /* 0x08 */ RwInt32 height;
    /* 0x0C */ RwInt32 depth;
    /* 0x10 */ RwInt32 stride;
    /* 0x14 */ RwUInt8 *cpPixels;
    /* 0x18 */ RwRGBA *palette;
} RwImage;
CHECK_SIZEOF(RwImage, 0x1C);

/* images */
void _rwImageGammaCorrectArrayOfRGBA(RwRGBA *rgbaOut, RwRGBA *rgbaIn, RwInt32 numEls);
RwImage *RwImageCreate(RwInt32 width, RwInt32 height, RwInt32 depth);
RwBool RwImageDestroy(RwImage *image);
RwImage *RwImageAllocatePixels(RwImage *image);
RwImage *RwImageSetFromRaster(RwImage *image, RwRaster *raster); /* reads a raster */
RwImage *RwImageFreePixels(RwImage *image);
RwImage *RwImageMakeMask(RwImage *image); /* sets each pixel's alpha to its brightest component */
RwImage *RwImageApplyMask(RwImage *image, const RwImage *mask); /* applies a mask's alpha */
/* the extension of the image file found for a name */
const RwChar *RwImageFindFileType(const RwChar *imageName);
/* registers an extension's read and write functions (stripped from retail) */
RwBool RwImageRegisterImageFormat(const RwChar *extension,
                                  RwImage *(*imageRead)(const RwChar *imageName),
                                  RwImage *(*imageWrite)(RwImage *image, const RwChar *imageName));
RwImage *RwImageRead(const RwChar *imageName);
RwImage *RwImageReadMaskedImage(const RwChar *imageName, const RwChar *maskName);
RwRGBA *RwRGBASetFromPixel(RwRGBA *rgbOut, RwUInt32 pixelValue, RwInt32 rasterFormat);
RwImage *RwImageCopy(RwImage *destImage, const RwImage *sourceImage);
RwImage *RwImageGammaCorrect(RwImage *image); /* gamma corrects the palette or pixels */
RwImage *RwImageResample(RwImage *dstImage,
                         const RwImage *srcImage); /* resamples a 32-bit image into another */
RwImage *RwImageCreateResample(const RwImage *srcImage, RwInt32 width,
                               RwInt32 height); /* a 32-bit copy resampled to a new size */
RwImage *RwImageFindRasterFormat(RwImage *ipImage, RwInt32 nRasterType, RwInt32 *npWidth,
                                 RwInt32 *npHeight, RwInt32 *npDepth,
                                 RwInt32 *npFormat); /* the raster format that suits an image */

/* The color statistics of a palette quantizer leaf or box (0x1C bytes): the weight, the weighted
 * sums of red, green, blue and alpha (red and blue scaled for perceptual distance), the weighted
 * squared error, and the palette index */
typedef struct _rwPalQuantLeafNode {
    /* 0x00 */ RwReal weight;
    /* 0x04 */ RwRGBAReal ac;
    /* 0x14 */ RwReal var;
    /* 0x18 */ RwUInt8 palIndex;
} _rwPalQuantLeafNode;
CHECK_SIZEOF(_rwPalQuantLeafNode, 0x1C);

/* The 16 children of a palette quantizer tree node, one per combination of a bit of red, green,
 * blue and alpha (0x40 bytes) */
typedef struct _rwPalQuantBranchNode {
    /* 0x00 */ struct _rwPalQuantOctNode *dir[16];
} _rwPalQuantBranchNode;
CHECK_SIZEOF(_rwPalQuantBranchNode, 0x40);

/* A palette quantizer tree node: its statistics and its children (0x5C bytes) */
typedef struct _rwPalQuantOctNode {
    /* 0x00 */ _rwPalQuantLeafNode Leaf;
    /* 0x1C */ _rwPalQuantBranchNode Branch;
} _rwPalQuantOctNode;
CHECK_SIZEOF(_rwPalQuantOctNode, 0x5C);

/* A box of quantized colors: its lower and upper corners in tree cells (0x20 bytes) */
typedef struct _rwPalQuantRGBABox {
    /* 0x00 */ RwInt32 col0[4];
    /* 0x10 */ RwInt32 col1[4];
} _rwPalQuantRGBABox;
CHECK_SIZEOF(_rwPalQuantRGBABox, 0x20);

/* A palette quantizer: the boxes the colors are split into, their errors and statistics, and the
 * tree the colors are added to (0x4008 bytes) */
typedef struct RwPalQuant {
    /* 0x0000 */ _rwPalQuantRGBABox Mcube[256];
    /* 0x2000 */ RwReal Mvv[256];
    /* 0x2400 */ _rwPalQuantLeafNode Mvol[256];
    /* 0x4000 */ _rwPalQuantOctNode *root;
    /* 0x4004 */ RwFreeList *cubefreelist;
} RwPalQuant;
CHECK_SIZEOF(RwPalQuant, 0x4008);

/* palette quantization */
RwBool RwPalQuantInit(RwPalQuant *pq);                                /* initialize */
void RwPalQuantAddImage(RwPalQuant *pq, RwImage *img, RwReal weight); /* adds the colors */
RwInt32 RwPalQuantResolvePalette(RwRGBA *palette, RwInt32 maxcols, RwPalQuant *pq);
void RwPalQuantMatchImage(RwUInt8 *dstpixels, RwInt32 dststride, RwInt32 dstdepth, RwBool dstPacked,
                          RwPalQuant *pq, RwImage *img); /* matches an image to the palette */
void RwPalQuantTerm(RwPalQuant *pq);                     /* terminate */

/* generates a raster's mip levels from an image, or from its first level */
/* generates the mip levels */
RwBool RwTextureRasterGenerateMipmaps(RwRaster *raster, RwImage *image);

/* rasters */
/* copy the frame buffer into a camera texture */
void RwGameCubeCameraTextureFlush(RwRaster *raster, RwBool boxFilter);
#ifdef PLATFORM_PS2
/* Inferred name. Returns the last finished PlayStation 2 display raster stored at SLUS_212.61
 * 0x8820A8 (SLPM_661.66 0x882BA8, SLES_535.42 0x884228, SLKA_253.35 0x882C28; getter at 0x24C6D8,
 * paired with the draw raster at +4, created at 0x24BA08 and updated at 0x24B508). */
RwRaster *GetSkyDisplayRaster(void);
/* Inferred name. Returns the current PlayStation 2 draw raster stored at SLUS_212.61 0x8820AC
 * (SLPM_661.66 0x882BAC, SLES_535.42 0x88422C, SLKA_253.35 0x882C2C; getter at 0x24C6E0). */
RwRaster *GetSkyDrawRaster(void);
/* Gives the raster a place of its own in the texture cache, or takes it away again. */
RwBool RpSkyTexCacheRasterLock(RwRaster *raster, RwBool lock);
/* Sets a PlayStation 2 Sky render state (SLUS_212.61 0x2422B8, states 1..5; name verified against
 * an unstripped PS2 binary of Sonic Heroes). State 2 writes the GS ALPHA_1 blend register. */
RwBool RpSkyRenderStateSet(RwInt32 state, void *value);
#endif
RwRaster *RwRasterCreate(RwInt32 width, RwInt32 height, RwInt32 depth, RwInt32 flags);
RwBool RwRasterDestroy(RwRaster *raster);
RwRaster *RwRasterGetOffset(RwRaster *raster, RwInt16 *xOffset, RwInt16 *yOffset);
RwRaster *RwRasterUnlock(RwRaster *raster);
RwRaster *RwRasterUnlockPalette(RwRaster *raster);
RwInt32 RwRasterRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                               RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwUInt8 *RwRasterLockPalette(RwRaster *raster, RwInt32 lockMode);
RwInt32 RwRasterGetNumLevels(RwRaster *raster); /* the number of mip levels */
RwRaster *RwRasterSubRaster(RwRaster *subRaster, RwRaster *raster, RwRect *rect);
RwUInt8 *RwRasterLock(RwRaster *raster, RwUInt8 level, RwInt32 lockMode);
/* sets the pixels from an image */
RwRaster *RwRasterSetFromImage(RwRaster *raster, RwImage *image);
const RwChar *RwImageSetPath(const RwChar *path);

/* files (inferred) */
void *RwFopen(const RwChar *name, const RwChar *access); /* open */
RwInt32 RwFclose(void *fptr);
size_t RwFread(void *addr, size_t size, size_t count, void *fptr);
size_t RwFwrite(const void *addr, size_t size, size_t count, void *fptr);
RwInt32 RwFseek(void *fptr, long offset, RwInt32 origin);
RwChar *fn_8047A518(RwChar *buffer, RwInt32 maxLen, void *fptr); /* reads a line */
RwBool RwFexist(const RwChar *name);
RwBool RwFeof(void *fptr);   /* whether at the end */
RwInt32 RwFtell(void *fptr); /* the position */

/* A list of fixed-size entries in one growable array (0x10 bytes) */
typedef struct RwSList {
    /* 0x0 */ RwUInt8 *listElements;
    /* 0x4 */ RwInt32 numElementsFilled;
    /* 0x8 */ RwInt32 numElementsAlloced;
    /* 0xC */ RwInt32 entrySize;
} RwSList;
CHECK_SIZEOF(RwSList, 0x10);
RwSList *_rwSListCreate(RwInt32 size, RwUInt32 hint);
void *_rwSListGetNewEntries(RwSList *sList, RwInt32 size, RwUInt32 hint);
void *_rwSListGetArray(RwSList *sList);
RwBool _rwSListDestroy(RwSList *sList);
void *_rwSListGetNewEntry(RwSList *sList, RwUInt32 hint);
RwInt32 _rwSListGetNumEntries(RwSList *sList);
void *_rwSListGetEntry(RwSList *sList, RwInt32 index);
RwSList *_rwSListEmpty(RwSList *sList); /* empties */
void *_rwSListToArray(RwSList *sList);  /* destroys the list, keeping its entries */
void *_rwSListGetBegin(RwSList *sList); /* the first entry */
void *_rwSListGetEnd(RwSList *sList);
RwSList *_rwSListDestroyEndEntries(RwSList *sList, RwInt32 count); /* drops entries from the end */

#ifdef PLATFORM_PS2
/* An immediate mode 3D vertex (0x24 bytes) of the PS2 (names of the members inferred). The color
 * stands in front of the normal: where EffectLocusRW3::BuildVertices copies a whole vertex in the
 * PS2 release (SLUS-21261), it copies four bytes at 0xC and three floats at 0x10 (0x5D1A68). */
typedef struct RxObjSpace3DVertex {
    /* 0x00 */ RwV3d position;
    /* 0x0C */ RwRGBA color;
    /* 0x10 */ RwV3d normal;
    /* 0x1C */ RwReal u;
    /* 0x20 */ RwReal v;
} RxObjSpace3DVertex;
CHECK_SIZEOF(RxObjSpace3DVertex, 0x24);

/* A vertex for immediate mode 3D drawing */
typedef RxObjSpace3DVertex RwIm3DVertex;

/* Set the position, the normal and the color of an immediate mode 3D vertex. The PS2 release takes
 * the address of the color and writes its bytes through that pointer (DrawLine, 0x2C3884). */
#define RwIm3DVertexSetPos(vert, px, py, pz)                                                       \
    do {                                                                                           \
        RwV3d _rwIm3DVertexPos;                                                                    \
        _rwIm3DVertexPos.x = (px);                                                                 \
        _rwIm3DVertexPos.y = (py);                                                                 \
        _rwIm3DVertexPos.z = (pz);                                                                 \
        (vert)->position = _rwIm3DVertexPos;                                                       \
    } while (0)
#define RwIm3DVertexSetNormal(vert, pnx, pny, pnz)                                                 \
    do {                                                                                           \
        RwV3d _rwIm3DVertexNormal;                                                                 \
        _rwIm3DVertexNormal.x = (pnx);                                                             \
        _rwIm3DVertexNormal.y = (pny);                                                             \
        _rwIm3DVertexNormal.z = (pnz);                                                             \
        (vert)->normal = _rwIm3DVertexNormal;                                                      \
    } while (0)
#define RwIm3DVertexSetRGBA(vert, pr, pg, pb, pa)                                                  \
    do {                                                                                           \
        RwRGBA *_rwIm3DVertexColor = &(vert)->color;                                               \
        _rwIm3DVertexColor->red = (pr);                                                            \
        _rwIm3DVertexColor->green = (pg);                                                          \
        _rwIm3DVertexColor->blue = (pb);                                                           \
        _rwIm3DVertexColor->alpha = (pa);                                                          \
    } while (0)
#else
/* An immediate mode 3D vertex (0x24 bytes). The scalar members are flat rather than nested
 * RwV3d/RwRGBA structs: struct assignment in EffectLocusRW3::BuildVertices (USA (GUPE8P)
 * 0x80439B18) copies vertices with six float loads/stores, four byte loads/stores, and two float
 * loads/stores, whereas nested structs emit word copies. */
typedef struct RxObjSpace3DVertex {
    /* 0x00 */ RwReal x;
    /* 0x04 */ RwReal y;
    /* 0x08 */ RwReal z;
    /* 0x0C */ RwReal nx;
    /* 0x10 */ RwReal ny;
    /* 0x14 */ RwReal nz;
    /* 0x18 */ RwUInt8 r;
    /* 0x19 */ RwUInt8 g;
    /* 0x1A */ RwUInt8 b;
    /* 0x1B */ RwUInt8 a;
    /* 0x1C */ RwReal u;
    /* 0x20 */ RwReal v;
} RxObjSpace3DVertex;
CHECK_SIZEOF(RxObjSpace3DVertex, 0x24);

/* A vertex for immediate mode 3D drawing */
typedef RxObjSpace3DVertex RwIm3DVertex;

/* Set the position, the normal and the colour of an immediate mode 3D vertex. Each evaluates its
 * arguments into a local RwV3d/RwRGBA temporary before writing the flat vertex members: the
 * ELEC_LIGHT gadget's UpdateCone (USA 0x801536F8) loads all three components before the first
 * store, and EffectLocusRW3::BuildVertices (USA 0x80439B18) needs the same temporary-backed scalar
 * stores for both position and colour (direct stores to RwUInt8 fields alias the source colour).
 * The temporaries use the reserved _rwIm3DVertex prefix so no caller variable is captured. An
 * inline function instead of the macros changes UpdateCone's frame (0x1B0 vs 0x190 bytes). */
#define RwIm3DVertexSetPos(vert, px, py, pz)                                                       \
    do {                                                                                           \
        RwV3d _rwIm3DVertexPos;                                                                    \
        _rwIm3DVertexPos.x = (px);                                                                 \
        _rwIm3DVertexPos.y = (py);                                                                 \
        _rwIm3DVertexPos.z = (pz);                                                                 \
        (vert)->x = _rwIm3DVertexPos.x;                                                            \
        (vert)->y = _rwIm3DVertexPos.y;                                                            \
        (vert)->z = _rwIm3DVertexPos.z;                                                            \
    } while (0)
#define RwIm3DVertexSetNormal(vert, pnx, pny, pnz)                                                 \
    do {                                                                                           \
        RwV3d _rwIm3DVertexNormal;                                                                 \
        _rwIm3DVertexNormal.x = (pnx);                                                             \
        _rwIm3DVertexNormal.y = (pny);                                                             \
        _rwIm3DVertexNormal.z = (pnz);                                                             \
        (vert)->nx = _rwIm3DVertexNormal.x;                                                        \
        (vert)->ny = _rwIm3DVertexNormal.y;                                                        \
        (vert)->nz = _rwIm3DVertexNormal.z;                                                        \
    } while (0)
#define RwIm3DVertexSetRGBA(vert, pr, pg, pb, pa)                                                  \
    do {                                                                                           \
        RwRGBA _rwIm3DVertexColor;                                                                 \
        _rwIm3DVertexColor.red = (pr);                                                             \
        _rwIm3DVertexColor.green = (pg);                                                           \
        _rwIm3DVertexColor.blue = (pb);                                                            \
        _rwIm3DVertexColor.alpha = (pa);                                                           \
        (vert)->r = _rwIm3DVertexColor.red;                                                        \
        (vert)->g = _rwIm3DVertexColor.green;                                                      \
        (vert)->b = _rwIm3DVertexColor.blue;                                                       \
        (vert)->a = _rwIm3DVertexColor.alpha;                                                      \
    } while (0)
#endif

typedef RwUInt16 RwImVertexIndex;

#ifdef PLATFORM_PS2
/* An immediate mode 2D vertex (0x40 bytes) of the PS2 (names of the members inferred). In the PS2
 * release (SLUS-21261) LockonMarkImpl::BuildQuad (0x3DE780) writes every member but the padding. */
struct RwIm2DVertex {
    /* 0x00 */ RwReal x;
    /* 0x04 */ RwReal y;
    /* 0x08 */ RwReal z;
    /* 0x0C */ RwReal cameraZ; /* camera space depth */
    /* 0x10 */ RwReal u;
    /* 0x14 */ RwReal v;
    /* 0x18 */ RwReal recipZ; /* the reciprocal of the camera space depth */
    /* 0x1C */ RwUInt32 pad1;
    /* 0x20 */ RwReal r; /* 0.0f to 255.0f, as the other three */
    /* 0x24 */ RwReal g;
    /* 0x28 */ RwReal b;
    /* 0x2C */ RwReal a;
    /* 0x30 */ RwUInt32 pad2[4];
} RW_QUADWORD_ALIGN;
CHECK_SIZEOF(struct RwIm2DVertex, 0x40);
#else
/* An immediate mode 2D vertex (0x18 bytes) */
struct RwIm2DVertex {
    /* 0x00 */ RwReal x;
    /* 0x04 */ RwReal y;
    /* 0x08 */ RwReal z;
    /* 0x0C */ RwUInt8 r;
    /* 0x0D */ RwUInt8 g;
    /* 0x0E */ RwUInt8 b;
    /* 0x0F */ RwUInt8 a;
    /* 0x10 */ RwReal u;
    /* 0x14 */ RwReal v;
};
CHECK_SIZEOF(struct RwIm2DVertex, 0x18);
#endif

/* GameCube device driver state (inferred) */
struct _GXRenderModeObj;
extern struct _GXRenderModeObj *_RwDlRenderMode; /* the render mode of the frame buffer */
/* The display the engine is opened with: the render mode (NULL for the TV format's default), the
 * pixel format and the FIFO size (inferred). RwEngineOpenParams::displayID points to one. */
typedef struct RwGameCubeDeviceConfig {
    /* 0x0 */ void *renderMode; /* a GXRenderModeObj */
    /* 0x4 */ RwInt32 pixFmt;   /* a GXPixelFmt */
    /* 0x8 */ RwUInt32 fifoSize;
} RwGameCubeDeviceConfig;
CHECK_SIZEOF(RwGameCubeDeviceConfig, 0xC);
extern RwInt32 _RwDlFSAA;           /* non-zero while subraster viewports are at double height */
extern RwInt32 _RwDlHalfHeight;     /* a frame buffer line that scissor boxes are split at */
extern RwInt32 _RwDlFSAATop;        /* selects which side of that line scissor boxes cover */
extern RwTexture *_RwDlTexture;     /* 2D vertices are textured while its raster is set */
extern RwRaster *_RwDlRasterWhite;  /* a white 4x4 raster, set on _RwDlTexture for a NULL texture */
extern RwInt32 _RwDlPixelFormat;    /* the frame buffer's GX pixel format */
extern RwInt32 _RwDlCurPixelFormat; /* the GX pixel format currently set */
extern RwInt32 _RwGameCubeTextureExtOffset; /* the texture plugin's offset */
void _rwDlTextureRasterFlush(void);         /* sets up the texture of textured 2D vertices */

/* Write an immediate mode vertex, 2D or 3D, to the GX FIFO: its position and colour, and with
 * _rwDlSendVertexUV its texture coordinates as well (names inferred) */
#define _rwDlSendVertex(vert)                                                                      \
    do {                                                                                           \
        GXPosition3f32((vert)->x, (vert)->y, (vert)->z);                                           \
        GXColor4u8((vert)->r, (vert)->g, (vert)->b, (vert)->a);                                    \
    } while (0)

#define _rwDlSendVertexUV(vert)                                                                    \
    do {                                                                                           \
        _rwDlSendVertex(vert);                                                                     \
        GXTexCoord2f32((vert)->u, (vert)->v);                                                      \
    } while (0)

/* GameCube 2D immediate mode */
RwBool _rwDlIm2DRenderLine(RwIm2DVertex *verts, RwInt32 numVertices, RwInt32 vert1,
                           RwInt32 vert2); /* draws a line */
RwBool _rwDlIm2DRenderTriangle(RwIm2DVertex *verts, RwInt32 numVertices, RwInt32 vert1,
                               RwInt32 vert2, RwInt32 vert3); /* draws a triangle */
RwBool _rwDlIm2DRenderPrimitive(RwPrimitiveType primType, RwIm2DVertex *verts,
                                RwInt32 numVertices); /* draws a primitive */
RwBool _rwDlIm2DRenderIndexedPrimitive(RwPrimitiveType primType, RwIm2DVertex *verts,
                                       RwInt32 numVertices, RwImVertexIndex *indices,
                                       RwInt32 numIndices); /* draws an indexed primitive */

/* GameCube device standard functions */
RwBool _rwDlCameraBeginUpdate(void *out, void *cameraIn, RwInt32 numIn);
RwBool _rwDlCameraEndUpdate(void *out, void *inOut, RwInt32 numIn);
RwBool _rwDlCameraClear(void *cameraIn, void *colorIn, RwInt32 clearFlags);
RwBool _rwDlRasterShowRaster(void *out, void *inOut, RwInt32 numIn);
RwInt32 _rwDlFindMSB(RwInt32 num);
RwBool _rwDlRGBToPixel(void *pixelOut, void *colIn, RwInt32 format);
RwBool _rwDlPixelToRGB(void *rgbOut, void *pixel, RwInt32 format);
RwBool _rwDlImageGetFromRaster(void *imageIn, void *rasterIn, RwInt32 numIn);
RwBool _rwDlRasterSetFromImage(void *rasterIn, void *imageIn, RwInt32 numIn);
RwBool _rwDlImageFindRasterFormat(void *rasterIn, void *imageIn, RwInt32 flags);
RwBool _rwDlRasterDestroy(void *out, void *rasterIn, RwInt32 numIn);
RwBool _rwDlRasterCreate(void *out, void *rasterIn, RwInt32 flags);
RwBool _rwDlTextureSetRaster(void *textureIn, void *rasterIn, RwInt32 numIn);
RwBool _rwDlRasterLock(void *pixelsIn, void *rasterIn, RwInt32 accessMode);
RwBool _rwDlRasterUnlock(void *out, void *rasterIn, RwInt32 numIn);
RwBool _rwDlRasterLockPalette(void *palette, void *rasterIn, RwInt32 accessMode);
RwBool _rwDlRasterUnlockPalette(void *out, void *rasterIn, RwInt32 numIn);
RwBool _rwDlRasterClear(void *out, void *inOut, RwInt32 packedColor);
RwBool _rwDlRasterClearRect(void *out, void *rectIn, RwInt32 packedColor);
RwBool _rwDlRasterRender(void *rasterIn, void *rectIn, RwInt32 numIn);
RwBool _rwDlRasterRenderScaled(void *rasterIn, void *rectIn, RwInt32 numIn);
RwBool _rwDlRasterRenderFast(void *rasterIn, void *rectIn, RwInt32 numIn);
RwBool _rwDlSetRasterContext(void *out, void *rasIn, RwInt32 numIn);
RwBool _rwDlRasterSubRaster(void *raster, void *pIn, RwInt32 numIn);
RwBool _rwDlNativeTextureGetSize(void *sizeIn, void *textureIn, RwInt32 numIn);
RwBool _rwDlRasterGetNumMipLevels(void *mipLevels, void *rasterIn, RwInt32 numIn);

/* native texture write and read, whose out argument is the stream */
RwBool _rwDlNativeTextureWrite(void *streamIn, void *textureIn, RwInt32 numIn);
RwBool _rwDlNativeTextureRead(void *streamIn, void *textureIn, RwInt32 numIn);

/* The GX draw sync tokens: resource entries and rasters note the token of the draw that last used
 * them. Tokens wrap below the maximum. Both variables are volatile: the functions that issue a
 * token reread the current one after comparing it, and the token test stores the one it read back
 * and rereads it, with no other store in between. */
#define rwGAMECUBEMAXSYNCTOKEN 0xE000
extern volatile RwUInt16 _RwDlTokenLastSeen; /* read back from GX; new entries start with it */
extern volatile RwUInt16 _RwDlTokenCurrent;  /* the next one to be issued */

RwBool _rwDlTokenQueryDone(RwUInt16 token); /* whether the GPU has passed a token */

/* The other three are functions of the debug build and macros here */
#define _rwDlTokenGetCurrent() (_RwDlTokenCurrent)

#define _rwDlTokenSendNew()                                                                        \
    do {                                                                                           \
        GXSetDrawSync(_RwDlTokenCurrent);                                                          \
        _RwDlTokenCurrent = (_RwDlTokenCurrent + 1) % rwGAMECUBEMAXSYNCTOKEN;                      \
    } while (0)

/* Waits until the GPU is done with the draw that used a token, first issuing it if it is the
 * current one */
#define _rwDlTokenWaitDone(token)                                                                  \
    do {                                                                                           \
        if ((token) == _RwDlTokenCurrent) {                                                        \
            _rwDlTokenSendNew();                                                                   \
        }                                                                                          \
        while (!_rwDlTokenQueryDone(token)) {                                                      \
        }                                                                                          \
    } while (0)

/* GameCube device driver functions in later units */
RwBool _rwDlSetRenderState(RwRenderState state, void *param);
RwBool _rwDlGetRenderState(RwRenderState state, void *param);
void _rwDlRasterPluginAttach(void);  /* registers the raster plugin */
void _rwDlTexturePluginAttach(void); /* registers the texture plugin */
void _rwDlRasterCamera_ZClearRect(RwRaster *raster, RwRect *rect, RwRGBA *color,
                                  RwInt32 clearFlags); /* clears a raster rectangle */
void _rwDlRenderStateOpen(void);                       /* finishes starting the device */
void _rwDlRenderStateClose(void);                      /* starts stopping the device */

/* immediate mode 3D vertex flags (RwIm3DTransformFlags) */
#define rwIM3D_VERTEXUV 0x1
/* every vertex is opaque: DrawUtility.cpp passes it when its colour's alpha is 0xFF */
#define rwIM3D_ALLOPAQUE 0x2
#define rwIM3D_NOCLIP 0x4
#define rwIM3D_VERTEXXYZ 0x8
#define rwIM3D_VERTEXRGBA 0x10

/* A vertex in camera space (0x28 bytes); not used by the GameCube pipelines */
typedef struct RxCamSpace3DVertex {
    /* 0x00 */ RwV3d cameraVertex;
    /* 0x0C */ RwUInt8 clipFlags;
    /* 0x0D */ RwUInt8 pad[3];
    /* 0x10 */ RwRGBAReal col;
    /* 0x20 */ RwReal u;
    /* 0x24 */ RwReal v;
} RxCamSpace3DVertex;
CHECK_SIZEOF(RxCamSpace3DVertex, 0x28);

/* How much of each kind of light a material reflects */
typedef struct RwSurfaceProperties {
    /* 0x0 */ RwReal ambient;
    /* 0x4 */ RwReal specular;
    /* 0x8 */ RwReal diffuse;
} RwSurfaceProperties;
CHECK_SIZEOF(RwSurfaceProperties, 0xC);

/* What a mesh is rendered with (0xBC bytes); not used by the GameCube pipelines */
typedef struct RxMeshStateVector {
    /* 0x00 */ RwInt32 Flags;
    /* 0x04 */ void *SourceObject;
    /* 0x08 */ RwMatrix Obj2World;
    /* 0x48 */ RwMatrix Obj2Cam;
    /* 0x88 */ RwSurfaceProperties SurfaceProperties;
    /* 0x94 */ RwTexture *Texture;
    /* 0x98 */ RwRGBA MatCol;
    /* 0x9C */ RxPipeline *Pipeline;
    /* 0xA0 */ RwPrimitiveType PrimType;
    /* 0xA4 */ RwUInt32 NumElements;
    /* 0xA8 */ RwUInt32 NumVertices;
    /* 0xAC */ RwInt32 ClipFlagsOr;
    /* 0xB0 */ RwInt32 ClipFlagsAnd;
    /* 0xB4 */ void *SourceMesh;
    /* 0xB8 */ void *DataObject;
} RxMeshStateVector;
CHECK_SIZEOF_GC(RxMeshStateVector, 0xBC);

/* The transformed vertices and primitive an Im3D render pipeline works on */
typedef struct _rwIm3DPoolStash {
    /* 0x00 */ RwUInt32 flags; /* rwIM3D_* */
    /* 0x04 */ RwMatrix *ltm;  /* the vertices' frame, or NULL */
    /* 0x08 */ RwUInt32 numVerts;
    /* 0x0C */ RxObjSpace3DVertex *objVerts;
    /* 0x10 */ RxCamSpace3DVertex *camVerts;     /* not used by the GameCube pipelines */
    /* 0x14 */ RwIm2DVertex *devVerts;           /* not used by the GameCube pipelines */
    /* 0x18 */ RxMeshStateVector *meshState;     /* not used by the GameCube pipelines */
    /* 0x1C */ RxRenderStateVector *renderState; /* not used by the GameCube pipelines */
    /* 0x20 */ RxPipeline *pipeline;
    /* 0x24 */ RwPrimitiveType primType;
    /* 0x28 */ RwImVertexIndex *indices;
    /* 0x2C */ RwUInt32 numIndices;
} _rwIm3DPoolStash;
CHECK_SIZEOF(_rwIm3DPoolStash, 0x30);

/* The vertices of the current immediate mode 3D transform */
typedef struct rwIm3DPool {
    /* 0x00 */ RwUInt16 numElements;
    /* 0x02 */ RwUInt16 pad;
    /* 0x04 */ void *elements; /* the vertices, NULL when no transform is active */
    /* 0x08 */ RwInt32 stride;
    /* 0x0C */ _rwIm3DPoolStash stash;
} rwIm3DPool;
CHECK_SIZEOF(rwIm3DPool, 0x3C);

/* An Im3D render pipeline per primitive type */
typedef struct rwIm3DRenderPipelines {
    /* 0x00 */ RxPipeline *triList;
    /* 0x04 */ RxPipeline *triFan;
    /* 0x08 */ RxPipeline *triStrip;
    /* 0x0C */ RxPipeline *lineList;
    /* 0x10 */ RxPipeline *polyLine;
    /* 0x14 */ RxPipeline *pointList;
} rwIm3DRenderPipelines;
CHECK_SIZEOF(rwIm3DRenderPipelines, 0x18);

/* The immediate module's globals in the engine: the current transform and render pipelines,
 * the platform's, and the current transform */
typedef struct rwImmediGlobals {
    /* 0x00 */ RxPipeline *im3DTransformPipeline;
    /* 0x04 */ rwIm3DRenderPipelines im3DRenderPipelines;
    /* 0x1C */ RxPipeline *platformIm3DTransformPipeline;
    /* 0x20 */ rwIm3DRenderPipelines platformIm3DRenderPipelines;
    /* 0x38 */ rwIm3DPool curPool;
} rwImmediGlobals;
CHECK_SIZEOF(rwImmediGlobals, 0x74);

extern RwModuleInfo _rwIm3DModule; /* the immediate module */

#define RWIMMEDIGLOBAL(var)                                                                        \
    (RWPLUGINOFFSET(rwImmediGlobals, RwEngineInstance, _rwIm3DModule.globalsOffset)->var)

/* immediate mode 3D */
/* transforms vertices for the render functions below; NULL on failure */
void *RwIm3DTransform(RwIm3DVertex *pVerts, RwUInt32 numVerts, RwMatrix *ltm, RwUInt32 flags);
RwBool RwIm3DEnd(void); /* ends the transform */
RwBool RwIm3DRenderIndexedPrimitive(RwPrimitiveType primType, RwImVertexIndex *indices,
                                    RwInt32 numIndices);
/* renders the transformed vertices in order */
RwBool RwIm3DRenderPrimitive(RwPrimitiveType primType);
/* set the transform pipeline and a primitive type's render pipeline; NULL restores the
 * platform's. They return the pipeline set, or NULL */
RxPipeline *RwIm3DSetTransformPipeline(RxPipeline *pipeline);
RxPipeline *RwIm3DSetRenderPipeline(RxPipeline *pipeline, RwPrimitiveType primType);

/* the GameCube Im3D pipelines: create and destroy the transform pipeline and the
 * render pipelines; the creators return FALSE on failure */
RwBool _rwIm3DCreatePlatformTransformPipeline(RxPipeline **globalPipe);
void _rwIm3DDestroyPlatformTransformPipeline(RxPipeline **globalPipe);
void _rwIm3DDestroyPlatformRenderPipelines(rwIm3DRenderPipelines *globalPipes);
RwBool _rwIm3DCreatePlatformRenderPipelines(rwIm3DRenderPipelines *globalPipes);

/* the node definitions of the GameCube Im3D pipelines */
RxNodeDefinition *RxNodeDefinitionGetGameCubeImmInstance(void);   /* the transform node */
RxNodeDefinition *RxNodeDefinitionGetGameCubeSubmitNoLight(void); /* the render node */

RwReal RwV2dLength(const RwV2d *v); /* the length of a vector */

/* cameras */
RwCamera *RwCameraEndUpdate(RwCamera *camera);
RwCamera *RwCameraBeginUpdate(RwCamera *camera);
RwCamera *RwCameraClear(RwCamera *camera, RwRGBA *color, RwInt32 clearMode);
RwCamera *RwCameraShowRaster(RwCamera *camera, void *dev, RwUInt32 flags);
RwBool _rwFrameSyncDirty(void);              /* synchronizes dirty frames; returns TRUE */
void _rwPipeInitForCamera(RwCamera *camera); /* the pipeline library's camera hook; does nothing */
RwRaster *RwRasterShowRaster(RwRaster *raster, void *dev, RwUInt32 flags);
extern RwPluginRegistry cameraTKList; /* the camera plugin registry */
RwCamera *RwCameraCreate(void);
RwCamera *RwCameraSetViewWindow(RwCamera *camera, const RwV2d *viewWindow);
RwCamera *RwCameraSetViewOffset(RwCamera *camera, const RwV2d *offset);
RwCamera *RwCameraSetNearClipPlane(RwCamera *camera, RwReal nearClip);
RwCamera *RwCameraSetFarClipPlane(RwCamera *camera, RwReal farClip);
RwCamera *RwCameraSetProjection(RwCamera *camera, RwCameraProjection projection);
RwInt32 RwCameraRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                     RwPluginDataChunkWriteCallBack writeCB,
                                     RwPluginDataChunkGetSizeCallBack getSizeCB);
RwCamera *RwCameraStreamRead(RwStream *stream);
RwBool RwCameraDestroy(RwCamera *camera);

/* transforms a point by a matrix and returns out */
RwV3d *RwV3dTransformPoint(RwV3d *pointOut, const RwV3d *pointIn, const RwMatrix *matrix);
RwV3d *RwV3dTransformPoints(RwV3d *pointsOut, const RwV3d *pointsIn, RwInt32 numPoints,
                            const RwMatrix *matrix);
RwV3d *RwV3dTransformVector(RwV3d *vectorOut, const RwV3d *vectorIn, const RwMatrix *matrix);

/* The current camera's view transform: the inverse of the camera frame's LTM combined
 * with a transform from the camera's view offset, set when a camera begins its update
 * (_rwDlCameraBeginUpdate) */
extern RwMatrix _RwDlInvCamLTM;

/* calls a function for each entry in use in a free list */
RwFreeList *RwFreeListForAllUsed(RwFreeList *freeList, void (*fpCallBack)(void *mem, void *data),
                                 void *pData);

/* plugin registration with cameras and textures (the user data plugin registers with
 * them in RenderWare's attach order, between frames and lights and after materials) */
RwInt32 RwCameraRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                               RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);
RwInt32 RwTextureRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                                RwPluginObjectConstructor constructCB,
                                RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB);

/* errors */
void *_rwColorOpen(void *instance, RwInt32 offset, RwInt32 size); /* opens a counted module */
void *_rwColorClose(void *instance, RwInt32 offset, RwInt32 size);
void *_rwErrorOpen(void *object, RwInt32 offset, RwInt32 size); /* opens the error module */
void *_rwErrorClose(void *object, RwInt32 offset, RwInt32 size);
RwError *RwErrorSet(RwError *code);
RwError *RwErrorGet(RwError *code); /* takes the pending error */
RwInt32 _rwerror(RwInt32 code, ...);

/* Reports an error of a plugin; args is the parenthesized error code and its arguments */
#define RWERRORPLUGIN(errorPluginID, args)                                                         \
    do {                                                                                           \
        RwError _rwErrorCode;                                                                      \
                                                                                                   \
        _rwErrorCode.pluginID = (errorPluginID);                                                   \
        _rwErrorCode.errorCode = _rwerror args;                                                    \
        RwErrorSet(&_rwErrorCode);                                                                 \
    } while (0)

/* Reports an error of the core */
#define RWERRORCORE(args) RWERRORPLUGIN(rwID_COREPLUGIN, args)

/* the engine and its plugins */
RwUInt32 RwEngineGetVersion(void);
RwInt32 RwEngineRegisterPlugin(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor initCB,
                               RwPluginObjectDestructor termCB);
/* the engine plugin offset of a plugin, or -1 */
RwInt32 RwEngineGetPluginOffset(RwUInt32 pluginID);
RwVideoMode *RwEngineGetVideoModeInfo(RwVideoMode *modeinfo, RwInt32 modeIndex);
RwInt32 RwEngineGetCurrentVideoMode(void);
RwBool RwEngineStop(void);
RwBool RwEngineStart(void);
RwBool RwEngineClose(void);
RwBool RwEngineOpen(RwEngineOpenParams *initParams);
RwBool RwEngineTerm(void); /* terminate */
RwBool RwEngineInit(const RwMemoryFunctions *memFuncs, RwUInt32 openFlags,
                    RwUInt32 resArenaSize); /* initialize */
/* Waits for the queued frames, then gives the shown external frame buffer and the one the next
 * frame is copied to (src/rw/driver/gcn/dldevice.c). */
void RwGameCubeGetXFBs(void **xfbDisp, void **xfbCopy);

/* The records of the dependency pass of unlocking a pipeline (the unit p2dep.c); RxLockedPipeUnlock
 * reserves their scratch in the pipeline's superblock */
typedef struct RwReqEntry RwReqEntry;
typedef struct RwScopeTrace RwScopeTrace;

/* A cluster that a node or the nodes after it need, or that one of its outputs passes on (name
 * inferred) */
struct RwReqEntry {
    /* 0x00 */ RxClusterDefinition *clusterDef;
    /* 0x04 */ RxClusterValidityReq required;
    /* 0x08 */ RwUInt32 inputs; /* the node's inputs that do not yet invalidate it */
    /* 0x0C */ RwScopeTrace *st;
    /* 0x10 */ RwReqEntry *next;
    /* 0x14 */ rxReq *req;            /* the list that holds the entry */
    /* 0x18 */ RwUInt32 outbf;        /* the outputs that pass the cluster on, bit per output */
    /* 0x1C */ RwUInt32 assignedslot; /* the packet slot of the cluster, -1 until one is given */
    /* 0x20 */ RxPipelineNode *originatingNode; /* the node whose requirement it is */
};
CHECK_SIZEOF(struct RwReqEntry, 0x24);

/* The requirements of a node: room for one entry per distinct cluster of the pipeline */
struct rxReq {
    /* 0x00 */ RwUInt32 numReqs;
    /* 0x04 */ RwUInt32 maxReqs;
    /* 0x08 */ RwUInt32 slotsUsed; /* the packet slots taken at the node, bit per slot */
    /* 0x0C */ RwReqEntry *reqs;
    /* 0x10 */ RxPipelineNode *node;
};
CHECK_SIZEOF(struct rxReq, 0x14);

/* A scope: requirements of successive nodes that carry the same cluster in the same packet slot.
 * Merged scopes are chained to the first one, which alone stays in the list of scopes (name
 * inferred). */
struct RwScopeTrace {
    /* 0x0 */ RwReqEntry *head;           /* chained through next */
    /* 0x4 */ RwScopeTrace *continuation; /* the next scope merged into this one */
    /* 0x8 */ RwScopeTrace *next;         /* in the list of scopes */
    /* 0xC */ RwScopeTrace *parent;       /* the scope this one was merged into */
};
CHECK_SIZEOF(struct RwScopeTrace, 0x10);

#ifdef __cplusplus
}
#endif

#endif
