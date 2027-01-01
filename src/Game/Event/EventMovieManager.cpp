/* EventMovieManager (USA (GUPE8P) 0x8025D280-0x8025DBC0; file, class, entry, enum, and method
 * names inferred from EventMovie, the North American Xbox release message at 0x46DCF8, and the
 * callers). InitManager, whose functions stand directly before these on GameCube, is a separate
 * translation unit (in the North American Xbox release InitManager is at 0x1AE90..0x1AFDB while
 * EventMovieManager is at 0x226CB0..0x227418; in PS2 SLUS-21261 they are at 0x52CB60..0x52CDC4 and
 * 0x526480..). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Stage/StageSequenceManager.h"
#include "Game/Event/EventMovieManager.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/CharacterId.h"
#include "Game/Common/SaveData.h"

static const EventMovie s_eventMovieBit0 = {1001, 0};
static const EventMovie s_eventMovieBit1 = {1101, 904};
static const EventMovie s_eventMovieBit2 = {2001, 100};
static const EventMovie s_eventMovieBit3 = {2101, 100};
static const EventMovie s_eventMovieBit4 = {2102, 201};
static const EventMovie s_eventMovieBit5 = {2201, 100};
static const EventMovie s_eventMovieBit6 = {2211, 210};
static const EventMovie s_eventMovieBit7 = {2301, 902};
static const EventMovie s_eventMovieBit8 = {3001, 901};
static const EventMovie s_eventMovieBit9 = {3011, 310};
static const EventMovie s_eventMovieBit10 = {3101, 301};
static const EventMovie s_eventMovieBit11 = {3201, 302};
static const EventMovie s_eventMovieBit12 = {4001, 903};
static const EventMovie s_eventMovieBit13 = {4002, 400};
static const EventMovie s_eventMovieBit14 = {4101, 0};
static const EventMovie s_eventMovieBit15 = {4102, 0};
static const EventMovie s_eventMovieBit16 = {4111, 410};
static const EventMovie s_eventMovieBit17 = {4201, 0};
static const EventMovie s_eventMovieBit18 = {4202, 5};
static const EventMovie s_eventMovieBit19 = {4301, 901};
static const EventMovie s_eventMovieBit20 = {4311, 411};
static const EventMovie s_eventMovieBit21 = {4401, 904};
static const EventMovie s_eventMovieBit22 = {4411, 412};
static const EventMovie s_eventMovieBit23 = {5001, 906};
static const EventMovie s_eventMovieBit24 = {5011, 510};
static const EventMovie s_eventMovieBit25 = {5021, 400};
static const EventMovie s_eventMovieBit26 = {5022, 904};
static const EventMovie s_eventMovieBit27 = {5023, 903};
static const EventMovie s_eventMovieBit28 = {5024, 0};
static const EventMovie s_eventMovieBit29 = {5101, 902};
static const EventMovie s_eventMovieBit30 = {5201, 502};
static const EventMovie s_eventMovieBit31 = {5211, 511};
static const EventMovie s_eventMovieBit32 = {5301, 502};
static const EventMovie s_eventMovieBit33 = {5302, 906};
/* Bit 34 repeats bit 32's event (5301); no event id maps to it. */
static const EventMovie s_eventMovieBit34 = {5301, 502};
static const EventMovie s_eventMovieBit35 = {5402, 906};
static const EventMovie s_eventMovieBit36 = {5403, 905};
static const EventMovie s_eventMovieBit37 = {6001, 904};
static const EventMovie s_eventMovieBit38 = {6101, 905};
static const EventMovie s_eventMovieBit39 = {6102, 908};
static const EventMovie s_eventMovieBit40 = {6103, 501};
static const EventMovie s_eventMovieBit41 = {6104, 502};
static const EventMovie s_eventMovieBit42 = {6201, 501};
static const EventMovie s_eventMovieBit43 = {6202, 502};
static const EventMovie s_eventMovieBit44 = {6203, 503};
static const EventMovie s_eventMovieBit45 = {6301, 510};
static const EventMovie s_eventMovieBit46 = {6302, 907};
static const EventMovie s_eventMovieBit47 = {6303, 510};
static const EventMovie s_eventMovieBit48 = {6401, 905};
static const EventMovie s_eventMovieBit49 = {6402, 510};
static const EventMovie s_eventMovieBit50 = {7001, 611};
static const EventMovie s_eventMovieBit51 = {7011, 611};
static const EventMovie s_eventMovieBit52 = {7101, 610};
static const EventMovie s_eventMovieBit53 = {7111, 610};
static const EventMovie s_eventMovieBit54 = {7201, 613};
static const EventMovie s_eventMovieBit55 = {7211, 613};
static const EventMovie s_eventMovieBit56 = {7301, 612};
static const EventMovie s_eventMovieBit57 = {7311, 612};
static const EventMovie s_eventMovieBit58 = {7401, 614};
static const EventMovie s_eventMovieBit59 = {7411, 614};
static const EventMovie s_eventMovieBit60 = {7501, 614};
static const EventMovie s_eventMovieBit61 = {7511, 614};
static const EventMovie s_eventMovieBit62 = {7601, 615};
static const EventMovie s_eventMovieBit63 = {7611, 615};
static const EventMovie s_eventMovieBit64 = {7701, 616};
static const EventMovie s_eventMovieBit65 = {7711, 616};
static const EventMovie s_eventMovieBit66 = {7801, 618};
static const EventMovie s_eventMovieBit67 = {7811, 618};
static const EventMovie s_eventMovieBit68 = {7901, 617};
static const EventMovie s_eventMovieBit69 = {7911, 617};
static const EventMovie s_eventMovieBit70 = {8001, 100};
static const EventMovie s_eventMovieBit71 = {8002, 909};
static const EventMovie s_eventMovieBit72 = {8003, 0};
static const EventMovie s_eventMovieBit73 = {8004, 909};
static const EventMovie s_eventMovieBit74 = {8005, 907};
static const EventMovie s_eventMovieBit75 = {8006, 909};
static const EventMovie s_eventMovieBit76 = {8101, 910};
static const EventMovie s_eventMovieBit77 = {8102, 905};
static const EventMovie s_eventMovieBit78 = {8103, 910};
static const EventMovie s_eventMovieBit79 = {8104, 904};
static const EventMovie s_eventMovieBit80 = {8105, 909};
static const EventMovie s_eventMovieBit81 = {8106, 910};
static const EventMovie s_eventMovieBit82 = {8201, 0};
static const EventMovie s_eventMovieBit83 = {8202, 911};
static const EventMovie s_eventMovieBit84 = {8203, 904};
static const EventMovie s_eventMovieBit85 = {8204, 905};

/* The event movies with a bit in the save data, in bit order. */
static const EventMovie *s_eventMovies[EVENT_MOVIE_BIT_COUNT] = {
    &s_eventMovieBit0,  &s_eventMovieBit1,  &s_eventMovieBit2,  &s_eventMovieBit3,
    &s_eventMovieBit4,  &s_eventMovieBit5,  &s_eventMovieBit6,  &s_eventMovieBit7,
    &s_eventMovieBit8,  &s_eventMovieBit9,  &s_eventMovieBit10, &s_eventMovieBit11,
    &s_eventMovieBit12, &s_eventMovieBit13, &s_eventMovieBit14, &s_eventMovieBit15,
    &s_eventMovieBit16, &s_eventMovieBit17, &s_eventMovieBit18, &s_eventMovieBit19,
    &s_eventMovieBit20, &s_eventMovieBit21, &s_eventMovieBit22, &s_eventMovieBit23,
    &s_eventMovieBit24, &s_eventMovieBit25, &s_eventMovieBit26, &s_eventMovieBit27,
    &s_eventMovieBit28, &s_eventMovieBit29, &s_eventMovieBit30, &s_eventMovieBit31,
    &s_eventMovieBit32, &s_eventMovieBit33, &s_eventMovieBit34, &s_eventMovieBit35,
    &s_eventMovieBit36, &s_eventMovieBit37, &s_eventMovieBit38, &s_eventMovieBit39,
    &s_eventMovieBit40, &s_eventMovieBit41, &s_eventMovieBit42, &s_eventMovieBit43,
    &s_eventMovieBit44, &s_eventMovieBit45, &s_eventMovieBit46, &s_eventMovieBit47,
    &s_eventMovieBit48, &s_eventMovieBit49, &s_eventMovieBit50, &s_eventMovieBit51,
    &s_eventMovieBit52, &s_eventMovieBit53, &s_eventMovieBit54, &s_eventMovieBit55,
    &s_eventMovieBit56, &s_eventMovieBit57, &s_eventMovieBit58, &s_eventMovieBit59,
    &s_eventMovieBit60, &s_eventMovieBit61, &s_eventMovieBit62, &s_eventMovieBit63,
    &s_eventMovieBit64, &s_eventMovieBit65, &s_eventMovieBit66, &s_eventMovieBit67,
    &s_eventMovieBit68, &s_eventMovieBit69, &s_eventMovieBit70, &s_eventMovieBit71,
    &s_eventMovieBit72, &s_eventMovieBit73, &s_eventMovieBit74, &s_eventMovieBit75,
    &s_eventMovieBit76, &s_eventMovieBit77, &s_eventMovieBit78, &s_eventMovieBit79,
    &s_eventMovieBit80, &s_eventMovieBit81, &s_eventMovieBit82, &s_eventMovieBit83,
    &s_eventMovieBit84, &s_eventMovieBit85,
};

/* The event movies of one stage transition (name inferred). */
struct StageMovies {
    /* When the movies are shown: always, or only after the dark or the hero mission of the last
     * stage without a boss (StoryProgress::lastEndMode). An enumeration in the original too, as it
     * is a single byte in the PS2 release (SLUS-21261, table at 0x7CC820); the names are
     * inferred. */
    enum Condition { CONDITION_NONE, CONDITION_DARK, CONDITION_HERO };

    /* 0x00 */ Stage::Id prevStage;
    /* 0x04 */ Stage::Id nextStage;
    /* 0x08 */ Condition condition;
    /* 0x0C */ const EventMovie *movies[2][7];
};

/* Event movies of the stage transitions (QueueStageMovies): from prevStage (Stage::None for none)
 * to nextStage, under a condition, the movies queued with EVENT_MOVIE_PRE_STAGE and
 * EVENT_MOVIE_POST_STAGE. Kept non-const (with s_goalEvents and s_alternateGoalEvents below) so
 * they stay in writable .data as in the original. Laid out by hand to keep each transition
 * together. */
// clang-format off
static StageMovies s_stageMovies[65] = {
    {Stage::None, Stage::City1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::City1, Stage::Circuit, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit1, &s_eventMovieBit2, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::City1, Stage::Canyon1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit1, &s_eventMovieBit3, &s_eventMovieBit4, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::City1, Stage::Highway, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit1, &s_eventMovieBit5, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Circuit, Stage::HorrorCastle, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit7, &s_eventMovieBit8, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Circuit, Stage::PrisonIsland, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit7, &s_eventMovieBit10, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Canyon1, Stage::HorrorCastle, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit7, &s_eventMovieBit8, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Canyon1, Stage::PrisonIsland, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit7, &s_eventMovieBit10, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Canyon1, Stage::Circus, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit7, &s_eventMovieBit11, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Highway, Stage::BossBK1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit6, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossBK1, Stage::PrisonIsland, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit7, &s_eventMovieBit10, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossBK1, Stage::Circus, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit7, &s_eventMovieBit11, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::HorrorCastle, Stage::BossEggMeka1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit9, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossEggMeka1, Stage::City2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit12, &s_eventMovieBit13, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossEggMeka1, Stage::ARKPast1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit15, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossEggMeka1, Stage::Canyon2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit17, &s_eventMovieBit18, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::PrisonIsland, Stage::ARKPast1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit14, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::PrisonIsland, Stage::Canyon2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit17, &s_eventMovieBit18, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::PrisonIsland, Stage::EWorld, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit19, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Circus, Stage::Canyon2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit17, &s_eventMovieBit18, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Circus, Stage::EWorld, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit19, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Circus, Stage::Ruins, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit21, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::City2, Stage::ARKRuins1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit23, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::City2, Stage::Sky, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit29, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::ARKPast1, Stage::BossGUN1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit16, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossGUN1, Stage::ARKRuins1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit23, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossGUN1, Stage::Sky, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit29, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossGUN1, Stage::Jungle, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit30, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Canyon2, Stage::Sky, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit29, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Canyon2, Stage::Jungle, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit30, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Canyon2, Stage::Space, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit32, &s_eventMovieBit33, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::EWorld, Stage::BossEggMeka2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit20, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossEggMeka2, Stage::Jungle, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit30, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossEggMeka2, Stage::Space, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit32, &s_eventMovieBit33, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossEggMeka2, Stage::ARKPast2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit34, &s_eventMovieBit35, &s_eventMovieBit36, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Ruins, Stage::BossBK2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit22, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossBK2, Stage::Space, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit32, &s_eventMovieBit33, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossBK2, Stage::ARKPast2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit34, &s_eventMovieBit35, &s_eventMovieBit36, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::ARKRuins1, Stage::BossGUN2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit24, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossGUN2, Stage::GunsBase, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit25, &s_eventMovieBit26, &s_eventMovieBit27, &s_eventMovieBit28,
       &s_eventMovieBit37, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossGUN2, Stage::DoomsBase1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit25, &s_eventMovieBit26, &s_eventMovieBit27, &s_eventMovieBit38,
       &s_eventMovieBit39, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Sky, Stage::GunsBase, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit37, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Sky, Stage::DoomsBase1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit40, &s_eventMovieBit39, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Sky, Stage::EggmansBase, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit42, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Jungle, Stage::BossEggMeka3, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit31, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossEggMeka3, Stage::DoomsBase1, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit41, &s_eventMovieBit39, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossEggMeka3, Stage::EggmansBase, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit43, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::BossEggMeka3, Stage::ARKRuins2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit45, &s_eventMovieBit46, &s_eventMovieBit47, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Space, Stage::EggmansBase, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit44, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Space, Stage::ARKRuins2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit45, &s_eventMovieBit46, &s_eventMovieBit47, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::Space, Stage::DoomsBase2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit48, &s_eventMovieBit49, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::ARKPast2, Stage::ARKRuins2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit45, &s_eventMovieBit46, &s_eventMovieBit47, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::ARKPast2, Stage::DoomsBase2, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit48, &s_eventMovieBit49, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::GunsBase, Stage::BossSonic_0611, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit50, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit51, 0, 0, 0, 0, 0, 0}}},
    {Stage::GunsBase, Stage::BossBlack_0610, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit52, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit53, 0, 0, 0, 0, 0, 0}}},
    {Stage::DoomsBase1, Stage::BossSonic_0613, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit54, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit55, 0, 0, 0, 0, 0, 0}}},
    {Stage::DoomsBase1, Stage::BossEggmanRobbo_0612, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit56, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit57, 0, 0, 0, 0, 0, 0}}},
    {Stage::EggmansBase, Stage::BossEggmanRobbo_0614, StageMovies::CONDITION_DARK,
     {{&s_eventMovieBit58, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit59, 0, 0, 0, 0, 0, 0}}},
    {Stage::EggmansBase, Stage::BossEggmanRobbo_0614, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit60, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit61, 0, 0, 0, 0, 0, 0}}},
    {Stage::ARKRuins2, Stage::BossEggmanRobbo_0615, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit62, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit63, 0, 0, 0, 0, 0, 0}}},
    {Stage::ARKRuins2, Stage::BossBlack_0616, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit64, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit65, 0, 0, 0, 0, 0, 0}}},
    {Stage::DoomsBase2, Stage::BossSonic_0618, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit66, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit67, 0, 0, 0, 0, 0, 0}}},
    {Stage::DoomsBase2, Stage::BossBlack_0617, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit68, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit69, 0, 0, 0, 0, 0, 0}}},
    {Stage::None, Stage::DoomsCore, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit70, &s_eventMovieBit71, &s_eventMovieBit72, &s_eventMovieBit73,
       &s_eventMovieBit74, &s_eventMovieBit75, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {Stage::DoomsCore, Stage::BossLast, StageMovies::CONDITION_NONE,
     {{&s_eventMovieBit76, &s_eventMovieBit77, &s_eventMovieBit78, &s_eventMovieBit79,
       &s_eventMovieBit80, &s_eventMovieBit81, 0},
      {&s_eventMovieBit82, &s_eventMovieBit83, &s_eventMovieBit84, &s_eventMovieBit85, 0, 0, 0}}},
};
// clang-format on

/* The goal events (GetGoalEventId): a row for each character that Shadow meets at the goal
 * (CharacterId, CHARACTER_NONE to CHARACTER_DOOMS_EYE) and a column for each Chaos Emerald
 * (ChaosEmerald::Id); 0 where there is none. The archives of the events have the models of that
 * character and that emerald. */
static s32 s_goalEvents[13][8] = {
    {900, 0, 800, 801, 901, 802, 0, 803},   /* Shadow alone */
    {902, 0, 809, 810, 903, 811, 812, 813}, /* Sonic */
    {922, 0, 0, 0, 923, 821, 0, 0},         /* Tails */
    {914, 0, 0, 817, 915, 0, 818, 819},     /* Knuckles */
    {904, 0, 0, 0, 905, 0, 0, 0},           /* Amy */
    {920, 0, 0, 814, 921, 0, 815, 816},     /* Rouge */
    {918, 0, 0, 0, 919, 822, 823, 824},     /* Omega */
    {924, 0, 0, 0, 925, 0, 825, 826},       /* Vector */
    {912, 0, 0, 0, 913, 0, 0, 0},           /* Espio */
    {916, 0, 0, 0, 917, 0, 0, 0},           /* Maria */
    {906, 0, 0, 0, 907, 0, 0, 0},           /* Charmy */
    {910, 0, 0, 0, 911, 0, 820, 0},         /* Eggman's monitor */
    {908, 0, 804, 805, 909, 806, 807, 808}, /* Doom's Eye */
};

/* The goal events of the stages for two players, chosen by bit 0 of the frame counter
 * (GetGoalEventId); only the second of each pair is read. */
static s32 s_alternateGoalEvents[2][2] = {{950, 960}, {951, 961}};

void EventMovieManager::Clear() {
    m_entries.clear();
}

void EventMovieManager::QueueStageMovies(Stage::Id prevStage, Stage::Id nextStage) {
    if (g_gameState.sequence.stageMoviesDisabled) {
        return;
    }
    if (g_gameState.sequence.mode != StageSequence::MODE_STORY &&
        g_gameState.sequence.mode != StageSequence::MODE_FLASHBACK) {
        return;
    }
    u32 index;
    for (index = 0; index < 65; index++) {
        if (prevStage == s_stageMovies[index].prevStage &&
            nextStage == s_stageMovies[index].nextStage) {
            if (s_stageMovies[index].condition == StageMovies::CONDITION_NONE) {
                break;
            }
            if (s_stageMovies[index].condition == StageMovies::CONDITION_DARK &&
                SaveData::Instance()->m_current.game.progress.lastEndMode ==
                    StageBase::EndMode::Dark) {
                break;
            }
            if (s_stageMovies[index].condition == StageMovies::CONDITION_HERO &&
                SaveData::Instance()->m_current.game.progress.lastEndMode ==
                    StageBase::EndMode::Hero) {
                break;
            }
        }
    }
    if (index == 65) {
        /* Two calls whose results are not used. */
        StageInfoTable::Instance();
        StageInfoTable::Instance();
        return;
    }
    int i;
    for (i = 0; i < 7; i++) {
        if (s_stageMovies[index].movies[0][i]) {
            EventMovieEntry entry;
            entry.movie = *s_stageMovies[index].movies[0][i];
            entry.kind = EVENT_MOVIE_PRE_STAGE;
            m_entries.push_back(entry);
        }
    }
    for (i = 0; i < 7; i++) {
        if (s_stageMovies[index].movies[1][i]) {
            EventMovieEntry entry;
            entry.movie = *s_stageMovies[index].movies[1][i];
            entry.kind = EVENT_MOVIE_POST_STAGE;
            m_entries.push_back(entry);
        }
    }
}

bool EventMovieManager::GetNext(EventMovieEntry *outEntry, EventMovieKind filter, bool pop) {
    if (g_gameState.sequence.stageMoviesDisabled) {
        return false;
    }
    if (g_gameState.sequence.mode == StageSequence::MODE_STORY ||
        g_gameState.sequence.mode == StageSequence::MODE_FLASHBACK) {
        if (m_entries.empty()) {
            return false;
        }
        std::vector<EventMovieEntry>::iterator entry = m_entries.begin();
        if (filter == EVENT_MOVIE_ANY || filter == entry->kind) {
            if (outEntry) {
                *outEntry = *entry;
            }
            if (pop) {
                m_entries.erase(entry);
            }
            return true;
        }
    }
    return false;
}

void EventMovieManager::SetAllKinds(EventMovieKind kind) {
    for (std::vector<EventMovieEntry>::iterator entry = m_entries.begin(); entry != m_entries.end();
         entry++) {
        entry->kind = kind;
    }
}

int EventMovieManager::GetGoalEventId(int character) {
    if (character < CHARACTER_NONE || character > CHARACTER_DOOMS_EYE) {
        character = CHARACTER_NONE;
    }
    const StageInfo *record = StageInfoTable::Instance()->FindRecord(-1);
    if (record) {
        if (record->flags & StageInfo::FLAG_TWO_PLAYER) {
            return s_alternateGoalEvents[g_gameState.clock.frameCount & 1][1];
        }
        if (record->flags & StageInfo::FLAG_LAST_BOSS) {
            return 926;
        }
        ChaosEmerald::Id emerald = StageInfoTable::Instance()->FindRecord(-1)->chaosEmerald;
        int event = s_goalEvents[character][emerald];
        if (event == 0) {
            event = 900;
        }
        return event;
    }
    return 0;
}

EventMovieBit EventMovieManager::GetMovieBit(s32 eventId) {
    for (int bit = 0; bit < EVENT_MOVIE_BIT_COUNT; bit++) {
        if (eventId == s_eventMovies[bit]->eventId) {
            return static_cast<EventMovieBit>(bit);
        }
    }
    return EVENT_MOVIE_BIT_NONE;
}
