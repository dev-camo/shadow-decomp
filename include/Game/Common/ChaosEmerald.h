#ifndef GAME_COMMON_CHAOSEMERALD_H
#define GAME_COMMON_CHAOSEMERALD_H

/* The Chaos Emerald that the goal events of a stage show (StageInfo::chaosEmerald). The colours are
 * those in the names of the models in the events' archives, which are the same in all regions:
 * EMERALD!BLUE!A!.DFF in event0809_sceneA.one, for example, which belongs to Blue
 * (EventMovieManager::GetGoalEventId).
 *
 * An enumeration in the original too: the value is a word in the GameCube releases (USA (GUPE8P)
 * 0x8025D348) and a single byte in the PS2 release (SLUS-21261, 0x526554), as the enumerations of
 * the two compilers are. The names are inferred. */
namespace ChaosEmerald {
enum Id {
    None,
    Unused1, /* no stage has it and no goal event belongs to it; the green one has no value */
    Blue,
    Yellow,
    White,
    Aqua,
    Purple,
    Red
};
} // namespace ChaosEmerald

#endif
