#ifndef GAME_SBKLARVASTATEDATA_H
#define GAME_SBKLARVASTATEDATA_H

#include "Game/SetAdapterState.h"
#include "Game/UnkEnemySetData.h"

/* State type name from RTTI; member and parameter type names are placeholders. The constructor and
 * the destructor are inline: the constructor's copy (USA (GUPE8P) 0x80189AE0) stands right behind
 * its only caller. */
struct SBkLarvaStateData : public SetAdapterState {
    SBkLarvaStateData(int count) : field_0x4(count), field_0x8(count) {}
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
};
CHECK_SIZEOF(SBkLarvaStateData, 0xC);

/* The constructor stores UnkEnemySetData's defaults at 0x00-0x18 before the words that follow. It
 * is inline: BkLarvaGenerator's constructor and two functions of Unk801A2AF4 call the one copy
 * (0x8018A3D4, USA (GUPE8P)). */
struct UnkParameters_8018A3D4 : public UnkEnemySetData {
    UnkParameters_8018A3D4() : num(1), appearRange(0.0f), appearType(0), offsetY(0.0f) {}
    /* Member names from the BK_LARVA parameter table's entry names ("Num", "AppearRange",
     * "AppearType", "Offset_Y"). */
    /* 0x1C */ int num;
    /* 0x20 */ float appearRange;
    /* 0x24 */ int appearType; /* 0 NORMAL, 1 DROP (the label callback's names) */
    /* 0x28 */ float offsetY;
};
CHECK_SIZEOF(UnkParameters_8018A3D4, 0x2C);

#endif
