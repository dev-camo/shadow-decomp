#ifndef GAME_FN_80204874_H
#define GAME_FN_80204874_H

#include "rw/rwcore.h"

extern "C" {
/* Passes the colour to UnkManager_80044254::SetColor on the fade (behaviour from its body;
 * constness inferred). */
void fn_80204874(const RwRGBA *color);
/* Stores value in the fade's m_duration and 1.0f / value in its m_rate (behaviour from its
 * body). */
void fn_802051F8(float value);
}

#endif
