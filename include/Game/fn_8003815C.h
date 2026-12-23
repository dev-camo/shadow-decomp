#ifndef GAME_FN_8003815C_H
#define GAME_FN_8003815C_H

#include <rw/rpworld.h>

extern "C" {
/* Multiply the environment map coefficient of each environment map material by 0.45 and clamp
 * the result to 0..1: of the materials of every atomic of clump that has a geometry
 * (fn_8003815C), or of the materials of world (fn_80038120). Both do nothing for a null clump or
 * world (behaviour from their bodies). */
void fn_8003815C(RpClump *clump);
void fn_80038120(RpWorld *world);
/* Sets the filter mode of each texture of dictionary whose raster has mip levels to filterMode
 * (rwFILTER*) and sets its LOD values again, and of the others to rwFILTERLINEAR for
 * rwFILTERLINEARMIPLINEAR and to rwFILTERNEAREST otherwise (RwTexDictionaryForAllTextures with
 * fn_80038B88). Returns TRUE (behaviour from its body). */
int fn_80038B58(RwTexDictionary *dictionary, int filterMode);
}

#endif
