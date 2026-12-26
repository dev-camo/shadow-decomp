#ifndef GAME_FN_8000A950_NEAR_ZERO_H
#define GAME_FN_8000A950_NEAR_ZERO_H

#include <cmath>

/* Header inline helpers: tests whether a float is close to 0 (names unknown; behaviour from their
 * bodies). The DOL keeps one copy of each: fn_8000A950 follows
 * UnkCameraModePoints_8000AA70::GetAxes, with the library's std::fabs(float) and fabsf behind it,
 * and fn_8000B044 follows fn_8000AF74, each test with its own 0.0001 literal. The game C++ flags
 * (-inline level=1) do not inline a function whose body calls another inline function, so callers
 * branch to the kept copies (bl), and each unit that uses one also compiles a weak copy, which the
 * link discards. In PoleHolder, the 0.0001 literal of that copy puts the unit's .sdata2 literals in
 * the original order (measured); other callers differ (fn_8040F364.cpp places its copy's literal in
 * .rodata). */

/* True when |value| < 0.0001: the value is close enough to 0 to count as 0 (behaviour inferred). */
extern "C" inline bool fn_8000A950(float value) {
    return std::fabs(value) < 0.0001f;
}

/* The same test as fn_8000A950 (behaviour inferred). The DOL has two separate copies and the game
 * calls both (ChaoHolder calls each), so they are two functions. */
extern "C" inline bool fn_8000B044(float value) {
    return std::fabs(value) < 0.0001f;
}

/* True when a and b differ by less than 0.0001, so that they count as equal (behaviour inferred).
 * Its body calls fn_8000A950, so it is not inlined either: callers branch to the copy the link
 * kept, CameraModeGeneral's (USA (GUPE8P) 0x801C455C), which follows fn_801C4344, its first
 * caller there, as a deferred weak copy does. */
extern "C" inline bool fn_801C455C(float a, float b) {
    return fn_8000A950(a - b);
}

#endif
