#ifndef GAME_FN_8031E960_H
#define GAME_FN_8031E960_H

namespace BKTank {

/* The four callbacks of the "Highway" stage's record (callbacks at 0x804C4CA4 in USA (GUPE8P); see
 * UnkObject_800B74B4.h). Each calls one function of Game/BKTank.cpp and returns true (names and
 * return type inferred, matching BASwitch::OnStage*). */
bool OnStageFinish();
bool OnStageStartOver();
bool OnStageResume();
bool OnStageInitialize();

} // namespace BKTank

#endif
