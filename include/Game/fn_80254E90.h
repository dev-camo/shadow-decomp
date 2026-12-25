#ifndef GAME_FN_80254E90_H
#define GAME_FN_80254E90_H

namespace EscapePlane {

/* The four callbacks of the "Sky" stage's record (callbacks at 0x804C4FC4 in USA (GUPE8P); see
 * UnkObject_800B74B4.h). Each calls one function of Game/EscapePlane.cpp and returns true (names
 * and return type inferred, matching BASwitch::OnStage*). */
bool OnStageFinish();
bool OnStageStartOver();
bool OnStageResume();
bool OnStageInitialize();

} // namespace EscapePlane

#endif
