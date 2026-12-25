#ifndef GAME_SHAREDCONSTANTS_H
#define GAME_SHAREDCONSTANTS_H

#include <dolphin/types.h>

/* Constants that are defined once and that game files read from memory: mostly pi, with which
 * static initialisers convert angles. Each is defined in a file of its own. The header name and
 * the constants' names are not original. */

/* pi */
extern const float lbl_805FAD38;

/* 30000.0f, the maximum of the hero and the dark gauge (HeroDarkGauges in StageStatus.h). Its
 * readers convert it to an integer. */
extern const float g_gaugeMax;

/* 7, the number of launcher entries that the constructor of HeavyDogCtrlUnit.cpp's RocketLauncher
 * allows (it matches the size of HeavyDogVarParam::field_0x144). */
extern const s32 lbl_805F7558;

#endif
