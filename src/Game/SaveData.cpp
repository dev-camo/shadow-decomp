#include <cstring>
#include "Game/GameState.h"
#include "Game/SaveData.h"

/* The save data: the player's progress, results and options, with the tables of the routes through
 * the story and of the sound list (USA (GUPE8P) 0x801E4F70 to 0x801E5840). File name inferred from
 * the class: in the North American Xbox release, which links the files of a folder in alphabetical
 * order, this one (0x5BC20) stands between RenderStatic.cpp and ScoreData.cpp. Definitions are in
 * reverse address order because MWCC with -inline deferred emits functions last-defined first. */

/* The routes through the story: for each step the branch that the route takes, an index into
 * s_routeStages[step]. */
static const s8 s_routes[SaveData::ROUTE_COUNT][SaveData::ROUTE_STEP_COUNT] = {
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

/* The stages to which the branches of each step lead, Stage::None behind the last branch. The
 * branches of the last step are the ten endings, each with its boss. */
static Stage::Id s_routeStages[SaveData::ROUTE_STEP_COUNT][10] = {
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

/* The BGM file of each entry of the sound list. */
static const char *s_audioNames[SaveData::AUDIO_COUNT] = {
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

/* A BGM or movie file and the entry of the sound list whose flag it sets (names inferred). */
struct AudioFile {
    /* 0x0 */ const char *name;
    /* 0x4 */ s32 index;
};

static const AudioFile s_audioFiles[] = {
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

int StageRecord::GetSecretKeyCount() const {
    int count = 0;
    for (int i = 0; i < 5; i++) {
        if (secretKeys[i] != -1) {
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

SaveData::SaveData() {
    Init(0);
}

void SaveData::Init(const SAVEDATA *source) {
    if (source != 0) {
        memcpy(&m_current, source, sizeof(SAVEDATA));
    } else {
        memset(&m_current, 0, sizeof(SAVEDATA));
        m_current.game.progress.route[0] = Stage::City1;
        m_current.system.language = g_gameState.languageSettings.language;
        m_current.system.voiceLanguage = g_gameState.languageSettings.voiceLanguage;
        m_current.system.soundMode = g_gameState.soundMode.mode;
        m_current.system.isRumbleEnabled = g_gameState.optionFlags.IsRumbleEnabled();
    }

    for (int stage = 0; stage < Stage::Count; stage++) {
        for (int mission = 0; mission < Mission::Type::Count; mission++) {
            m_current.game.stageRecords[stage].missions[mission].rank = RANK_E;
            m_current.game.stageRecords[stage].missions[mission].bestTime =
                UnkGameTime_801E45A4(99, 59, 99);
        }

        for (int i = 0; i < 5; i++) {
            m_current.game.stageRecords[stage].secretKeys[i] = -1;
        }
    }

    m_announced = m_current;
}

bool SaveData::GetRoute(s8 *branches, int routeId) const {
    if (routeId < 0 || routeId >= ROUTE_COUNT) {
        return false;
    }

    /* Seven separate byte copies in the original (0x801E5190 to 0x801E51C8); measured, a loop
     * stays a loop and a record assignment calls memcpy. */
    branches[0] = s_routes[routeId][0];
    branches[1] = s_routes[routeId][1];
    branches[2] = s_routes[routeId][2];
    branches[3] = s_routes[routeId][3];
    branches[4] = s_routes[routeId][4];
    branches[5] = s_routes[routeId][5];
    branches[6] = s_routes[routeId][6];
    return m_current.game.clearedRoutes.Test(routeId);
}

Stage::Id SaveData::GetRouteStage(int step, int branch) {
    return s_routeStages[step][branch];
}

int SaveData::FindRoute() {
    StoryProgress *progress = &m_current.game.progress;

    for (int routeId = 0; routeId < ROUTE_COUNT; routeId++) {
        for (int step = 0; step < ROUTE_STEP_COUNT; step++) {
            /* Whether progress->route has the stage of this step. */
            bool found = false;

            for (int i = 0; i <= progress->clearedStageCount; i++) {
                if (progress->route[i] == s_routeStages[step][s_routes[routeId][step]]) {
                    if (progress->route[i] == Stage::BossEggmanRobbo_0614) {
                        if (progress->lastEndMode == StageBase::EndMode::Dark &&
                            s_routes[routeId][step] == 4) {
                            found = true;
                            break;
                        }
                        if (progress->lastEndMode == StageBase::EndMode::Hero &&
                            s_routes[routeId][step] == 5) {
                            found = true;
                            break;
                        }
                    } else {
                        found = true;
                        break;
                    }
                }
            }

            /* The original leaves the loop over the steps for the next route from here and returns
             * the route straight after that loop, without a second test (0x801E5104 and 0x801E511C
             * in the USA release); measured, testing a flag or the number of the step after the
             * loop adds that test. */
            if (!found) {
                goto next_route;
            }
        }
        return routeId;

    next_route:;
    }
    return -1;
}

int SaveData::GetAudioCount() const {
    return AUDIO_COUNT;
}

const char *SaveData::GetAudioName(u32 index) const {
    if (index < AUDIO_COUNT && m_current.game.audioFlags.Test(index)) {
        return s_audioNames[index];
    }
    return 0;
}

void SaveData::SetAudioFlag(const char *name) {
    for (u32 i = 0; i < sizeof(s_audioFiles) / sizeof(s_audioFiles[0]); i++) {
        if (strcmp(name, s_audioFiles[i].name) == 0) {
            m_current.game.audioFlags.Set(s_audioFiles[i].index);
        }
    }
}
