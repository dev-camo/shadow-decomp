#ifndef GAME_SBKLARVASTATEDATA_H
#define GAME_SBKLARVASTATEDATA_H

#include "Game/SetAdapterState.h"
#include "Game/UnkEnemySetData.h"

/* State type name from RTTI; member and parameter type names are placeholders. */
struct SBkLarvaStateData : public SetAdapterState {
    SBkLarvaStateData(int arg0);
    virtual ~SBkLarvaStateData();
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
};
CHECK_SIZEOF(SBkLarvaStateData, 0xC);

/* The constructor at 0x8018A3D4 stores UnkEnemySetData's defaults at 0x00-0x18 before the words
 * that follow. */
struct UnkParameters_8018A3D4 : public UnkEnemySetData {
    UnkParameters_8018A3D4();
    /* Member names from the BK_LARVA parameter table's entry names ("Num", "AppearRange",
     * "AppearType", "Offset_Y"). */
    /* 0x1C */ int num;
    /* 0x20 */ float appearRange;
    /* 0x24 */ int appearType; /* 0 NORMAL, 1 DROP (the label callback's names) */
    /* 0x28 */ float offsetY;
};
CHECK_SIZEOF(UnkParameters_8018A3D4, 0x2C);

#endif
