#ifndef GAME_SYSTEM_CLUMPUTILITY_H
#define GAME_SYSTEM_CLUMPUTILITY_H

#include "rw/rwcore.h"

struct MaterialParam;
struct RpAtomic;
struct RpClump;
struct RpWorld;

/* Functions for the clumps, frames and textures of the game's models (file name inferred). An
 * unstripped PS2 binary of Sonic Heroes has most of them, and their names are from there; the
 * comments say where a name is inferred. None of the functions checks its arguments unless its
 * comment says so. */

/* The flag of an atomic (0x8) that keeps objRpClumpForAllAtomicsToHide and
 * objRpClumpForAllAtomicsToRender from changing the atomic's render flag. GadgetParticleCtrl sets
 * it on the atomics that stand for effects when it hides them (name inferred). */
extern const int g_atomicFlagRenderLocked;

/* Clear or set the render flag of each atomic of clump that does not have the flag
 * g_atomicFlagRenderLocked. */
void objRpClumpForAllAtomicsToHide(RpClump *clump);
void objRpClumpForAllAtomicsToRender(RpClump *clump);

/* Clear or set the render flag of some atomics of clump: of a skinned atomic when one of its
 * vertices uses the bone boneIndex (the loop also reads the bone indices of one vertex past the
 * last), of another atomic when its frame is frame or a child of frame that is not the last child.
 * An atomic without a frame is selected when frame is null or has any child. The bone index is kept
 * as a byte. Sonic Heroes has only the first function; the second is named after it. */
void objRpClumpForTheAtomicsToHide(RpClump *clump, RwFrame *frame, RwUInt32 boneIndex);
void objRpClumpForTheAtomicsToRender(RpClump *clump, RwFrame *frame, RwUInt32 boneIndex);

/* Returns the atomic of clump that follows atomic in the order RpClumpForAllAtomics visits them,
 * the first one when atomic is null, and null when atomic is the last one or not in clump or when
 * clump is null. */
RpAtomic *objRpClumpGetAtomic(RpClump *clump, RpAtomic *atomic);

/* Returns the child of frame that follows child, the first child when child is null, and null when
 * child is the last one or not a child of frame. The two callbacks that use it have it expanded,
 * and the linker dropped its copy; Sonic Heroes keeps one. */
RwFrame *objRwFrameGetChildFrame(RwFrame *frame, RwFrame *child);

/* Makes the geometry of each atomic of clump modulate the material colours. */
void objRpClumpForAllGeometrysToModulateMaterialColor(RpClump *clump);
/* Sets the components of every material's colour whose value in color is not negative (0 to 1) and
 * makes the geometries modulate the material colours. */
void objRpClumpForAllMaterialsToChangeMaterialColor(RpClump *clump, RwRGBAReal *color);

/* Clears the lighting flag (rpGEOMETRYLIGHT) of the geometry of each atomic of clump. */
void objRpClumpForAllGeometrysToIgnoreLights(RpClump *clump);
/* Installs on each atomic of clump a render callback that selects and applies entry lightNum of the
 * light table (CLIGHT) before it calls the render callback that it replaced. */
void objRpClumpForAllAtomicsToSetRenderCallbackToUseLight(RpClump *clump, RwUInt32 lightNum);

/* Sets the filter mode of each texture of dictionary whose raster has mip levels to filterMode and
 * sets its LOD values again, and of the others to rwFILTERLINEAR for rwFILTERLINEARMIPLINEAR and to
 * rwFILTERNEAREST otherwise. Returns TRUE. */
RwBool objChangeTextureFilterMode(RwTexDictionary *dictionary, RwTextureFilterMode filterMode);

/* Passes to RpHAnimHierarchyAttach the animation hierarchy found below the root of the clump's
 * frame: every child of the root that has a hierarchy stores it, and the children of one without
 * are searched in turn, so with several hierarchies the last one found is used and null is passed
 * when there is none. The root's own hierarchy is not looked at. The clump must have a frame, and a
 * hierarchy below the root with a valid parent frame, because RpHAnimHierarchyAttach reads it at
 * once. The name is inferred: a class of Sonic Heroes has a function of this name that does the
 * same in another way. */
void objClumpHierarchyAttach(RpClump *clump);
/* Returns the frame of the hierarchy node with the ID id: it searches the node table of the
 * hierarchy of the clump's root frame and, when that finds none, the frames below the root. Returns
 * null when no node has the ID. The clump must have a frame. The name is inferred like the one
 * above. */
RwFrame *objClumpGetFrameFromNodeID(RpClump *clump, int id);

namespace nRenderWare {
/* Returns the first frame below frame, depth first and not counting frame itself, whose animation
 * node ID (RpHAnimFrameGetID) is id, or null when none has it. */
RwFrame *SearchFrameFromFrameID(RwFrame *frame, int id);
} // namespace nRenderWare

/* Installs on each atomic of clump a render callback that selects and applies entry
 * parameters->lightNum of the light table (CLIGHT), changes the material colours as parameters
 * gives them, draws the atomic with the render callback it replaced and then restores the colours.
 * With material effects it also scales the environment map coefficients by the new alpha, and when
 * uvAnimTime is not negative it also sets the time of the materials' UV animations. It makes each
 * geometry modulate the material colours and keeps the pointer parameters, so the parameters must
 * outlive the drawing (name inferred). */
void SetClumpMaterialParam(RpClump *clump, const MaterialParam *parameters);

/* Multiply the environment map coefficient of each environment map material by 0.45 and clamp the
 * result to 0..1: of the materials of every atomic of clump that has a geometry, or of the
 * materials of world. Both do nothing for a null pointer (names inferred). */
void ReduceClumpEnvMapCoefficients(RpClump *clump);
void ReduceWorldEnvMapCoefficients(RpWorld *world);

#endif
