#ifndef GAME_CSD_CSDCHUNKTAGS_H
#define GAME_CSD_CSDCHUNKTAGS_H

#include <dolphin/types.h>

/* The tags of the chunks in SEGA's NN format, which the library's project files have
 * (docs/PROVENANCE.md has the sources). The second letter stands for the platform: the PS2 release
 * (SLUS-21261) has "NSIF" and "NSTL" for "NGIF" and "NGTL". So the tags are variables
 * (csdPlatform.cpp), which the library's RenderWare initialisation (InitLibraryRW) fills in as
 * multi-character constants. ResolveProject reads only the first and the last of them.
 *
 * The names are inferred from what the sources say about the chunks. They do not describe "NGMT",
 * whose name comes from the format's records for morph targets (NNS_MORPHTARGETLIST). The file name
 * is not an original one. */
extern u32 g_csdFileHeaderTag;          /* "NGIF": information, which a file begins with */
extern u32 g_csdTextureListChunkTag;    /* "NGTL" */
extern u32 g_csdObjectChunkTag;         /* "NGOB" */
extern u32 g_csdMotionChunkTag;         /* "NGMO" */
extern u32 g_csdMorphMotionChunkTag;    /* "NGMM" */
extern u32 g_csdCameraMotionChunkTag;   /* "NGMC" */
extern u32 g_csdLightMotionChunkTag;    /* "NGML" */
extern u32 g_csdMaterialMotionChunkTag; /* "NGMA" */
extern u32 g_csdLightChunkTag;          /* "NGLI" */
extern u32 g_csdCameraChunkTag;         /* "NGCA" */
extern u32 g_csdMorphTargetChunkTag;    /* "NGMT" */
extern u32 g_csdNodeNameChunkTag;       /* "NGNN" */
extern u32 g_csdOffsetListChunkTag;     /* "NOF0": where the file has pointers */
extern u32 g_csdEndChunkTag;            /* "NEND": ends the list of chunks */

#endif
