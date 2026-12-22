#ifndef GAME_MIN_MAX_H
#define GAME_MIN_MAX_H

/* Comparison helpers that many files share. The names are inferred, the bodies and their being
 * templates are not: the linker keeps one copy for each type, the first in link order, and each of
 * these stands behind the ordinary functions of its file. USA (GUPE8P): float at 0x80070460
 * (NpcControlSonicType), int at 0x80088094 (PlayerBehaviorJump), unsigned at 0x80140260
 * (ThreatObjHolder), s32 at 0x8016F21C (fn_8016EEC0). A file's copies come out in the order Clamp,
 * Max, Min, for which GC/2.7 needs Min to be declared before Max.
 *
 * The parameters are references: a literal that a caller passes is an object of its own in .sdata.
 * Each function returns a reference to one of its arguments. For equal values, and for floats that
 * do not compare because one is NaN, Min returns b and Max returns a. Clamp therefore turns a NaN
 * value into high, and returns high as well when low is above it. */
template <typename T> const T &Min(const T &a, const T &b) {
    return a < b ? a : b;
}

template <typename T> const T &Max(const T &a, const T &b) {
    return a < b ? b : a;
}

template <typename T> const T &Clamp(const T &value, const T &low, const T &high) {
    return Min(Max(value, low), high);
}

#endif
