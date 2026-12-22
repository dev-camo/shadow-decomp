#ifndef GAME_NPCNAMEDISPLAY_H
#define GAME_NPCNAMEDISPLAY_H

/* NpcNameDisplay (class name from RTTI, defined in src/Game/NpcNameDisplay.cpp): the task that
 * shows the CSD project of one mission character (the "CsdFiles/Mchara_*" files and their
 * "MissionCharacters" scene). Other files reach it only through the two functions below, which
 * use the single instance in a file-scope pointer (USA .sbss 0x805EFC04). The bool results are
 * inferred from the 1 and 0 they return; FirstMeet, the only caller reconstructed so far,
 * ignores them. */
extern "C" {
/* When there is an instance, returns false and creates nothing. Otherwise allocates and constructs
 * one under the parent task of task layer 3 (UnkTaskManager_8001C4F8::Instance()->GetLayer(3)) for
 * character and returns true after the allocation attempt, also when the allocation fails (the
 * constructor stores the instance, so a failed allocation leaves none). When it creates the
 * display, character selects the CSD project from a 20-entry table without a range check: only 1 to
 * 12 name a file (0 and 13 to 19 hold a null path), so character must then be 1 to 12. FirstMeet
 * passes its NPC's character id (the word at 0x64). */
bool fn_80204240(int character);
/* When there is an instance, asks it to finish (it marks itself finished at its next update
 * once its project has loaded), forgets it and returns true; returns false otherwise. */
bool fn_80204214(void);
}

#endif
