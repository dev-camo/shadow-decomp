#ifndef GAME_UNKACTOR_800740E4_H
#define GAME_UNKACTOR_800740E4_H

#include "Game/Mission.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>

class MissionManager;

/* The function that gadgets use to reach the missions (Mission::Mission, Game/Mission.h). */

extern "C" {
/* A function of the mission manager (Game/MissionManager.h) whose name and meaning are unknown
 * (behaviour inferred from the code around the calls). */
boost::weak_ptr<Mission::Mission> fn_800740E4(MissionManager *manager, int id);
/* Returns its argument. */
int fn_801FAAC4(int arg0);
}

#endif
