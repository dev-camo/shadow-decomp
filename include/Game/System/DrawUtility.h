#ifndef GAME_SYSTEM_DRAWUTILITY_H
#define GAME_SYSTEM_DRAWUTILITY_H

#include "Game/Math/ColorARGB.h"
#include "Game/Math/Geometry.h"
#include "rw/rwcore.h"

/* Draws the rectangle in the given colour at the device's near screen depth, as a triangle strip of
 * four vertices. When raster is not null it is the texture, and the vertices get texture
 * coordinates from 0 to 1. The function's name comes from an unstripped PS2 binary of Sonic Heroes,
 * where TCameraMisc::Display2DSquare(RwRect *, RwRGBA *) does the same without a raster (constness
 * inferred).
 *
 * It asks for vertex alpha to be enabled for the call and then restores the value it queried, but
 * the game's device handles neither the query nor the setting of that state. */
void Display2DSquare(const RwRect *rect, const RwRGBA *color, RwRaster *raster);

/* Draws the segment from its start to its end as a line in the given colour (name inferred). The
 * references are inferred too: DebugDispLine's Render, the only caller, passes its own reference
 * parameters on.
 *
 * It saves the cull mode, Z writes and fog, turns culling, Z writes and fog off and restores those
 * three at the end, also when the immediate-mode transform fails. It also sets the source blend to
 * SRCALPHA, the destination blend to ONE and the texture raster to null (USA (GUPE8P) 0x800399C8 to
 * 0x80039A24) and does not restore them, so those three settings persist for the next draw. The
 * vertex alpha that it asks for in between has no effect, as in Display2DSquare. */
void DrawLine(const Sonicteam::System::Geometry::Line &segment, const ColorARGB &color);

#endif
