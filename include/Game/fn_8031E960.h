#ifndef GAME_FN_8031E960_H
#define GAME_FN_8031E960_H

extern "C" {
/* The four callbacks of the "Highway" stage's record: fn_8031E9CC, fn_8031E9A8, fn_8031E984 and
 * fn_8031E960 in the order of its slots (USA (GUPE8P) 0x804C4CA4; see UnkObject_800B74B4.h). Each
 * calls one function of Game/BKTank.cpp and returns 1 (return type inferred). */
bool fn_8031E960(void);
bool fn_8031E984(void);
bool fn_8031E9A8(void);
bool fn_8031E9CC(void);
}

#endif
