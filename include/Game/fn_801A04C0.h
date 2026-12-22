#ifndef GAME_FN_801A04C0_H
#define GAME_FN_801A04C0_H

#include "Game/UnkEnemyKind.h"

/* The names of each kind's data file and of the model, skeleton and motion in it; defined in
 * fn_801A04C0.cpp. */
extern const char *const lbl_804CBF2C[15][4];

/* Matching workaround: an inferred inline function (name inferred) that returns one of a kind's
 * file names. Its four callers, in EnemyParamCommon's file, call Enemy::GetKind out of line, which
 * this compiler does when the call is an argument of an inline function and not when it subscripts
 * the table directly. No copy of the function itself is known. Revisit if one is found. */
inline const char *GetEnemyFileName(UnkEnemyKind kind, int index) {
    return lbl_804CBF2C[kind][index];
}

extern "C" int fn_801A04C0(UnkEnemyKind kind);

#endif
