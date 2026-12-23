#ifndef GAME_FN_80038E84_H
#define GAME_FN_80038E84_H

#include "rw/rwcore.h"

struct RpAtomic;
struct RpClump;

/* The atomic flag that keeps fn_80038F94 and fn_80038FC0 from changing an atomic's render flag
 * (0x8; the code at USA (GUPE8P) 0x80167AD4 sets it while it clears rpATOMICRENDER). */
extern const int lbl_805F1A88;
/* Clear (fn_80038FC0) or set (fn_80038F94) rpATOMICRENDER on each atomic of clump that does not
 * have the flag lbl_805F1A88 (behaviour from their bodies). */
extern "C" void fn_80038FC0(RpClump *clump);
extern "C" void fn_80038F94(RpClump *clump);
/* Returns the atomic of clump that follows atomic in the order RpClumpForAllAtomics visits them,
 * the first one when atomic is null, and null when atomic is the last one or not in clump or when
 * clump is null (behaviour from its body). */
extern "C" RpAtomic *fn_80038FEC(RpClump *clump, RpAtomic *atomic);
/* Makes the geometry of each atomic of clump modulate the material colours; the geometries are not
 * checked (behaviour from its body). */
extern "C" void fn_800390E8(RpClump *clump);
/* Returns the first frame below frame, depth first and not counting frame itself, whose animation
 * node ID (RpHAnimFrameGetID) is id, or null when none has it (behaviour from its body). */
extern "C" RwFrame *fn_80038E84(RwFrame *frame, int id);
/* Passes to RpHAnimHierarchyAttach (attach to the frames) the animation hierarchy found below the
 * root of the clump's frame: every child of the root that has a hierarchy stores it, and the
 * children of one without are searched in turn, so with several hierarchies the last one found is
 * used and null is passed when there is none. The root's own hierarchy is not looked at. The clump
 * must have a frame, and a hierarchy below the root with a valid parent frame, because
 * RpHAnimHierarchyAttach reads it at once (neither is checked; behaviour from its body). */
extern "C" void fn_80038C84(RpClump *clump);
/* Returns the frame of the hierarchy node with the given id: it searches the node table of the
 * hierarchy of the clump's root frame and, when that finds none, the frames below the root
 * (RwFrameForAllChildren with 0x80038DD8). Returns null when no node has the id. The clump must
 * have a frame (not checked; behaviour from its body). */
extern "C" RwFrame *fn_80038D24(RpClump *clump, int id);
/* Passes color with a callback (0x800393E4) to RpClumpForAllAtomics for the clump (behaviour from
 * its body; the meaning of the colour is not known). */
extern "C" void fn_80039114(RpClump *clump, const RwRGBAReal *color);
/* For each material of each atomic of clump that has UV animations: sets their time to time when
 * it is not negative, advances them by delta and applies them when the material's MatFX effect is
 * a UV transform. Does nothing for a null clump (behaviour from its body in
 * Game/fn_80039B94.cpp). Six of its callers pass a time step and -1.0f; fn_8032EFE4 passes 0.0f
 * and the float at 0x38 of its object (USA (GUPE8P) 0x8032F1CC), which sets the time. */
extern "C" void fn_80039B94(RpClump *clump, float delta, float time);
/* Set (fn_80038F2C) or clear (fn_80038F60) rpATOMICRENDER on atomics of clump: on a skinned
 * atomic when one of its vertices uses the bone boneIndex (the loop also reads the bone indices of
 * one vertex past the last), and on another atomic when its frame is frame or a child of frame
 * that is not the last child; an atomic without a frame is selected when frame is null or has any
 * child (behaviour from their bodies). The bone index is kept as a byte. */
extern "C" void fn_80038F2C(RpClump *clump, RwFrame *frame, RwInt32 boneIndex);
extern "C" void fn_80038F60(RpClump *clump, RwFrame *frame, RwInt32 boneIndex);

#endif
