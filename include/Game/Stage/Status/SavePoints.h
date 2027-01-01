#ifndef GAME_STAGE_STATUS_SAVEPOINTS_H
#define GAME_STAGE_STATUS_SAVEPOINTS_H

#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The save points of the stage and the clock at the last one ("save point" is the game's word: RTTI
 * names SavePoint and SavePointSelect; the other names are inferred, see StageStatus.h). The number
 * of a save point is its SAVEPOINT object's "priority" parameter. Number 0 is the start of the
 * stage. */
class SavePoints {
  public:
    struct Point {
        /* 0x00 */ Vector3 position;
        /* 0x0C */ Angle3 rotation;
        /* 0x18 */ bool saved; /* SavePointSelect reads it for player 0 */
    };

    /* Matching workaround: this record is inferred, and no copy of its constructor is known.
     * StageStatus's constructor calls the one of SavePoints (USA (GUPE8P) 0x80178D9C), which only
     * constructs the points. The compiler calls such a small function only when that one contains a
     * call that it could expand as well, here the constructor of this record. With the points in
     * SavePoints itself StageStatus's constructor expands the other one and has 21 instead of 15
     * instructions, whether the constructor of SavePoints is implicit, empty in the class or
     * written out for Point. Whether the record is a member, as here, or a base class cannot be
     * told. Revisit when a release names it or has a copy. */
    struct Table {
        /* The first index is the player. */
        /* 0x0 */ Point points[2][32];
    };

    /* player has to be 0 or 1 and index below 32; neither is checked. */
    const Vector3 &GetPosition(int index, int player) const;
    /* Where a player starts: at the save point with the highest number that was saved. */
    const Angle3 &GetCurrentRotation(int player) const;
    const Vector3 &GetCurrentPosition(int player) const;
    int CountSaved() const;
    /* Saves the clock and the place for both players, the second 0.1 units farther along x. Returns
     * false for an index of 32 or more. A negative index is not checked.
     * Matching workaround: the reference to rotation is not const. With a const one the compiler
     * loads the three angles in front of the loop. Revisit if a const form keeps them inside. */
    bool Save(const Vector3 &position, Angle3 &rotation, int index);
    /* Goes back to the start positions of the stage, which has to be in the table of the stages. */
    void Reset();

    /* 0x000 */ int m_currentIndex;
    /* The clock that StageStatus::Continue puts back. */
    /* 0x004 */ u32 m_savedFrame;
    /* 0x008 */ float m_savedTime;
    /* 0x00C */ Table m_table;
};
CHECK_SIZEOF_GC(SavePoints::Point, 0x1C);
CHECK_SIZEOF_GC(SavePoints, 0x70C);

#endif
