#ifndef GAME_FN_80038E84_H
#define GAME_FN_80038E84_H

#include "rw/rwcore.h"

struct RpClump;

extern "C" void fn_80038FC0(RpClump *clump);
extern "C" void fn_80038F94(RpClump *clump);
extern "C" RwFrame *fn_80038E84(RwFrame *frame, int id);
/* Attaches the animation hierarchy of clump to its frames (fn_804474D8): the hierarchy of the
 * clump's root frame, or else the first one found below it (behaviour from its body). */
extern "C" void fn_80038C84(RpClump *clump);
/* Returns the frame of the hierarchy node with the given id: it searches the node table of the
 * hierarchy of the clump's root frame and, when that finds none, the frames below the root
 * (fn_8048752C with 0x80038DD8). Returns null when no node has the id (behaviour from its
 * body). */
extern "C" RwFrame *fn_80038D24(RpClump *clump, int id);
/* Passes color with a callback (0x800393E4) to fn_80456C54 for the clump (behaviour from its
 * body; the meaning of the colour is not known). */
extern "C" void fn_80039114(RpClump *clump, const RwRGBAReal *color);
/* For each material of each atomic of clump that has UV animations: sets their time to time when
 * it is not negative, advances them by delta and applies them when the material's MatFX effect is
 * a UV transform. Does nothing for a null clump (behaviour from its body in
 * Game/fn_80039B94.cpp). Six of its callers pass a time step and -1.0f; fn_8032EFE4 passes 0.0f
 * and the float at 0x38 of its object (USA (GUPE8P) 0x8032F1CC), which sets the time. */
extern "C" void fn_80039B94(RpClump *clump, float delta, float time);
/* Store flag in the byte at USA (GUPE8P) 0x805EE0D8, then pass frame with a callback (0x80039178,
 * 0x80039288) to fn_80456C54 for the clump (behaviour from their bodies; what the callbacks do
 * with the frame and the flag is not known). */
extern "C" void fn_80038F2C(RpClump *clump, RwFrame *frame, u8 flag);
extern "C" void fn_80038F60(RpClump *clump, RwFrame *frame, u8 flag);

#endif
