#ifndef GAME_MISSION_MISSIONKIND_H
#define GAME_MISSION_MISSIONKIND_H

namespace Mission {

/* What a mission asks for. MissionFactory creates another class for each kind, and GetKind of that
 * class returns it. The enumerators have the names of a table of texts in the North American Xbox
 * release (0x51B180), which lists them in this order; nothing reads it. The name Kind is inferred.
 * The factory's entries keep the kind as an int: the PS2 release (SLUS-21261), where a small
 * enumeration takes one byte, stores a word (0x4292D0). */
namespace Kind {
enum Id {
    Basic,
    Goal,
    Count, /* of anything but enemies and rings (CountMission) */
    Enemy,
    Timer,
    TimerGoal,
    TimerCount,
    Ring
};
} // namespace Kind

} // namespace Mission

#endif
