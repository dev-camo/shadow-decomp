#ifndef GAME_STAGE_STAGEENDMODE_H
#define GAME_STAGE_STAGEENDMODE_H

namespace StageBase {

/* What the Update of a stage session returns: that the session goes on, or how it has ended. The
 * stage sequences choose by it what follows, and the save data keeps the end mode of the last stage
 * without a boss. The name of the enumeration follows a text of the North American Xbox release,
 * which prints "impossible end mode" (in Japanese; in the functions at 0x23B340, 0x23B8C0, 0x23C7F0
 * and 0x23D4F0) for a number that a sequence does not expect. It is an enumeration in the original
 * too: StageManager::Update loads it as a word in the GameCube releases (USA (GUPE8P) 0x80178758)
 * and as a single byte in the PS2 release (SLUS-21261, 0x2FBD44), which is how the two compilers
 * store enumerations. The names of the enumerators are inferred. */
namespace EndMode {
enum Id {
    /* The value of the base class. */
    None,
    /* The session goes on. */
    Running,
    /* The stage was left, or a stage that is loaded only for an event has shown it; the route
     * display ends with it, too. */
    Exit,
    /* The dark mission was completed. */
    Dark,
    /* The normal mission was completed, or a round of a two-player battle is over. */
    Normal,
    /* The hero mission was completed. */
    Hero,
    /* A boss stage was cleared; from the menu of a two-player stage: play again. */
    Clear,
    /* The movie is over. */
    Movie,
    /* The staff roll is over. */
    Staffroll,
    /* The story sequence ends at it, also between two stages; no session returns it. */
    Abort
};
} // namespace EndMode

} // namespace StageBase

#endif
