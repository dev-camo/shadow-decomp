#ifndef GAME_WAITACTPARAMLABEL_H
#define GAME_WAITACTPARAMLABEL_H

#include "Game/UnkParamCursor_800CBC20.h"
#include <cstdio>

/* Shared label helper of the walking enemies' wait action parameters. The DOL keeps one copy of the
 * function, its labels and its buffer in each file that uses it (EggPawn 0x8017D810, GunRobot
 * 0x801966C8, USA), so they are file-local definitions in a shared header (header name and helper
 * name inferred). */

/* The labels of the WaitActMoveType entry's values. */
static const char *s_waitActMoveTypeLabels[4] = {
    "WaitActMoveType : STAND",
    "WaitActMoveType : LINEAR",
    "WaitActMoveType : TRIANGLE",
    "WaitActMoveType : RANDOM",
};
/* The label GetWaitActParamLabel builds from an action type label. */
static char s_waitActLabel[0x80];

/* Label callback helper for the wait action entries, WaitActMoveType (13) to Pos2_MoveSpeedRatio
 * (26). WaitActMoveType's own label records its value; the other entries get labels for that
 * move type: RANDOM renames the position 0 entries and position 1's action time (Rand_...,
 * RandomMoveRange), LINEAR and TRIANGLE keep the names of the entries they use (position 2's only
 * for TRIANGLE), STAND names position 0's action time and type Stnd_..., and the entries a move
 * type does not use get an empty label. The action type entries' labels are built from
 * actionTypeLabels and the entry's value. */
static const char *GetWaitActParamLabel(UnkParamCursor_800CBC20 *cursor,
                                        const char *const *actionTypeLabels) {
    static int s_waitActMoveType = 0;
    switch (cursor->m_index) {
    case 13:
        s_waitActMoveType = cursor->m_value;
        return s_waitActMoveTypeLabels[cursor->m_value];
    case 14:
        if (s_waitActMoveType == 3) {
            return "Rand_ActionTime";
        }
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        return "Stnd_ActionTime";
    case 15:
        if (s_waitActMoveType == 3) {
            sprintf(s_waitActLabel, "Rand_%s", actionTypeLabels[cursor->m_value]);
        } else if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            sprintf(s_waitActLabel, "Pos0_%s", actionTypeLabels[cursor->m_value]);
        } else {
            sprintf(s_waitActLabel, "Stnd_%s", actionTypeLabels[cursor->m_value]);
        }
        return s_waitActLabel;
    case 16:
        if (s_waitActMoveType == 3) {
            return "Rand_MoveSpeedRatio";
        }
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return "Pos0_MoveSpeedRatio";
        }
        break;
    case 17:
    case 18:
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 19:
        if (s_waitActMoveType == 3) {
            return "RandomMoveRange";
        }
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 20:
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            sprintf(s_waitActLabel, "Pos1_%s", actionTypeLabels[cursor->m_value]);
            return s_waitActLabel;
        }
        break;
    case 21:
        if (s_waitActMoveType == 1 || s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 22:
    case 23:
    case 24:
    case 26:
        if (s_waitActMoveType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 25:
        if (s_waitActMoveType == 2) {
            sprintf(s_waitActLabel, "Pos2_%s", actionTypeLabels[cursor->m_value]);
            return s_waitActLabel;
        }
        break;
    }
    return "";
}

#endif
