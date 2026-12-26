#ifndef GAME_WAITACTPARAM_H
#define GAME_WAITACTPARAM_H

#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/WaitActTypes.h"
#include "layout_check.h"
#include <cstdio>

/* Points 1 and 2 have XZ offsets from the enemy's start position. Name inferred. */
struct WaitActPoint {
    /* 0x00 */ float x;
    /* 0x04 */ float z;
    /* 0x08 */ float actionTime;
    /* 0x0C */ int actionType;
    /* 0x10 */ float moveSpeedRatio;
};
CHECK_SIZEOF(WaitActPoint, 0x14);

/* The wait action helpers that EggPawn and GunRobot share, for their set data type SetData (class,
 * member and header names inferred). Inferred to be a class template from the original of both
 * files: it has a copy of the four functions in each file and emits them behind EnemyTemplate's
 * fn_8017D788 (EggPawn 0x8017D798-0x8017DABC, GunRobot 0x80196650-0x80196974, USA (GUPE8P)), with
 * GetLabel's label table behind the vtables. GC/2.7 does that for templates; ordinary and inline
 * functions come out earlier. It emits class template members in reverse definition order, so this
 * header has to come before EnemyTemplate.h. Function templates give the same order, but GetLabel
 * would then have a template parameter that nothing in it uses. */
template <class SetData> class WaitActParam {
  public:
    static float GetActionTime(const SetData &setData, WaitActPointIndex index);
    static int GetActionType(const SetData &setData, WaitActPointIndex index);
    static float GetMoveSpeedRatio(const SetData &setData, WaitActPointIndex index);
    static const char *GetLabel(UnkParamCursor_800CBC20 *cursor,
                                const char *const *actionTypeLabels);
};

/* Label callback helper for the wait action entries, WaitActMoveType (13) to Pos2_MoveSpeedRatio
 * (26). WaitActMoveType's own label records its value; the other entries get labels for that
 * move type: RANDOM renames the position 0 entries and position 1's action time (Rand_...,
 * RandomMoveRange), LINEAR and TRIANGLE keep the names of the entries they use (position 2's only
 * for TRIANGLE), STAND names position 0's action time and type Stnd_..., and the entries a move
 * type does not use get an empty label. The action type entries' labels are built from
 * actionTypeLabels and the entry's value. */
template <class SetData>
const char *WaitActParam<SetData>::GetLabel(UnkParamCursor_800CBC20 *cursor,
                                            const char *const *actionTypeLabels) {
    static const char *s_waitActMoveTypeLabels[4] = {
        "WaitActMoveType : STAND",
        "WaitActMoveType : LINEAR",
        "WaitActMoveType : TRIANGLE",
        "WaitActMoveType : RANDOM",
    };
    static char s_waitActLabel[0x80];
    static int s_waitActMoveType = WAIT_ACT_MOVE_STAND;
    switch (cursor->m_index) {
    case 13:
        s_waitActMoveType = cursor->m_value;
        return s_waitActMoveTypeLabels[cursor->m_value];
    case 14:
        if (s_waitActMoveType == WAIT_ACT_MOVE_RANDOM) {
            return "Rand_ActionTime";
        }
        if (s_waitActMoveType == WAIT_ACT_MOVE_LINEAR ||
            s_waitActMoveType == WAIT_ACT_MOVE_TRIANGLE) {
            return cursor->m_params[cursor->m_index].name;
        }
        return "Stnd_ActionTime";
    case 15:
        if (s_waitActMoveType == WAIT_ACT_MOVE_RANDOM) {
            sprintf(s_waitActLabel, "Rand_%s", actionTypeLabels[cursor->m_value]);
        } else if (s_waitActMoveType == WAIT_ACT_MOVE_LINEAR ||
                   s_waitActMoveType == WAIT_ACT_MOVE_TRIANGLE) {
            sprintf(s_waitActLabel, "Pos0_%s", actionTypeLabels[cursor->m_value]);
        } else {
            sprintf(s_waitActLabel, "Stnd_%s", actionTypeLabels[cursor->m_value]);
        }
        return s_waitActLabel;
    case 16:
        if (s_waitActMoveType == WAIT_ACT_MOVE_RANDOM) {
            return "Rand_MoveSpeedRatio";
        }
        if (s_waitActMoveType == WAIT_ACT_MOVE_LINEAR ||
            s_waitActMoveType == WAIT_ACT_MOVE_TRIANGLE) {
            return "Pos0_MoveSpeedRatio";
        }
        break;
    case 17:
    case 18:
        if (s_waitActMoveType == WAIT_ACT_MOVE_LINEAR ||
            s_waitActMoveType == WAIT_ACT_MOVE_TRIANGLE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 19:
        if (s_waitActMoveType == WAIT_ACT_MOVE_RANDOM) {
            return "RandomMoveRange";
        }
        if (s_waitActMoveType == WAIT_ACT_MOVE_LINEAR ||
            s_waitActMoveType == WAIT_ACT_MOVE_TRIANGLE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 20:
        if (s_waitActMoveType == WAIT_ACT_MOVE_LINEAR ||
            s_waitActMoveType == WAIT_ACT_MOVE_TRIANGLE) {
            sprintf(s_waitActLabel, "Pos1_%s", actionTypeLabels[cursor->m_value]);
            return s_waitActLabel;
        }
        break;
    case 21:
        if (s_waitActMoveType == WAIT_ACT_MOVE_LINEAR ||
            s_waitActMoveType == WAIT_ACT_MOVE_TRIANGLE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 22:
    case 23:
    case 24:
    case 26:
        if (s_waitActMoveType == WAIT_ACT_MOVE_TRIANGLE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 25:
        if (s_waitActMoveType == WAIT_ACT_MOVE_TRIANGLE) {
            sprintf(s_waitActLabel, "Pos2_%s", actionTypeLabels[cursor->m_value]);
            return s_waitActLabel;
        }
        break;
    }
    return "";
}

/* The move speed ratio, action type and action time of wait action position index: those of
 * position 1 or 2, or of position 0 for any other index. */
template <class SetData>
float WaitActParam<SetData>::GetMoveSpeedRatio(const SetData &setData, WaitActPointIndex index) {
    if (index == WAIT_ACT_POS1) {
        return setData.pos1.moveSpeedRatio;
    }
    if (index == WAIT_ACT_POS2) {
        return setData.pos2.moveSpeedRatio;
    }
    return setData.pos0MoveSpeedRatio;
}

template <class SetData>
int WaitActParam<SetData>::GetActionType(const SetData &setData, WaitActPointIndex index) {
    if (index == WAIT_ACT_POS1) {
        return setData.pos1.actionType;
    }
    if (index == WAIT_ACT_POS2) {
        return setData.pos2.actionType;
    }
    return setData.pos0ActionType;
}

template <class SetData>
float WaitActParam<SetData>::GetActionTime(const SetData &setData, WaitActPointIndex index) {
    if (index == WAIT_ACT_POS1) {
        return setData.pos1.actionTime;
    }
    if (index == WAIT_ACT_POS2) {
        return setData.pos2.actionTime;
    }
    return setData.pos0ActionTime;
}

#endif
