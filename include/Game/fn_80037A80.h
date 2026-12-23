#ifndef GAME_FN_80037A80_H
#define GAME_FN_80037A80_H

struct RpClump;
struct RwRGBA;

/* Calls fn_80037B54 for each atomic of clump with resource as its data; does nothing
 * when clump is null (behaviour inferred). */
extern "C" void fn_80037A80(RpClump *clump, void *resource);

/* Calls fn_80037B20 for each atomic of clump with the address of dt as its data; does nothing when
 * clump is null (behaviour from its body; DeltaMorphAnimManagerTask passes the frame time to every
 * registered clump through fn_801DE1F0). */
extern "C" void fn_80037A48(RpClump *clump, float dt);

/* Calls fn_80037BB0 for each atomic of clump with color as its data (behaviour inferred;
 * ElecFanDraw passes the colour it fades the clump with). */
extern "C" void fn_80037B84(RpClump *clump, const RwRGBA *color);

/* Sets every delta morph target weight of each atomic of clump to value, clamped to 0..1; does
 * nothing when clump is null (behaviour inferred: it passes the clamped value to fn_80037AB4,
 * which stores it in each weight that RpDMorphAtomicGetDMorphValues returns for the atomic). The
 * MORPHDOOR gadget passes its morph time fraction. */
extern "C" void fn_800379E8(RpClump *clump, float value);

/* Clears the lighting flag (0x20, rpGEOMETRYLIGHT) of the geometry of each atomic of clump
 * (behaviour inferred from its atomic callback at 0x80038B44). */
extern "C" void fn_80038B18(RpClump *clump);

/* Installs on each atomic of clump a render callback (USA (GUPE8P) 0x80038AB8) that selects and
 * applies the render manager entry value (UnkRenderManager_800289B0::SelectEntry and
 * ApplySelectedEntry) before it calls the render callback it replaced (behaviour from its body). */
extern "C" void fn_800389F8(RpClump *clump, int value);

/* Registers the game's 0x20-byte plugin (ID 0x1FF) with RpAtomicRegisterPlugin and its stream
 * callbacks with RpAtomicRegisterPluginStream, keeping the plugin's offset for the accessors of
 * Game/fn_800379DC.cpp. Returns 1 when the stream registration returns that offset and 0 otherwise,
 * also when the first registration fails (behaviour from its body; the result is a RenderWare
 * boolean, declared int here so that this header needs no RenderWare header). Game/fn_80048E90.cpp
 * calls it with the plugin attach functions. */
extern "C" int fn_80037E0C(void);

#endif
