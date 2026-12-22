#ifndef GAME_UNKMISSIONTYPE_H
#define GAME_UNKMISSIONTYPE_H

/* The kind of a mission: which of the three missions of a stage it is, and the index of its slot
 * in the mission manager, of its thresholds and goal position in TGameDefaultParam and of its
 * result in the save data (type and enumerator names inferred). The names follow the choices
 * "0:DK 1:NM 2:HR" of the MISSIONCLEAR_COLLISION gadget, the scenes "Dark" and "Hero" that
 * Mission::Mission's fn_8016AF4C plays for 0 and 2, and the keys RANK_D, RANK_N and RANK_H. The
 * original has an enum here: folderTargetWindow's fn_800BC0C0 and ResultTask::ShowRank keep the
 * value in a variable that GC/2.7 leaves alone only for an enum. */
enum UnkMissionType { MISSION_DARK, MISSION_NORMAL, MISSION_HERO };

#endif
