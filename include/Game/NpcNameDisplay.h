#ifndef GAME_NPCNAMEDISPLAY_H
#define GAME_NPCNAMEDISPLAY_H

/* NpcNameDisplay (class name from RTTI, defined in src/Game/NpcNameDisplay.cpp): the task that
 * shows the CSD project of one mission character (the "CsdFiles/Mchara_*" files and their
 * "MissionCharacters" scene). Other files reach it only through
 * the two functions below, which use the single instance in a file-scope pointer (USA .sbss
 * 0x805EFC04). The bool results are inferred from the 1 and 0 they return; FirstMeet, the only
 * caller reconstructed so far, ignores them. */
extern "C" {
/* When there is no instance, creates one under the parent task of task layer 3
 * (fn_801EB304(fn_8001C4F8(), 3)) for character and returns true; returns false otherwise. The
 * constructor stores the instance, so a failed allocation leaves none. character selects the
 * CSD project: 1 to 12 name a file; 0 and 13 to 19 hold no path, and nothing checks the range,
 * so character must be 1 to 12 (FirstMeet passes the word at 0x64 of its NPC). */
bool fn_80204240(int character);
/* When there is an instance, asks it to finish (it marks itself finished at its next update
 * once its project has loaded), forgets it and returns true; returns false otherwise. */
bool fn_80204214(void);
}

#endif
