#ifndef GAME_SYSTEM_WORLDINDEX_H
#define GAME_SYSTEM_WORLDINDEX_H

/* The entries of the land manager's world table (LandManager::s_worldTable), named after their tags
 * ("_N_", "_D_", ...). That the original had an enumeration for them, and its name, are inferred:
 * the PS2 release (SLUS-21261) keeps these values in single bytes, as it does with enumerations.
 * Examples are the argument of LandManager::GetWorld (0x2FCCD0), the table of GetWorldIndex
 * (0x789718) and the models of a car (0x402378). EnemyModelPart::SetAlpha compares two of its
 * members in the original's registers only when they have an enumeration type (USA (GUPE8P)
 * 0x801A4090). */
enum WorldIndex {
    WORLD_N,
    WORLD_D,
    WORLD_OS,
    WORLD_OSL,
    WORLD_O,
    WORLD_OW,
    WORLD_OL,
    WORLD_P,
    WORLD_AF,
    WORLD_A,
    WORLD_AL,
    WORLD_K,
    WORLD_M,
    WORLD_G,
    WORLD_GL,
    WORLD_COUNT
};

#endif
