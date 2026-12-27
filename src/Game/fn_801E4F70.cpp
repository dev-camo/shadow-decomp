#include <cstring>
#include "Game/GameState.h"
#include "Game/UnkObject_800BB74C.h"

/* The first part of the game-data code (USA 0x801E4F70 to 0x801E5840; the original file name is
 * unknown): the story progress object UnkObject_800BB74C with the classes of its members, the
 * tables of rows and of stages and those of the BGM and movie file names. Definitions are in
 * reverse address order because MWCC with -inline deferred emits functions last-defined first. */

/* The original's 326 rows (meaning unknown): entry i of a row is an index into l_routeStages[i]. */
static const s8 l_rows[326][7] = {
    {0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 1}, {0, 0, 0, 0, 0, 1, 2}, {0, 0, 0, 0, 0, 1, 3},
    {0, 0, 0, 0, 1, 0, 0}, {0, 0, 0, 0, 1, 0, 1}, {0, 0, 0, 0, 1, 1, 2}, {0, 0, 0, 0, 1, 1, 3},
    {0, 0, 0, 0, 1, 2, 4}, {0, 0, 0, 0, 1, 2, 5}, {0, 0, 0, 1, 0, 0, 0}, {0, 0, 0, 1, 0, 0, 1},
    {0, 0, 0, 1, 0, 1, 2}, {0, 0, 0, 1, 0, 1, 3}, {0, 0, 0, 1, 1, 0, 0}, {0, 0, 0, 1, 1, 0, 1},
    {0, 0, 0, 1, 1, 1, 2}, {0, 0, 0, 1, 1, 1, 3}, {0, 0, 0, 1, 1, 2, 4}, {0, 0, 0, 1, 1, 2, 5},
    {0, 0, 0, 1, 2, 1, 2}, {0, 0, 0, 1, 2, 1, 3}, {0, 0, 0, 1, 2, 2, 4}, {0, 0, 0, 1, 2, 2, 5},
    {0, 0, 0, 1, 2, 3, 6}, {0, 0, 0, 1, 2, 3, 7}, {0, 0, 0, 2, 1, 0, 0}, {0, 0, 0, 2, 1, 0, 1},
    {0, 0, 0, 2, 1, 1, 2}, {0, 0, 0, 2, 1, 1, 3}, {0, 0, 0, 2, 1, 2, 4}, {0, 0, 0, 2, 1, 2, 5},
    {0, 0, 0, 2, 2, 1, 2}, {0, 0, 0, 2, 2, 1, 3}, {0, 0, 0, 2, 2, 2, 4}, {0, 0, 0, 2, 2, 2, 5},
    {0, 0, 0, 2, 2, 3, 6}, {0, 0, 0, 2, 2, 3, 7}, {0, 0, 0, 2, 3, 2, 4}, {0, 0, 0, 2, 3, 2, 5},
    {0, 0, 0, 2, 3, 3, 6}, {0, 0, 0, 2, 3, 3, 7}, {0, 0, 0, 2, 3, 4, 8}, {0, 0, 0, 2, 3, 4, 9},
    {0, 0, 1, 1, 0, 0, 0}, {0, 0, 1, 1, 0, 0, 1}, {0, 0, 1, 1, 0, 1, 2}, {0, 0, 1, 1, 0, 1, 3},
    {0, 0, 1, 1, 1, 0, 0}, {0, 0, 1, 1, 1, 0, 1}, {0, 0, 1, 1, 1, 1, 2}, {0, 0, 1, 1, 1, 1, 3},
    {0, 0, 1, 1, 1, 2, 4}, {0, 0, 1, 1, 1, 2, 5}, {0, 0, 1, 1, 2, 1, 2}, {0, 0, 1, 1, 2, 1, 3},
    {0, 0, 1, 1, 2, 2, 4}, {0, 0, 1, 1, 2, 2, 5}, {0, 0, 1, 1, 2, 3, 6}, {0, 0, 1, 1, 2, 3, 7},
    {0, 0, 1, 2, 1, 0, 0}, {0, 0, 1, 2, 1, 0, 1}, {0, 0, 1, 2, 1, 1, 2}, {0, 0, 1, 2, 1, 1, 3},
    {0, 0, 1, 2, 1, 2, 4}, {0, 0, 1, 2, 1, 2, 5}, {0, 0, 1, 2, 2, 1, 2}, {0, 0, 1, 2, 2, 1, 3},
    {0, 0, 1, 2, 2, 2, 4}, {0, 0, 1, 2, 2, 2, 5}, {0, 0, 1, 2, 2, 3, 6}, {0, 0, 1, 2, 2, 3, 7},
    {0, 0, 1, 2, 3, 2, 4}, {0, 0, 1, 2, 3, 2, 5}, {0, 0, 1, 2, 3, 3, 6}, {0, 0, 1, 2, 3, 3, 7},
    {0, 0, 1, 2, 3, 4, 8}, {0, 0, 1, 2, 3, 4, 9}, {0, 0, 1, 3, 2, 1, 2}, {0, 0, 1, 3, 2, 1, 3},
    {0, 0, 1, 3, 2, 2, 4}, {0, 0, 1, 3, 2, 2, 5}, {0, 0, 1, 3, 2, 3, 6}, {0, 0, 1, 3, 2, 3, 7},
    {0, 0, 1, 3, 3, 2, 4}, {0, 0, 1, 3, 3, 2, 5}, {0, 0, 1, 3, 3, 3, 6}, {0, 0, 1, 3, 3, 3, 7},
    {0, 0, 1, 3, 3, 4, 8}, {0, 0, 1, 3, 3, 4, 9}, {0, 0, 1, 3, 4, 3, 6}, {0, 0, 1, 3, 4, 3, 7},
    {0, 0, 1, 3, 4, 4, 8}, {0, 0, 1, 3, 4, 4, 9}, {0, 1, 0, 0, 0, 0, 0}, {0, 1, 0, 0, 0, 0, 1},
    {0, 1, 0, 0, 0, 1, 2}, {0, 1, 0, 0, 0, 1, 3}, {0, 1, 0, 0, 1, 0, 0}, {0, 1, 0, 0, 1, 0, 1},
    {0, 1, 0, 0, 1, 1, 2}, {0, 1, 0, 0, 1, 1, 3}, {0, 1, 0, 0, 1, 2, 4}, {0, 1, 0, 0, 1, 2, 5},
    {0, 1, 0, 1, 0, 0, 0}, {0, 1, 0, 1, 0, 0, 1}, {0, 1, 0, 1, 0, 1, 2}, {0, 1, 0, 1, 0, 1, 3},
    {0, 1, 0, 1, 1, 0, 0}, {0, 1, 0, 1, 1, 0, 1}, {0, 1, 0, 1, 1, 1, 2}, {0, 1, 0, 1, 1, 1, 3},
    {0, 1, 0, 1, 1, 2, 4}, {0, 1, 0, 1, 1, 2, 5}, {0, 1, 0, 1, 2, 1, 2}, {0, 1, 0, 1, 2, 1, 3},
    {0, 1, 0, 1, 2, 2, 4}, {0, 1, 0, 1, 2, 2, 5}, {0, 1, 0, 1, 2, 3, 6}, {0, 1, 0, 1, 2, 3, 7},
    {0, 1, 0, 2, 1, 0, 0}, {0, 1, 0, 2, 1, 0, 1}, {0, 1, 0, 2, 1, 1, 2}, {0, 1, 0, 2, 1, 1, 3},
    {0, 1, 0, 2, 1, 2, 4}, {0, 1, 0, 2, 1, 2, 5}, {0, 1, 0, 2, 2, 1, 2}, {0, 1, 0, 2, 2, 1, 3},
    {0, 1, 0, 2, 2, 2, 4}, {0, 1, 0, 2, 2, 2, 5}, {0, 1, 0, 2, 2, 3, 6}, {0, 1, 0, 2, 2, 3, 7},
    {0, 1, 0, 2, 3, 2, 4}, {0, 1, 0, 2, 3, 2, 5}, {0, 1, 0, 2, 3, 3, 6}, {0, 1, 0, 2, 3, 3, 7},
    {0, 1, 0, 2, 3, 4, 8}, {0, 1, 0, 2, 3, 4, 9}, {0, 1, 1, 1, 0, 0, 0}, {0, 1, 1, 1, 0, 0, 1},
    {0, 1, 1, 1, 0, 1, 2}, {0, 1, 1, 1, 0, 1, 3}, {0, 1, 1, 1, 1, 0, 0}, {0, 1, 1, 1, 1, 0, 1},
    {0, 1, 1, 1, 1, 1, 2}, {0, 1, 1, 1, 1, 1, 3}, {0, 1, 1, 1, 1, 2, 4}, {0, 1, 1, 1, 1, 2, 5},
    {0, 1, 1, 1, 2, 1, 2}, {0, 1, 1, 1, 2, 1, 3}, {0, 1, 1, 1, 2, 2, 4}, {0, 1, 1, 1, 2, 2, 5},
    {0, 1, 1, 1, 2, 3, 6}, {0, 1, 1, 1, 2, 3, 7}, {0, 1, 1, 2, 1, 0, 0}, {0, 1, 1, 2, 1, 0, 1},
    {0, 1, 1, 2, 1, 1, 2}, {0, 1, 1, 2, 1, 1, 3}, {0, 1, 1, 2, 1, 2, 4}, {0, 1, 1, 2, 1, 2, 5},
    {0, 1, 1, 2, 2, 1, 2}, {0, 1, 1, 2, 2, 1, 3}, {0, 1, 1, 2, 2, 2, 4}, {0, 1, 1, 2, 2, 2, 5},
    {0, 1, 1, 2, 2, 3, 6}, {0, 1, 1, 2, 2, 3, 7}, {0, 1, 1, 2, 3, 2, 4}, {0, 1, 1, 2, 3, 2, 5},
    {0, 1, 1, 2, 3, 3, 6}, {0, 1, 1, 2, 3, 3, 7}, {0, 1, 1, 2, 3, 4, 8}, {0, 1, 1, 2, 3, 4, 9},
    {0, 1, 1, 3, 2, 1, 2}, {0, 1, 1, 3, 2, 1, 3}, {0, 1, 1, 3, 2, 2, 4}, {0, 1, 1, 3, 2, 2, 5},
    {0, 1, 1, 3, 2, 3, 6}, {0, 1, 1, 3, 2, 3, 7}, {0, 1, 1, 3, 3, 2, 4}, {0, 1, 1, 3, 3, 2, 5},
    {0, 1, 1, 3, 3, 3, 6}, {0, 1, 1, 3, 3, 3, 7}, {0, 1, 1, 3, 3, 4, 8}, {0, 1, 1, 3, 3, 4, 9},
    {0, 1, 1, 3, 4, 3, 6}, {0, 1, 1, 3, 4, 3, 7}, {0, 1, 1, 3, 4, 4, 8}, {0, 1, 1, 3, 4, 4, 9},
    {0, 1, 2, 2, 1, 0, 0}, {0, 1, 2, 2, 1, 0, 1}, {0, 1, 2, 2, 1, 1, 2}, {0, 1, 2, 2, 1, 1, 3},
    {0, 1, 2, 2, 1, 2, 4}, {0, 1, 2, 2, 1, 2, 5}, {0, 1, 2, 2, 2, 1, 2}, {0, 1, 2, 2, 2, 1, 3},
    {0, 1, 2, 2, 2, 2, 4}, {0, 1, 2, 2, 2, 2, 5}, {0, 1, 2, 2, 2, 3, 6}, {0, 1, 2, 2, 2, 3, 7},
    {0, 1, 2, 2, 3, 2, 4}, {0, 1, 2, 2, 3, 2, 5}, {0, 1, 2, 2, 3, 3, 6}, {0, 1, 2, 2, 3, 3, 7},
    {0, 1, 2, 2, 3, 4, 8}, {0, 1, 2, 2, 3, 4, 9}, {0, 1, 2, 3, 2, 1, 2}, {0, 1, 2, 3, 2, 1, 3},
    {0, 1, 2, 3, 2, 2, 4}, {0, 1, 2, 3, 2, 2, 5}, {0, 1, 2, 3, 2, 3, 6}, {0, 1, 2, 3, 2, 3, 7},
    {0, 1, 2, 3, 3, 2, 4}, {0, 1, 2, 3, 3, 2, 5}, {0, 1, 2, 3, 3, 3, 6}, {0, 1, 2, 3, 3, 3, 7},
    {0, 1, 2, 3, 3, 4, 8}, {0, 1, 2, 3, 3, 4, 9}, {0, 1, 2, 3, 4, 3, 6}, {0, 1, 2, 3, 4, 3, 7},
    {0, 1, 2, 3, 4, 4, 8}, {0, 1, 2, 3, 4, 4, 9}, {0, 1, 2, 4, 3, 2, 4}, {0, 1, 2, 4, 3, 2, 5},
    {0, 1, 2, 4, 3, 3, 6}, {0, 1, 2, 4, 3, 3, 7}, {0, 1, 2, 4, 3, 4, 8}, {0, 1, 2, 4, 3, 4, 9},
    {0, 1, 2, 4, 4, 3, 6}, {0, 1, 2, 4, 4, 3, 7}, {0, 1, 2, 4, 4, 4, 8}, {0, 1, 2, 4, 4, 4, 9},
    {0, 2, 1, 1, 0, 0, 0}, {0, 2, 1, 1, 0, 0, 1}, {0, 2, 1, 1, 0, 1, 2}, {0, 2, 1, 1, 0, 1, 3},
    {0, 2, 1, 1, 1, 0, 0}, {0, 2, 1, 1, 1, 0, 1}, {0, 2, 1, 1, 1, 1, 2}, {0, 2, 1, 1, 1, 1, 3},
    {0, 2, 1, 1, 1, 2, 4}, {0, 2, 1, 1, 1, 2, 5}, {0, 2, 1, 1, 2, 1, 2}, {0, 2, 1, 1, 2, 1, 3},
    {0, 2, 1, 1, 2, 2, 4}, {0, 2, 1, 1, 2, 2, 5}, {0, 2, 1, 1, 2, 3, 6}, {0, 2, 1, 1, 2, 3, 7},
    {0, 2, 1, 2, 1, 0, 0}, {0, 2, 1, 2, 1, 0, 1}, {0, 2, 1, 2, 1, 1, 2}, {0, 2, 1, 2, 1, 1, 3},
    {0, 2, 1, 2, 1, 2, 4}, {0, 2, 1, 2, 1, 2, 5}, {0, 2, 1, 2, 2, 1, 2}, {0, 2, 1, 2, 2, 1, 3},
    {0, 2, 1, 2, 2, 2, 4}, {0, 2, 1, 2, 2, 2, 5}, {0, 2, 1, 2, 2, 3, 6}, {0, 2, 1, 2, 2, 3, 7},
    {0, 2, 1, 2, 3, 2, 4}, {0, 2, 1, 2, 3, 2, 5}, {0, 2, 1, 2, 3, 3, 6}, {0, 2, 1, 2, 3, 3, 7},
    {0, 2, 1, 2, 3, 4, 8}, {0, 2, 1, 2, 3, 4, 9}, {0, 2, 1, 3, 2, 1, 2}, {0, 2, 1, 3, 2, 1, 3},
    {0, 2, 1, 3, 2, 2, 4}, {0, 2, 1, 3, 2, 2, 5}, {0, 2, 1, 3, 2, 3, 6}, {0, 2, 1, 3, 2, 3, 7},
    {0, 2, 1, 3, 3, 2, 4}, {0, 2, 1, 3, 3, 2, 5}, {0, 2, 1, 3, 3, 3, 6}, {0, 2, 1, 3, 3, 3, 7},
    {0, 2, 1, 3, 3, 4, 8}, {0, 2, 1, 3, 3, 4, 9}, {0, 2, 1, 3, 4, 3, 6}, {0, 2, 1, 3, 4, 3, 7},
    {0, 2, 1, 3, 4, 4, 8}, {0, 2, 1, 3, 4, 4, 9}, {0, 2, 2, 2, 1, 0, 0}, {0, 2, 2, 2, 1, 0, 1},
    {0, 2, 2, 2, 1, 1, 2}, {0, 2, 2, 2, 1, 1, 3}, {0, 2, 2, 2, 1, 2, 4}, {0, 2, 2, 2, 1, 2, 5},
    {0, 2, 2, 2, 2, 1, 2}, {0, 2, 2, 2, 2, 1, 3}, {0, 2, 2, 2, 2, 2, 4}, {0, 2, 2, 2, 2, 2, 5},
    {0, 2, 2, 2, 2, 3, 6}, {0, 2, 2, 2, 2, 3, 7}, {0, 2, 2, 2, 3, 2, 4}, {0, 2, 2, 2, 3, 2, 5},
    {0, 2, 2, 2, 3, 3, 6}, {0, 2, 2, 2, 3, 3, 7}, {0, 2, 2, 2, 3, 4, 8}, {0, 2, 2, 2, 3, 4, 9},
    {0, 2, 2, 3, 2, 1, 2}, {0, 2, 2, 3, 2, 1, 3}, {0, 2, 2, 3, 2, 2, 4}, {0, 2, 2, 3, 2, 2, 5},
    {0, 2, 2, 3, 2, 3, 6}, {0, 2, 2, 3, 2, 3, 7}, {0, 2, 2, 3, 3, 2, 4}, {0, 2, 2, 3, 3, 2, 5},
    {0, 2, 2, 3, 3, 3, 6}, {0, 2, 2, 3, 3, 3, 7}, {0, 2, 2, 3, 3, 4, 8}, {0, 2, 2, 3, 3, 4, 9},
    {0, 2, 2, 3, 4, 3, 6}, {0, 2, 2, 3, 4, 3, 7}, {0, 2, 2, 3, 4, 4, 8}, {0, 2, 2, 3, 4, 4, 9},
    {0, 2, 2, 4, 3, 2, 4}, {0, 2, 2, 4, 3, 2, 5}, {0, 2, 2, 4, 3, 3, 6}, {0, 2, 2, 4, 3, 3, 7},
    {0, 2, 2, 4, 3, 4, 8}, {0, 2, 2, 4, 3, 4, 9}, {0, 2, 2, 4, 4, 3, 6}, {0, 2, 2, 4, 4, 3, 7},
    {0, 2, 2, 4, 4, 4, 8}, {0, 2, 2, 4, 4, 4, 9},
};

/* Seven tables of up to ten stages, Stage::None where a table has fewer (name inferred). */
static Stage::Id l_routeStages[7][10] = {
    {Stage::City1, Stage::None, Stage::None, Stage::None, Stage::None, Stage::None, Stage::None,
     Stage::None, Stage::None, Stage::None},
    {Stage::Circuit, Stage::Canyon1, Stage::Highway, Stage::None, Stage::None, Stage::None,
     Stage::None, Stage::None, Stage::None, Stage::None},
    {Stage::HorrorCastle, Stage::PrisonIsland, Stage::Circus, Stage::None, Stage::None, Stage::None,
     Stage::None, Stage::None, Stage::None, Stage::None},
    {Stage::City2, Stage::ARKPast1, Stage::Canyon2, Stage::EWorld, Stage::Ruins, Stage::None,
     Stage::None, Stage::None, Stage::None, Stage::None},
    {Stage::ARKRuins1, Stage::Sky, Stage::Jungle, Stage::Space, Stage::ARKPast2, Stage::None,
     Stage::None, Stage::None, Stage::None, Stage::None},
    {Stage::GunsBase, Stage::DoomsBase1, Stage::EggmansBase, Stage::ARKRuins2, Stage::DoomsBase2,
     Stage::None, Stage::None, Stage::None, Stage::None, Stage::None},
    {Stage::BossSonic_0611, Stage::BossBlack_0610, Stage::BossSonic_0613,
     Stage::BossEggmanRobbo_0612, Stage::BossEggmanRobbo_0614, Stage::BossEggmanRobbo_0614,
     Stage::BossEggmanRobbo_0615, Stage::BossBlack_0616, Stage::BossSonic_0618,
     Stage::BossBlack_0617},
};

/* The BGM file names by number (the original's strings). */
static const char *l_bgmNames[55] = {
    "sng_vox01.adx",      "sng_vox02.adx",          "sng_vox03.adx",     "sng_vox04.adx",
    "sng_vox05.adx",      "sng_vox06.adx",          "sng_stg0100.adx",   "sng_stg0200.adx",
    "sng_stg0201.adx",    "sng_stg0202.adx",        "sng_stg0210.adx",   "sng_stg0300.adx",
    "sng_stg0301.adx",    "sng_stg0302.adx",        "sng_stg0310.adx",   "sng_stg0400.adx",
    "sng_stg0401.adx",    "sng_stg0402.adx",        "sng_stg0403.adx",   "sng_stg0404.adx",
    "sng_stg0410.adx",    "sng_stg0500.adx",        "sng_stg0501.adx",   "sng_stg0502.adx",
    "sng_stg0503.adx",    "sng_stg0504.adx",        "sng_stg0510.adx",   "sng_stg0600.adx",
    "sng_stg0601.adx",    "sng_stg0602.adx",        "sng_stg0603.adx",   "sng_stg0604.adx",
    "sng_stg0610.adx",    "sng_stg0611.adx",        "sng_stg0612.adx",   "sng_stg0700.adx",
    "sng_stg0710.adx",    "sng_stg0710b.adx",       "sng_stg0800.adx",   "sng_jin_cctrl.adx",
    "sng_jin_ccslow.adx", "sng_jin_invincible.adx", "sng_EV_music1.adx", "sng_sys01.adx",
    "sng_sys02.adx",      "sng_sys03.adx",          "sng_sys04.adx",     "sng_sys05.adx",
    "sng_E1001.adx",      "sng_E4101.adx",          "sng_E4201.adx",     "sng_E5024.adx",
    "sng_E8003.adx",      "sng_E8201.adx",          "sng_EV_music2.adx",
};

/* A BGM or movie file name with the number whose bit fn_801E4F70 sets for it. */
struct UnkNameNumber_801E4F70 {
    /* 0x0 */ const char *name;
    /* 0x4 */ s32 number;
};

/* The original's 78 pairs. */
static const UnkNameNumber_801E4F70 l_nameNumbers[78] = {
    {"sng_vox01.adx", 0},
    {"Op.sfd", 0},
    {"sng_vox02.adx", 1},
    {"sng_vox03.adx", 2},
    {"sng_vox04.adx", 3},
    {"sng_vox05.adx", 4},
    {"sng_vox06.adx", 5},
    {"sng_EV_music3.adx", 5},
    {"sng_stg0100.adx", 6},
    {"sng_stg0200.adx", 7},
    {"sng_stg0201.adx", 8},
    {"sng_stg0202.adx", 9},
    {"sng_stg0210.adx", 10},
    {"sng_stg0412.adx", 10},
    {"sng_stg0300.adx", 11},
    {"sng_stg0301.adx", 12},
    {"sng_stg0302.adx", 13},
    {"sng_stg0310.adx", 14},
    {"sng_stg0411.adx", 14},
    {"sng_stg0511.adx", 14},
    {"sng_stg0400.adx", 15},
    {"sng_stg0401.adx", 16},
    {"sng_stg0402.adx", 17},
    {"sng_stg0403.adx", 18},
    {"sng_stg0404.adx", 19},
    {"sng_stg0410.adx", 20},
    {"sng_stg0500.adx", 21},
    {"sng_stg0501.adx", 22},
    {"sng_stg0502.adx", 23},
    {"sng_stg0503.adx", 24},
    {"sng_stg0504.adx", 25},
    {"sng_stg0510.adx", 26},
    {"sng_stg0600.adx", 27},
    {"sng_stg0601.adx", 28},
    {"sng_stg0602.adx", 29},
    {"sng_stg0603.adx", 30},
    {"sng_stg0604.adx", 31},
    {"sng_stg0610.adx", 32},
    {"sng_stg0616.adx", 32},
    {"sng_stg0617.adx", 32},
    {"sng_stg0611.adx", 33},
    {"sng_stg0613.adx", 33},
    {"sng_stg0618.adx", 33},
    {"sng_stg0612.adx", 34},
    {"sng_stg0614.adx", 34},
    {"sng_stg0615.adx", 34},
    {"sng_stg0700.adx", 35},
    {"sng_stg0710.adx", 36},
    {"sng_stg0800.adx", 38},
    {"sng_jin_cctrl_e.adx", 39},
    {"sng_jin_cctrl_j.adx", 39},
    {"sng_jin_cctrl.adx", 39},
    {"sng_jin_ccslow_e.adx", 40},
    {"sng_jin_ccslow_j.adx", 40},
    {"sng_jin_ccslow.adx", 40},
    {"sng_jin_invincible.adx", 41},
    {"sng_jin_roundclear.adx", 42},
    {"sng_EV_music1.adx", 42},
    {"sng_sys01.adx", 43},
    {"sng_sys02.adx", 44},
    {"sng_sys03.adx", 45},
    {"sng_sys04.adx", 46},
    {"sng_sys05.adx", 47},
    {"sng_E1001.adx", 48},
    {"E1001.sfd", 48},
    {"sng_E4101.adx", 49},
    {"E4101.sfd", 49},
    {"E4102.sfd", 49},
    {"sng_E4201.adx", 50},
    {"E4201.sfd", 50},
    {"sng_E5024.adx", 51},
    {"E5024.sfd", 51},
    {"sng_E8003.adx", 52},
    {"E8003.sfd", 52},
    {"sng_E8201.adx", 53},
    {"E8201.sfd", 53},
    {"sng_EV_music2.adx", 54},
    {"sng_EV_music3.adx", 54},
};

int UnkRecord_801E5684::fn_801E5700() const {
    int count = 0;
    for (int i = 0; i < 5; i++) {
        if (field_0x4C[i] != -1) {
            count++;
        }
    }
    return count;
}

/* Matching workaround: stands in for a function that the linker removed. This file has the first
 * copies of BitSet<u16>'s Reset and Set (0x801E5810 and 0x801E5828 in USA (GUPE8P)), but none of
 * its remaining functions calls them. The PS2 release (SLUS-21261) has the two copies here as well.
 * Revisit if a build that keeps the function turns up. */
void UnkDeadStripped_801E5810(BitSet<u16> *flags, int bit, bool value) {
    if (value) {
        flags->Set(bit);
    } else {
        flags->Reset(bit);
    }
}

UnkObject_800BB74C::UnkObject_800BB74C() {
    fn_801E51E4(0);
}

void UnkObject_800BB74C::fn_801E51E4(const UnkObject_801E55E0 *source) {
    if (source != 0) {
        memcpy(&field_0x0, source, sizeof(UnkObject_801E55E0));
    } else {
        memset(&field_0x0, 0, sizeof(UnkObject_801E55E0));
        field_0x0.field_0x30.progress.field_0x4[0] = Stage::City1;
        field_0x0.field_0x18.language = g_gameState.languageSettings.language;
        field_0x0.field_0x18.field_0x4 = g_gameState.languageSettings.voiceLanguage;
        field_0x0.field_0x18.field_0x8 = g_gameState.soundMode.mode;
        field_0x0.field_0x18.field_0xC = g_gameState.optionFlags.IsRumbleEnabled();
    }

    for (int stage = 0; stage < Stage::Count; stage++) {
        for (int part = 0; part < 3; part++) {
            field_0x0.field_0x30.field_0x78[stage].field_0x4[part].rank = RANK_E;
            field_0x0.field_0x30.field_0x78[stage].field_0x4[part].field_0x8 =
                UnkGameTime_801E45A4(99, 59, 99);
        }

        for (int i = 0; i < 5; i++) {
            field_0x0.field_0x30.field_0x78[stage].field_0x4C[i] = -1;
        }
    }

    field_0x1F5C = field_0x0;
}

extern "C" {

bool fn_801E515C(UnkObject_800BB74C *object, s8 *entries, int row) {
    if (row < 0 || row >= 326) {
        return false;
    }

    /* Seven separate byte copies in the original (0x801E5190 to 0x801E51C8); measured, a loop
     * stays a loop and a record assignment calls memcpy. */
    entries[0] = l_rows[row][0];
    entries[1] = l_rows[row][1];
    entries[2] = l_rows[row][2];
    entries[3] = l_rows[row][3];
    entries[4] = l_rows[row][4];
    entries[5] = l_rows[row][5];
    entries[6] = l_rows[row][6];
    return object->field_0x0.field_0x30.field_0x16A0.Test(row);
}

Stage::Id fn_801E5140(int table, int index) {
    return l_routeStages[table][index];
}

int fn_801E5040(UnkObject_800BB74C *object) {
    UnkProgress_801E5040 *progress = &object->field_0x0.field_0x30.progress;

    for (int row = 0; row < 326; row++) {
        for (int i = 0; i < 7; i++) {
            /* Whether the stage that entry i selects is among the progress's. */
            bool found = false;

            for (int used = 0; used <= progress->field_0x0; used++) {
                if (progress->field_0x4[used] == l_routeStages[i][l_rows[row][i]]) {
                    if (progress->field_0x4[used] == Stage::BossEggmanRobbo_0614) {
                        if (progress->lastEndMode == StageBase::EndMode::Dark &&
                            l_rows[row][i] == 4) {
                            found = true;
                            break;
                        }
                        if (progress->lastEndMode == StageBase::EndMode::Hero &&
                            l_rows[row][i] == 5) {
                            found = true;
                            break;
                        }
                    } else {
                        found = true;
                        break;
                    }
                }
            }

            /* The original leaves the entry loop for the next row from here and returns the row
             * straight after the loop, without a second test (0x801E5104 and 0x801E511C in the USA
             * release); measured, testing a flag or the entry count after the loop adds that
             * test. */
            if (!found) {
                goto next_row;
            }
        }
        return row;

    next_row:;
    }
    return -1;
}

int fn_801E5038(UnkObject_800BB74C * /* object, not read */) {
    return 55;
}

const char *fn_801E4FE0(UnkObject_800BB74C *object, u32 index) {
    if (index < 55 && object->field_0x0.field_0x30.field_0x16E4.Test(index)) {
        return l_bgmNames[index];
    }
    return 0;
}

void fn_801E4F70(UnkObject_800BB74C *object, const char *name) {
    for (u32 i = 0; i < 78; i++) {
        if (strcmp(name, l_nameNumbers[i].name) == 0) {
            object->field_0x0.field_0x30.field_0x16E4.Set(l_nameNumbers[i].number);
        }
    }
}

} // extern "C"
