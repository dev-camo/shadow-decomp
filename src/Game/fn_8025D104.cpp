#include "Game/StageSequenceManager.h"
#include "Game/UnkManager_80014B90.h"
#include "Game/UnkManager_801D3140.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/fn_80050BA0.h"
#include <cstring>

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
static const EventMovie *s_eventMovies[86] = {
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

/* The event movies of one stage transition (placeholder name). */
struct StageMovies {
    /* 0x00 */ s32 prevStage;
    /* 0x04 */ s32 nextStage;
    /* 0x08 */ s32 condition;
    /* 0x0C */ const EventMovie *movies[2][7];
};

/* Event movies of the stage transitions (fn_8025D504): from the stage in prevStage (-1 for none) to
 * nextStage, under a condition (0 always, 1 or 2 a value of
 * UnkObject_800BB74C::Instance()->field_0x98, see fn_8025D504), the movies queued with kind 0 and
 * with kind 1. Kept non-const (with s_goalEvents and s_alternateGoalEvents below) so they stay in
 * writable .data as in the original. */
static StageMovies s_stageMovies[65] = {
    {-1, 5, 0, {{&s_eventMovieBit0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {5, 6, 0, {{&s_eventMovieBit1, &s_eventMovieBit2, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {5,
     7,
     0,
     {{&s_eventMovieBit1, &s_eventMovieBit3, &s_eventMovieBit4, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {5, 8, 0, {{&s_eventMovieBit1, &s_eventMovieBit5, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {6, 9, 0, {{&s_eventMovieBit7, &s_eventMovieBit8, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {6, 10, 0, {{&s_eventMovieBit7, &s_eventMovieBit10, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {7, 9, 0, {{&s_eventMovieBit7, &s_eventMovieBit8, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {7, 10, 0, {{&s_eventMovieBit7, &s_eventMovieBit10, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {7, 11, 0, {{&s_eventMovieBit7, &s_eventMovieBit11, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {8, 28, 0, {{&s_eventMovieBit6, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {28, 10, 0, {{&s_eventMovieBit7, &s_eventMovieBit10, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {28, 11, 0, {{&s_eventMovieBit7, &s_eventMovieBit11, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {9, 29, 0, {{&s_eventMovieBit9, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {29, 12, 0, {{&s_eventMovieBit12, &s_eventMovieBit13, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {29, 13, 0, {{&s_eventMovieBit15, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {29, 14, 0, {{&s_eventMovieBit17, &s_eventMovieBit18, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {10, 13, 0, {{&s_eventMovieBit14, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {10, 14, 0, {{&s_eventMovieBit17, &s_eventMovieBit18, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {10, 15, 0, {{&s_eventMovieBit19, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {11, 14, 0, {{&s_eventMovieBit17, &s_eventMovieBit18, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {11, 15, 0, {{&s_eventMovieBit19, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {11, 16, 0, {{&s_eventMovieBit21, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {12, 17, 0, {{&s_eventMovieBit23, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {12, 18, 0, {{&s_eventMovieBit29, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {13, 30, 0, {{&s_eventMovieBit16, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {30, 17, 0, {{&s_eventMovieBit23, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {30, 18, 0, {{&s_eventMovieBit29, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {30, 19, 0, {{&s_eventMovieBit30, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {14, 18, 0, {{&s_eventMovieBit29, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {14, 19, 0, {{&s_eventMovieBit30, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {14, 20, 0, {{&s_eventMovieBit32, &s_eventMovieBit33, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {15, 31, 0, {{&s_eventMovieBit20, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {31, 19, 0, {{&s_eventMovieBit30, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {31, 20, 0, {{&s_eventMovieBit32, &s_eventMovieBit33, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {31,
     21,
     0,
     {{&s_eventMovieBit34, &s_eventMovieBit35, &s_eventMovieBit36, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {16, 32, 0, {{&s_eventMovieBit22, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {32, 20, 0, {{&s_eventMovieBit32, &s_eventMovieBit33, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {32,
     21,
     0,
     {{&s_eventMovieBit34, &s_eventMovieBit35, &s_eventMovieBit36, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {17, 33, 0, {{&s_eventMovieBit24, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {33,
     22,
     0,
     {{&s_eventMovieBit25, &s_eventMovieBit26, &s_eventMovieBit27, &s_eventMovieBit28,
       &s_eventMovieBit37, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {33,
     23,
     0,
     {{&s_eventMovieBit25, &s_eventMovieBit26, &s_eventMovieBit27, &s_eventMovieBit38,
       &s_eventMovieBit39, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {18, 22, 0, {{&s_eventMovieBit37, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {18, 23, 0, {{&s_eventMovieBit40, &s_eventMovieBit39, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {18, 24, 0, {{&s_eventMovieBit42, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {19, 34, 0, {{&s_eventMovieBit31, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {34, 23, 0, {{&s_eventMovieBit41, &s_eventMovieBit39, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {34, 24, 0, {{&s_eventMovieBit43, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {34,
     25,
     0,
     {{&s_eventMovieBit45, &s_eventMovieBit46, &s_eventMovieBit47, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {20, 24, 0, {{&s_eventMovieBit44, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {20,
     25,
     0,
     {{&s_eventMovieBit45, &s_eventMovieBit46, &s_eventMovieBit47, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {20, 26, 0, {{&s_eventMovieBit48, &s_eventMovieBit49, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {21,
     25,
     0,
     {{&s_eventMovieBit45, &s_eventMovieBit46, &s_eventMovieBit47, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {21, 26, 0, {{&s_eventMovieBit48, &s_eventMovieBit49, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0}}},
    {22, 36, 0, {{&s_eventMovieBit50, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit51, 0, 0, 0, 0, 0, 0}}},
    {22, 35, 0, {{&s_eventMovieBit52, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit53, 0, 0, 0, 0, 0, 0}}},
    {23, 38, 0, {{&s_eventMovieBit54, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit55, 0, 0, 0, 0, 0, 0}}},
    {23, 37, 0, {{&s_eventMovieBit56, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit57, 0, 0, 0, 0, 0, 0}}},
    {24, 39, 1, {{&s_eventMovieBit58, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit59, 0, 0, 0, 0, 0, 0}}},
    {24, 39, 0, {{&s_eventMovieBit60, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit61, 0, 0, 0, 0, 0, 0}}},
    {25, 40, 0, {{&s_eventMovieBit62, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit63, 0, 0, 0, 0, 0, 0}}},
    {25, 41, 0, {{&s_eventMovieBit64, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit65, 0, 0, 0, 0, 0, 0}}},
    {26, 43, 0, {{&s_eventMovieBit66, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit67, 0, 0, 0, 0, 0, 0}}},
    {26, 42, 0, {{&s_eventMovieBit68, 0, 0, 0, 0, 0, 0}, {&s_eventMovieBit69, 0, 0, 0, 0, 0, 0}}},
    {-1,
     27,
     0,
     {{&s_eventMovieBit70, &s_eventMovieBit71, &s_eventMovieBit72, &s_eventMovieBit73,
       &s_eventMovieBit74, &s_eventMovieBit75, 0},
      {0, 0, 0, 0, 0, 0, 0}}},
    {27,
     44,
     0,
     {{&s_eventMovieBit76, &s_eventMovieBit77, &s_eventMovieBit78, &s_eventMovieBit79,
       &s_eventMovieBit80, &s_eventMovieBit81, 0},
      {&s_eventMovieBit82, &s_eventMovieBit83, &s_eventMovieBit84, &s_eventMovieBit85, 0, 0, 0}}},
};

/* The goal event of each of the 13 goal kinds (fn_8025D2C4) for each value of the stage record's
 * field_0x4C (0 when the kind has none there). */
static s32 s_goalEvents[13][8] = {
    {900, 0, 800, 801, 901, 802, 0, 803},   {902, 0, 809, 810, 903, 811, 812, 813},
    {922, 0, 0, 0, 923, 821, 0, 0},         {914, 0, 0, 817, 915, 0, 818, 819},
    {904, 0, 0, 0, 905, 0, 0, 0},           {920, 0, 0, 814, 921, 0, 815, 816},
    {918, 0, 0, 0, 919, 822, 823, 824},     {924, 0, 0, 0, 925, 0, 825, 826},
    {912, 0, 0, 0, 913, 0, 0, 0},           {916, 0, 0, 0, 917, 0, 0, 0},
    {906, 0, 0, 0, 907, 0, 0, 0},           {910, 0, 0, 0, 911, 0, 820, 0},
    {908, 0, 804, 805, 909, 806, 807, 808},
};

/* The goal events chosen by bit 0 of the frame counter when bit 2 of the stage record's
 * field_0x8 is set (fn_8025D2C4); only the second of each pair is read. */
static s32 s_alternateGoalEvents[2][2] = {{950, 960}, {951, 961}};

/* Set while fn_8025D144 or fn_8025D1C4 searches the records (name inferred; nothing in this file
 * reads it). fn_8025D1C4 leaves it set when every record is taken. */
static bool s_searching;

/* Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */

void fn_8025D6FC(UnkManager_801D3140 *manager) {
    manager->m_entries.clear();
}

void fn_8025D504(UnkManager_801D3140 *manager, s32 prevStage, s32 nextStage) {
    if (lbl_8057D6A0.field_0xCC.field_0x4) {
        return;
    }
    if (lbl_8057D6A0.field_0xCC.field_0x0 != StageSequence::Manager::MODE_STORY &&
        lbl_8057D6A0.field_0xCC.field_0x0 != StageSequence::Manager::MODE_FLASHBACK) {
        return;
    }
    u32 index;
    for (index = 0; index < 65; index++) {
        if (prevStage == s_stageMovies[index].prevStage &&
            nextStage == s_stageMovies[index].nextStage) {
            if (s_stageMovies[index].condition == 0) {
                break;
            }
            if (s_stageMovies[index].condition == 1 &&
                UnkObject_800BB74C::Instance()->field_0x0.field_0x30.progress.field_0x68 == 3) {
                break;
            }
            if (s_stageMovies[index].condition == 2 &&
                UnkObject_800BB74C::Instance()->field_0x0.field_0x30.progress.field_0x68 == 5) {
                break;
            }
        }
    }
    if (index == 65) {
        /* Two calls whose results are not used. */
        UnkObject_800B74B4::Instance();
        UnkObject_800B74B4::Instance();
        return;
    }
    int i;
    for (i = 0; i < 7; i++) {
        if (s_stageMovies[index].movies[0][i] != 0) {
            UnkEntry_801D3140 entry;
            entry.movie = *s_stageMovies[index].movies[0][i];
            entry.kind = 0;
            manager->m_entries.push_back(entry);
        }
    }
    for (i = 0; i < 7; i++) {
        if (s_stageMovies[index].movies[1][i] != 0) {
            UnkEntry_801D3140 entry;
            entry.movie = *s_stageMovies[index].movies[1][i];
            entry.kind = 1;
            manager->m_entries.push_back(entry);
        }
    }
}

bool fn_8025D41C(UnkManager_801D3140 *manager, UnkEntry_801D3140 *outEntry, int filter, bool pop) {
    if (lbl_8057D6A0.field_0xCC.field_0x4) {
        return false;
    }
    if (lbl_8057D6A0.field_0xCC.field_0x0 == StageSequence::Manager::MODE_STORY ||
        lbl_8057D6A0.field_0xCC.field_0x0 == StageSequence::Manager::MODE_FLASHBACK) {
        if (manager->m_entries.empty()) {
            return false;
        }
        std::vector<UnkEntry_801D3140>::iterator entry = manager->m_entries.begin();
        if (filter == 2 || filter == entry->kind) {
            if (outEntry != 0) {
                *outEntry = *entry;
            }
            if (pop) {
                manager->m_entries.erase(entry);
            }
            return true;
        }
    }
    return false;
}

void fn_8025D38C(UnkManager_801D3140 *manager, s32 value) {
    for (std::vector<UnkEntry_801D3140>::iterator entry = manager->m_entries.begin();
         entry != manager->m_entries.end(); entry++) {
        entry->kind = value;
    }
}

int fn_8025D2C4(UnkManager_801D3140 *manager, int arg1) {
    if (arg1 < 0 || arg1 > 12) {
        arg1 = 0;
    }
    const UnkRecord_80176C3C *record = UnkObject_800B74B4::Instance()->FindRecord(-1);
    if (record != 0) {
        if (record->field_0x8 & 4) {
            return s_alternateGoalEvents[lbl_8057D6A0.field_0x88.field_0x0 & 1][1];
        }
        if (record->field_0x8 & 8) {
            return 926;
        }
        int column = UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x4C;
        int event = s_goalEvents[arg1][column];
        if (event == 0) {
            event = 900;
        }
        return event;
    }
    return 0;
}

int fn_8025D280(s32 eventId) {
    for (int bit = 0; bit < 86; bit++) {
        if (eventId == s_eventMovies[bit]->eventId) {
            return bit;
        }
    }
    return -1;
}

UnkManager_80014B90::UnkManager_80014B90() {
    m_next = 0;
    memset(m_records, 0, sizeof(m_records));
}

bool fn_8025D1C4(UnkManager_80014B90 *manager, void *owner, int arg2, const char *name) {
#if !defined(VERSION_GUPE8P)
    fn_80050C40();
#endif
    s_searching = true;
    int start = manager->m_next;
    do {
        if (!manager->m_records[manager->m_next].m_used) {
            manager->m_records[manager->m_next].m_used = 1;
            UnkManagerRecord_80014B90 *record = &manager->m_records[manager->m_next];
            record->m_owner = owner;
            record->field_0x8 = arg2;
#if !defined(VERSION_GUPE8P)
            fn_80050BF8();
#endif
            s_searching = false;
            return true;
        }
        manager->m_next++;
        if (manager->m_next >= 128) {
            manager->m_next = 0;
        }
    } while (manager->m_next != start);
#if !defined(VERSION_GUPE8P)
    fn_80050BF8();
#endif
    return false;
}

bool fn_8025D144(UnkManager_80014B90 *manager, void *owner) {
#if !defined(VERSION_GUPE8P)
    fn_80050C40();
#endif
    s_searching = true;
    int start = manager->m_next;
    do {
        UnkManagerRecord_80014B90 *record = &manager->m_records[manager->m_next];
        if (record->m_used && record->m_owner == owner) {
            record->m_used = 0;
#if !defined(VERSION_GUPE8P)
            fn_80050BF8();
#endif
            s_searching = false;
            return true;
        }
        manager->m_next++;
        //! @bug Index 128 is one past the records; the next search reads past them once (the
        //! original compares with > here and with >= in fn_8025D1C4). Builds without
        //! SHADOW_MATCHING wrap at 128.
#ifdef SHADOW_MATCHING
        if (manager->m_next > 128) {
#else
        if (manager->m_next >= 128) {
#endif
            manager->m_next = 0;
        }
    } while (manager->m_next != start);
#if !defined(VERSION_GUPE8P)
    fn_80050BF8();
#endif
    s_searching = false;
    return false;
}

bool fn_8025D104(UnkManager_80014B90 *manager, int arg1) {
    for (int i = 0; i < 128; i++) {
        if (manager->m_records[i].m_used && arg1 == manager->m_records[i].field_0x8) {
            return true;
        }
    }
    return false;
}
