#ifndef GAME_MATH_METERSTOUNITS_H
#define GAME_MATH_METERSTOUNITS_H

/* Converts metres to the game's units: ten units are one metre (name inferred). The gadgets apply
 * it to the parameters that the game's parameter tables label in metres ("m", "m/s", "m/sec^2" and
 * so on). The original expands nearly every call; the one copy, at USA (GUPE8P) 0x8005AE20, serves
 * the rest. The PS2 release (SLUS-21261) still calls its copy, at 0x313A50, inside other inline
 * functions and in their arguments (those of a Vector3 constructor, for example), which shows the
 * metres that the constants at those places stand for. A constant at file scope that is initialised
 * with this function gets its value in the file's static initialiser. */
inline float MetersToUnits(float meters) {
    return 10.0f * meters;
}

#endif
