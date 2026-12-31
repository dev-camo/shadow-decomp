#ifndef GAME_MATH_MINMAX_H
#define GAME_MATH_MINMAX_H

/* Comparison helpers that many files share. The names are inferred, the bodies and their being
 * templates are not: the linker keeps one copy for each type, the first in link order, and each of
 * these stands behind the ordinary functions of its file. USA (GUPE8P): float at 0x80070460
 * (NpcControlSonicType), int at 0x80088094 (PlayerBehaviorJump), unsigned at 0x80140260
 * (ThreatObjHolder), s32 at 0x8016F21C (HeroDarkGauges). The integer types follow the callers'
 * declarations and are inferred: the image shows that the two signed copies differ in type, not
 * which one is int. The PS2 release (SLUS-21261) uses one Max for both callers (0x38FF90), so the
 * two are the same type there, as int and s32 would be. A file's copies come out in the order
 * Clamp, Max, Min, for which GC/2.7 needs Min to be declared before Max.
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

/* The smaller of two floats that are passed and returned by value: a when it is less than b, else b
 * (name inferred). The executable has a copy behind its first caller in BkWingSmallAI (USA (GUPE8P)
 * 0x80181F18); CameraModeGeneral has it expanded. */
inline float MinFloat(float a, float b) {
    return a < b ? a : b;
}

#endif
