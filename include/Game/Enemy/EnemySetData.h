#ifndef GAME_ENEMY_ENEMYSETDATA_H
#define GAME_ENEMY_ENEMYSETDATA_H

#include "layout_check.h"

/* All 15 enemy placement tables start with these six floats in this order.
 * Member names follow the table labels. Both record names are inferred. */
struct EnemySetDataCommon {
    /* 0x00 */ float moveRange;
    /* 0x04 */ float searchRange;
    /* 0x08 */ float searchAngle;
    /* 0x0C */ float searchWidth;
    /* 0x10 */ float searchHeight;
    /* 0x14 */ float searchHeightOffset;
};
CHECK_SIZEOF(EnemySetDataCommon, 0x18);

/* The seventh entry is MoveSpeedRatio except in BK_CHAOS, which has MaxLife. */
struct EnemySetData : public EnemySetDataCommon {
    /* EnemySetDataCommon has no constructor. Nine other records derive from it directly
     * and store the same seven values, including BkChaosSetData, which sets maxLife to 1
     * even though its table lists 20. The compiler expands those constructors and this one.
     * Constructors of the three derived records call this one and stay out of line
     * (USA 0x80189F84, 0x8018ECDC and 0x80190784). */
    EnemySetData() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
};
CHECK_SIZEOF(EnemySetData, 0x1C);

#endif
