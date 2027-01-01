#ifndef GAME_ENEMY_GUNSOLDIERSTATEDATA_H
#define GAME_ENEMY_GUNSOLDIERSTATEDATA_H

#include "Game/Set/SetAdapterState.h"
#include "Game/Enemy/EnemySetData.h"

/* Namespace and class names from RTTI. The state enum and member names are inferred.
 * EnemyManager saves and restores a single byte on PS2 (SLUS-21261, 0x3BF73C and 0x3BF5FC)
 * and a word on GameCube. */
namespace GunSoldier {
class STemporaryData : public SetAdapterState {
  public:
    enum State {
        NORMAL,
        HINSHI, /* AppearType 5 in the GUN_SOLDIER table */
        RECOVERED
    };

    /* Defined in the class, like the destructor: the DOL keeps the GunSoldier file's copies, this
     * one directly behind its only caller (USA (GUPE8P) 0x80198580). */
    STemporaryData() : state(NORMAL), savedState(NORMAL) {}
    virtual ~STemporaryData() {}
    /* 0x04 */ State state;
    /* 0x08 */ State savedState;
};
CHECK_SIZEOF_GC(STemporaryData, 0xC);
} // namespace GunSoldier

/* The parameters common to BK_SOLDIER and GUN_SOLDIER. Member names follow their tables.
 * The type name and the base EnemySetData are inferred from the two records:
 * the constructor (0x8018ED00, USA (GUPE8P)) is small enough for automatic inlining, but the
 * constructor of BK_SOLDIER's record calls it (0x8018ECDC), so it contains a call that could be
 * expanded as well. The records of the flyers and of the larva begin with the same seven entries,
 * and their constructors stay calls, too (0x801907A8 at 0x80190784, 0x8018A3D4 at 0x80189F84). The
 * WaitSec entries of positions 1 and 2 start at 0 here and at 1 in the tables. */
struct SoldierSetData : public EnemySetData {
    SoldierSetData()
        : haveShield(0), weaponType(0), appearType(0), pos0WaitType(0), pos0WaitSec(1.0f),
          pos0MoveSpeedRatio(1.0f), pos1X(0.0f), pos1Z(0.0f), pos1WaitType(0), pos1WaitSec(0.0f),
          pos1MoveSpeedRatio(1.0f), pos2X(0.0f), pos2Z(0.0f), pos2WaitType(0), pos2WaitSec(0.0f),
          pos2MoveSpeedRatio(1.0f) {}

    /* 0x1C */ int haveShield;
    /* 0x20 */ int weaponType;
    // The placement tables use signed words. Each soldier has its own AppearType
    // and WaitType labels, including different meanings for wait type 0.
    /* 0x24 */ int appearType;
    /* 0x28 */ int pos0WaitType;
    /* 0x2C */ float pos0WaitSec;
    /* 0x30 */ float pos0MoveSpeedRatio;
    /* 0x34 */ float pos1X;
    /* 0x38 */ float pos1Z;
    /* 0x3C */ int pos1WaitType;
    /* The tables' label callbacks call it RandomMoveRange for the appear type RANDOM_MOVE (3) and
     * Pos1_Y where position 1 is an offset from the placement (OFFSETPOS, 4, and BK_SOLDIER's
     * WARP, 5). */
    /* 0x40 */ float pos1WaitSec;
    /* 0x44 */ float pos1MoveSpeedRatio;
    /* 0x48 */ float pos2X;
    /* 0x4C */ float pos2Z;
    /* 0x50 */ int pos2WaitType;
    /* 0x54 */ float pos2WaitSec;
    /* 0x58 */ float pos2MoveSpeedRatio;
};
CHECK_SIZEOF(SoldierSetData, 0x5C);

#endif
