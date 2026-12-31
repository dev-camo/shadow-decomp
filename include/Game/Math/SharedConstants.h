#ifndef GAME_MATH_SHAREDCONSTANTS_H
#define GAME_MATH_SHAREDCONSTANTS_H

#include <dolphin/types.h>

/* Constants that are defined once and that game files read from memory: mostly pi, with which
 * static initialisers convert angles. Each is defined in a file of its own. The header name and
 * the constants' names are not original. */

/* pi (name inferred). */
extern const float g_pi;

/* 30000.0f, the maximum of the hero and the dark gauge (HeroDarkGauges.h). Its readers convert it
 * to an integer. */
extern const float g_gaugeMax;

/* 7, the maximum number of launcher entries that the constructor of HeavyDogCtrlUnit.cpp's
 * RocketLauncher allows (name inferred; it matches the size of HeavyDogVarParam::m_launchers). */
extern const s32 g_heavyDogMaxLaunchers;

#endif
