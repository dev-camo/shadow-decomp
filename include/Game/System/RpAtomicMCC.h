#ifndef GAME_SYSTEM_RPATOMICMCC_H
#define GAME_SYSTEM_RPATOMICMCC_H

#include "layout_check.h"
#include "rw/rpworld.h"
#include <cstdint>

struct RpDMorphAnimation;

/* The game's atomic plugin (ID 0x1FF), which keeps an MCCData with each atomic. An unstripped PS2
 * binary of Sonic Heroes has the same plugin: the names of the RpAtomicMCC functions, of the
 * plugin's callbacks and of OBJ_CUSTOMRENDER are from there, and the members are named after the
 * functions that set them. The types are inferred, and so are the names of the functions that work
 * on a whole clump and of the file. */

/* What an installed render callback of the game needs (0x8 bytes): the render callback that it
 * replaced, which it calls after its own work, and data of its own. data is only borrowed, so it
 * has to live as long as the callback reads it: SetClumpMaterialParam keeps the material parameters
 * there and objRpClumpForAllAtomicsToSetRenderCallbackToUseLight the number of a light (an integer
 * passed as the pointer). SetClumpRenderColor keeps its colour there as well, but RenderWithColor
 * reads the copy in MCCData. The original GadgetModelInfo installer leaves data unset. */
struct OBJ_CUSTOMRENDER {
    /* 0x0 */ void *data;
    /* 0x4 */ RpAtomicCallBackRender renderCallBack;
};
CHECK_SIZEOF(OBJ_CUSTOMRENDER, 0x8);

/* Three user words per atomic (name inferred). RenderPart in GadgetModelInfo.cpp
 * (USA (GUPE8P) 0x801641EC) reads the signed light index and the material state pointer.
 * The middle word holds a part info pointer. Keep pointers at their full width in memory. */
typedef std::intptr_t MCCUserData[3];
CHECK_SIZEOF(MCCUserData, 0xC);

/* The plugin data of an atomic (0x20 bytes on GameCube, name inferred from the callbacks). */
struct MCCData {
    /* 0x00 */ RwRGBA color; /* RenderWithColor gives it to every material of the geometry */
    /* 0x04 */ RpMaterial *material;
    /* 0x08 */ RwBool active;
    /* 0x0C */ MCCUserData usrData;
    /* 0x18 */ OBJ_CUSTOMRENDER customRender;
};
CHECK_SIZEOF(MCCData, 0x20);

/* The 0x20-byte stream record (name inferred) holds the colour, material address, active flag
 * and low 32 bits of each user word. The original writes two more words as they are on the stack.
 * The reader ignores them. */
struct MCCStreamData {
    /* 0x00 */ RwRGBA color;
    /* 0x04 */ RwUInt32 material; /* the address, which means nothing in another run */
    /* 0x08 */ RwInt32 active;
    /* 0x0C */ RwUInt32 usrData[3];
    /* 0x18 */ RwUInt32 reserved[2];
};
CHECK_SIZEOF(MCCStreamData, 0x20);

extern "C" {
/* Registers the plugin and its stream callbacks and keeps the offset of its data. Returns FALSE
 * when one of the two registrations fails. */
RwBool RpAtomicMCCPluginAttach(void);

/* The functions below set or return one member of the atomic's data. They return FALSE or NULL and
 * change nothing when the plugin is not registered. None of them checks atomic. */
RwRGBA *RpAtomicMCCGetColor(RpAtomic *atomic);
RwBool RpAtomicMCCSetColor(RpAtomic *atomic, const RwRGBA *color);
RwBool RpAtomicMCCSetMaterialPointer(RpAtomic *atomic, RpMaterial *material);
RwBool RpAtomicMCCSetActive(RpAtomic *atomic, RwBool active);

/* Copies whole pointer-sized words from data (type inferred). The size is in bytes and the
 * caller must limit the copy to three words. On GameCube, 13 to 15 bytes copy three words.
 * At 16 bytes the fourth word would overwrite customRender.data. */
RwBool RpAtomicMCCSetUsrData(RpAtomic *atomic, const void *data, RwInt32 size);
std::intptr_t *RpAtomicMCCGetUsrData(RpAtomic *atomic);

/* Copies *customRender. */
RwBool RpAtomicMCCSetCustomRenderCallBack(RpAtomic *atomic, OBJ_CUSTOMRENDER *customRender);
OBJ_CUSTOMRENDER *RpAtomicMCCGetCustomRenderCallBack(RpAtomic *atomic);
}

/* Draws clump with the colour *color from now on: keeps the colour in the data of each atomic and
 * installs a render callback that gives it to the materials. */
void SetClumpRenderColor(RpClump *clump, const RwRGBA *color);

/* Set the delta morph animation of each atomic of clump, and advance it by time. Both do nothing
 * for a null clump. */
void SetClumpDMorphAnimation(RpClump *clump, RpDMorphAnimation *animation);
void AddClumpDMorphTime(RpClump *clump, float time);

/* Sets every delta morph value of each atomic of clump to value, limited to 0 to 1. Does nothing
 * for a null clump. */
void SetClumpDMorphValue(RpClump *clump, float value);

#endif
