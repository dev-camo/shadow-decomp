#ifndef GAME_FN_80037A80_H
#define GAME_FN_80037A80_H

struct RpClump;

/* Clears the lighting flag (0x20, rpGEOMETRYLIGHT) of the geometry of each atomic of clump
 * (behaviour inferred from its atomic callback at 0x80038B44). */
extern "C" void fn_80038B18(RpClump *clump);

/* Installs on each atomic of clump a render callback (USA (GUPE8P) 0x80038AB8) that selects and
 * applies entry value of the light table (CLIGHT::SetCurrentNum and SetLightCurrent) before it
 * calls the render callback it replaced (behaviour from its body). */
extern "C" void fn_800389F8(RpClump *clump, int value);

#endif
