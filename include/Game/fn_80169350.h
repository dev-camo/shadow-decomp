#ifndef GAME_FN_80169350_H
#define GAME_FN_80169350_H

struct RpClump;

/* The entries of the land manager's world table (LandManager::s_worldTable), named after
 * their tags ("_N_", "_D_", ...). That the original had an enumeration for them, and its name, are
 * inferred: the PS2 release (SLUS-21261) keeps such values in single bytes, as it does with
 * enumerations (fn_80169350's table at 0x789718 and two fields of Unk801A35ACItem, for example),
 * and Unk801A35ACItem::fn_801A3FB0 compares those two fields in the original's registers only
 * when they have an enumeration type (USA (GUPE8P) 0x801A4090). */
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

extern "C" {
WorldIndex fn_80169350(int index);
int fn_80169364(RpClump *clump);
}

#endif
