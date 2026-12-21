#ifndef GAME_FN_80039920_H
#define GAME_FN_80039920_H

#include "Game/DebugDisp.h"
#include "Game/fn_8040_vector_types.h"

/* Draws the segment from its start to its end as an immediate-mode line in the given colour
 * (behaviour inferred from its body; the colour's first byte is the alpha, as for the debug
 * shapes). It reads both arguments without a null check. The const references are inferred:
 * DebugDispLine's Render, the only caller, passes its own reference parameters on.
 * Render states: it saves the cull mode, Z writes and fog, turns culling, Z writes and fog off
 * and restores those three at the end, also when the immediate-mode transform fails. It also sets
 * the source blend to SRCALPHA, the destination blend to ONE, vertex alpha on and the texture
 * raster to null (USA (GUPE8P) 0x800399C8 to 0x80039A24) and does not restore them, so those four
 * settings persist for the next draw. */
extern "C" void fn_80039920(const Sonicteam::System::Geometry::Line &segment,
                            const UnkDebugColor_802E0E84 &color);

#endif
