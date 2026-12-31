#ifndef GAME_GAMEINFO_NPCNAMEDISPLAY_H
#define GAME_GAMEINFO_NPCNAMEDISPLAY_H

/* NpcNameDisplay (class name from RTTI, defined in NpcNameDisplay.cpp): the task that
 * shows the CSD project of one mission character (the "CsdFiles/Mchara_*" files and their
 * "MissionCharacters" scene). Other files reach it only through the two functions below (names
 * inferred; both confirmed free functions in the North American Xbox release at 0x2874C0 and
 * 0x287080), which use the single instance in a file-scope pointer (USA .sbss 0x805EFC04). The
 * bool results are inferred from the 1 and 0 they return; FirstMeet, their only caller, ignores
 * them. */

/* When there is an instance, returns false and creates nothing. Otherwise allocates and constructs
 * one under the Scene root for character and returns true after the allocation attempt, also when
 * the allocation fails (the constructor stores the instance, so a failed allocation leaves none).
 * When it creates the display, character selects the CSD project from a 20-entry table without a
 * range check: only 1 to 12 name a file (0 and 13 to 19 hold a null path), so character must then
 * be 1 to 12. FirstMeet passes its NPC's character. */
bool OpenNpcNameDisplay(int character);
/* When there is an instance, asks it to finish (it marks itself finished at its next update
 * once its project has loaded), forgets it and returns true; returns false otherwise. */
bool CloseNpcNameDisplay();

#endif
