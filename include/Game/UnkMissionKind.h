#ifndef GAME_UNKMISSIONKIND_H
#define GAME_UNKMISSIONKIND_H

/* The kind of a mission (type name inferred). MissionFactory creates another class for each kind,
 * and the fn_8016AF38 of that class returns the kind. The enumerators have the names of a table of
 * texts in the North American Xbox release (0x51B180), which lists Basic, Goal, Count, Enemy,
 * Timer, TimerGoal, TimerCount and Ring in this order; nothing reads it. The factory's entries
 * keep the kind as an int: the PS2 release (SLUS-21261), where a small enumeration takes one byte,
 * stores a word (0x4292D0). */
enum UnkMissionKind {
    MISSION_KIND_BASIC,
    MISSION_KIND_GOAL,
    MISSION_KIND_COUNT,
    MISSION_KIND_ENEMY,
    MISSION_KIND_TIMER,
    MISSION_KIND_TIMER_GOAL,
    MISSION_KIND_TIMER_COUNT,
    MISSION_KIND_RING
};

#endif
