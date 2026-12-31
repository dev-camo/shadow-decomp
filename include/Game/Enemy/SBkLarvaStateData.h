#ifndef GAME_ENEMY_SBKLARVASTATEDATA_H
#define GAME_ENEMY_SBKLARVASTATEDATA_H

#include "Game/Set/SetAdapterState.h"
#include "Game/Enemy/EnemySetData.h"

/* State type name from RTTI; member and parameter type names are inferred. The constructor and
 * the destructor are inline: the constructor's copy (USA (GUPE8P) 0x80189AE0) stands right behind
 * its only caller. */
class SBkLarvaStateData : public SetAdapterState {
  public:
    SBkLarvaStateData(int count) : larvaCount(count), savedLarvaCount(count) {}
    /* 0x04 */ int larvaCount;
    /* 0x08 */ int savedLarvaCount;
};
CHECK_SIZEOF(SBkLarvaStateData, 0xC);

/* The constructor stores EnemySetData's defaults at 0x00-0x18 before the words that follow. It
 * is inline: BkLarvaGenerator's constructor and two functions of EnemyManager call the one copy
 * (0x8018A3D4, USA (GUPE8P)). */
struct BkLarvaSetData : public EnemySetData {
    // Inferred from the AppearType labels in BK_LARVA.
    enum AppearType { APPEAR_NORMAL = 0, APPEAR_DROP = 1 };

    BkLarvaSetData() : num(1), appearRange(0.0f), appearType(APPEAR_NORMAL), offsetY(0.0f) {}
    /* Member names from the BK_LARVA parameter table's entry names ("Num", "AppearRange",
     * "AppearType", "Offset_Y"). */
    /* 0x1C */ int num;
    /* 0x20 */ float appearRange;
    /* 0x24 */ int appearType; /* 0 NORMAL, 1 DROP (the label callback's names) */
    /* 0x28 */ float offsetY;
};
CHECK_SIZEOF(BkLarvaSetData, 0x2C);

#endif
