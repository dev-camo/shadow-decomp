#ifndef GAME_CURRENTSTAGE_H
#define GAME_CURRENTSTAGE_H

#include "Game/MissionType.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The rank of a stage's result, best first: the index of the first of the four thresholds that the
 * total reaches, or RANK_E for none, and the pattern of the "rank_alphabet" node (type and
 * enumerator names inferred). The original has an enum here: GoalAction::SaveResult compares the
 * saved rank with the new one in registers that GC/2.7 gives an enum and not an int. */
enum StageRank { RANK_A, RANK_B, RANK_C, RANK_D, RANK_E };

/* The stage that is being played and what stops or slows it, at 0xA8 of g_gameState (name
 * inferred). SequenceState follows at 0xCC, which bounds the size. */
struct CurrentStage {
    /* The number of the stage, as in the names of its files ("stg0402"). Matching workaround: an
     * inferred inline member (name inferred), of which no copy is known. The fog file loader's
     * FormatPath, which reads only this number, stays a call in its own file (USA (GUPE8P)
     * 0x8016A2D8), which the compiler does with a short function only when it contains a call that
     * could be expanded as well. Four functions load the number before they call Instance, as the
     * compiler does with a getter's result: SavePoints::Reset (0x8016F518) and the stage manager's
     * fn_801773E4 (0x80177410), stageFinalize (0x80177E20) and stageInitialize (0x80178278). Where
     * it is loaded after that call, as at 0x800B7464 and 0x8017707C, the functions read stageId
     * themselves. Revisit when a release with a copy turns up. */
    s32 GetStageId() const {
        return stageId;
    }

    /* The index of the stage's record, which SetStage stores. Matching workaround: an inferred
     * inline member (name inferred), of which no copy is known. The lookup of a stage's messages,
     * GetStageMessageChoice, switches on it and stays a call (USA (GUPE8P) 0x802FAA68), which the
     * compiler does only to a function that contains a call that could be expanded as well. Its
     * only caller is in the same file: in the North American Xbox release (0x14D120) it takes its
     * argument in eax, which only a static function does. The stage manager's stageInitialize loads
     * the index before it calls Instance (0x801781EC), as it does with the number. Revisit when a
     * release with a copy turns up. */
    s32 GetStageIndex() const {
        return stageIndex;
    }

    /* Whether play is stopped. PlayAction clears the flag, and ten other stage actions, such as the
     * pause, the goal and an event, set it (SetStopped). While it is set, the players' input is
     * ignored, enemies, vehicles and attacks do nothing and the stage clock stands still.
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * ThrowBombImpl's UpdateTimer, which tests the flag, stays a call in its own file (USA (GUPE8P)
     * 0x8020B37C), which the compiler does only to a short function that contains a call that could
     * be expanded as well. When it reads the flag itself, it is expanded in ThrowBombImpl's Update,
     * which then has 145 instructions, not 129. Revisit when a release with a copy turns up. */
    bool IsStopped() const {
        return isPlayStopped;
    }

    /* The names of the functions are inferred. */

    /* Return isSlowMotionActive, whether isChaosControlActive or isSlowMotionActive is set, and
     * isCameraDemoActive. */
    bool IsSlowMotionActive() const;
    bool IsTimeSlowed() const;
    bool IsCameraDemoActive() const;
    /* Sets isPlayStopped (set true) or clears it and returns whether that changed it. */
    bool SetStopped(bool set);
    /* Store value in isSlowMotionActive, isCameraDemoActive and isChaosControlActive. */
    void SetSlowMotionActive(bool value);
    void SetCameraDemoActive(bool value);
    void SetChaosControlActive(bool value);
    /* Sets the stage's number and index to -1 and clears isPlayStopped. */
    void Reset();
    /* Stores number in stageId and the index of the stage-table record whose number it is
     * (FindIndex, -1 when there is none) in stageIndex. When the table address of that index is
     * null, which it never is, it calls Reset and returns false. Otherwise it takes isBoss,
     * isTwoPlayer, isLastBoss and isEvent from bits 0x1, 0x4, 0x8 and 0x20 of the record's
     * field_0x8, copies isBoss to chaosControlSlowsTime, clears isDeathDisabled,
     * isStartEventPending, goalTouched, isChaosControlActive and isSlowMotionActive and returns
     * true. Unchecked: for a number that no record has, the index is -1 and the flags are read from
     * the bytes before the table. */
    bool SetStage(int number);

    /* The names of the members are inferred. The flags are bool: the PS2 release's SetStage
     * (SLUS-21261 0x4C0900) turns each bit into 0 or 1 before it stores it. */

    /* The number of the stage, 100 for "City1" (see GetStageId). */
    /* 0x00 */ s32 stageId;
    /* The index of the stage's record (see GetStageIndex). The PS2 release keeps it in one byte, so
     * the original has an enum of the stages here. */
    /* 0x04 */ s32 stageIndex;
    /* A copy of isBoss. While it is set, Chaos Control starts the slow motion instead of moving the
     * player along the path (ChaosControl::CanInitialize). */
    /* 0x08 */ bool chaosControlSlowsTime;
    /* A stage with a boss. */
    /* 0x09 */ bool isBoss;
    /* A stage for two players. */
    /* 0x0A */ bool isTwoPlayer;
    /* The last boss's stage. Nothing reads it. */
    /* 0x0B */ bool isLastBoss;
    /* A stage that only shows events: TGameInfomation creates no displays in it. */
    /* 0x0C */ bool isEvent;
    /* Players cannot die while it is set (Dead::CanInitialize): TPauseManager sets it while the
     * pause menu is open and GoalAction while it runs. */
    /* 0x0D */ bool isDeathDisabled;
    /* The total of the stage's result: ResultTask stores it and GoalAction compares it with the
     * high score. */
    /* 0x10 */ s32 score;
    /* The rank of the stage's result: ResultTask's ShowRank stores it and GoalAction compares it
     * with the saved one. */
    /* 0x14 */ StageRank rank;
    /* The event in front of the stage is still to end. The stage manager sets it and
     * StageTriggerEventTask clears it; until then the stage's song does not start
     * (ActStageController's Update). */
    /* 0x18 */ bool isStartEventPending;
    /* A player has touched the goal ring (unless its colour is 7) or the Chaos Emerald of "City1".
     * Nothing reads it. */
    /* 0x19 */ bool goalTouched;
    /* The type of the mission that GoalAction found completed. The .CEN reader's Update takes its
     * goal position from the current record of TGameDefaultParam while isBoss is clear. */
    /* 0x1C */ MissionType clearedMission;
    /* Play is stopped (see IsStopped). */
    /* 0x20 */ bool isPlayStopped;
    /* Chaos Control is in use (Player::Behavior::ChaosControl). */
    /* 0x21 */ bool isChaosControlActive;
    /* The CameraDemo task of Player::Effect runs. */
    /* 0x22 */ bool isCameraDemoActive;
    /* The Slow task of Player::Effect runs. */
    /* 0x23 */ bool isSlowMotionActive;
};
CHECK_SIZEOF(CurrentStage, 0x24);

#endif
