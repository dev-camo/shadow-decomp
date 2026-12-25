#ifndef GAME_FN_80038198_H
#define GAME_FN_80038198_H

#include "Game/MaterialParam.h"

struct RpClump;

extern "C" {
/* Installs on each atomic of clump a render callback that selects and applies entry
 * parameters->lightNum of the light table (CLIGHT), changes the material colours as parameters
 * gives them, draws the atomic with the render callback it replaced and then restores the colours.
 * With material effects it also scales the environment map coefficients by the new alpha, and when
 * uvAnimTime is not negative it also sets the time of the materials' UV animations. It makes each
 * geometry modulate the material colours (the geometries are not checked) and keeps the parameters
 * pointer, so the parameters must outlive the drawing (behaviour from its body). */
void fn_80038198(RpClump *clump, MaterialParam *parameters);
}

#endif
