#ifndef GAME_MISSION_MISSIONTYPE_H
#define GAME_MISSION_MISSIONTYPE_H

namespace Mission {

/* Which of the three missions of a stage a mission is: the index of its place in MissionManager, in
 * the stage's record (StageInfo::missions), of its thresholds and goal position in
 * TGameDefaultParam and of its result in the save data. The enumerators have the names of a table
 * of texts: the E3 2005 prototype (G9SJ8P, 0x804529A0) prints them when a mission is completed or
 * has failed, and the North American Xbox release still has them (0x51B174). None, Count and the
 * name Type are inferred.
 *
 * An enumeration in the original: folderTargetWindow's Update and ResultTask::ShowRank keep the
 * value in a variable that GC/2.7 leaves alone only for an enum. The PS2 release (SLUS-21261)
 * stores a word (0x428220), although enums take one byte there when their values allow it. */
namespace Type {
enum Id {
    None = -1, /* no mission, or no particular one */

    Dark,
    Normal,
    Hero,

    Count,

    /* Matching workaround: makes the enumeration a word on the PS2, as in the release (see above).
     * The enumerator is inferred; a pragma would do the same. Revisit if a release shows which. */
    ForceInt = 0x7FFFFFFF
};
} // namespace Type

} // namespace Mission

#endif
