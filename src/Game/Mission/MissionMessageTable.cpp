/* The mission message lists and their lookups (file, table and struct names inferred; see
 * Message.h). The lists, the two tables of 41 entries that point at them and the functions are
 * in address order of the data, with the functions in reverse order (deferred inlining emits
 * functions last-defined first). The values are the original's; their meanings are described at
 * MessageRecord. s_enemyMessages is shared by the 11 Kind::Enemy ids in MissionFactory. */
#include "Game/Mission/Message.h"
#include "Game/GameState/GameState.h"
#include "layout_check.h"

using Mission::MessageRecord;
namespace Type = Mission::Type;

/* One entry of the two list tables: a mission's message records and how many there are
 * (name inferred). */
struct MessageList {
    const MessageRecord *records;
    u32 count;
};
CHECK_SIZEOF(MessageList, 0x8);

static const MessageRecord s_enemyMessages[6] = {
    {711, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {712, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.25f, Type::None},
    {713, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.5f, Type::None},
    {714, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.75f, Type::None},
    {715, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FROM_END, 1, 0.0f, Type::None},
    {716, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages12[6] = {
    {717, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 10, 0.0f, Type::None},
    {718, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.25f, Type::None},
    {719, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.5f, Type::None},
    {720, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.75f, Type::None},
    {721, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FROM_END, 10, 0.0f, Type::None},
    {722, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages6[2] = {
    {777, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
    {778, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages14[27] = {
    {801, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {802, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::None},
    {803, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::None},
    {804, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::None},
    {805, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 5, 0.0f, Type::None},
    {806, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 6, 0.0f, Type::None},
    {807, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 7, 0.0f, Type::None},
    {808, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 8, 0.0f, Type::None},
    {809, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 9, 0.0f, Type::None},
    {810, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 10, 0.0f, Type::None},
    {811, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 11, 0.0f, Type::None},
    {812, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 12, 0.0f, Type::None},
    {813, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 13, 0.0f, Type::None},
    {814, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 14, 0.0f, Type::None},
    {815, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 15, 0.0f, Type::None},
    {816, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 16, 0.0f, Type::None},
    {817, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 17, 0.0f, Type::None},
    {818, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 18, 0.0f, Type::None},
    {819, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 19, 0.0f, Type::None},
    {820, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
    {838, MessageRecord::KIND_TIMER, MessageRecord::TIMER_ELAPSED, 0, 60.0f, Type::None},
    {839, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 300.0f, Type::None},
    {840, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 180.0f, Type::None},
    {841, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 60.0f, Type::None},
    {842, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 30.0f, Type::None},
    {843, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, Type::Hero},
    {843, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, Type::Normal},
};

static const MessageRecord s_messages13[11] = {
    {822, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {823, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::None},
    {824, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::None},
    {825, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::None},
    {826, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
    {838, MessageRecord::KIND_TIMER, MessageRecord::TIMER_ELAPSED, 0, 60.0f, Type::None},
    {839, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 300.0f, Type::None},
    {840, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 180.0f, Type::None},
    {841, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 60.0f, Type::None},
    {842, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 30.0f, Type::None},
    {843, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, Type::Dark},
};

static const MessageRecord s_messages4[5] = {
    {848, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {849, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::None},
    {850, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::None},
    {851, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::None},
    {852, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages18[9] = {
    {871, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::Hero},
    {871, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::Dark},
    {872, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::Hero},
    {872, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::Dark},
    {873, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::Hero},
    {873, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::Dark},
    {874, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::Hero},
    {874, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::Dark},
    {875, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages17[9] = {
    {878, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::Hero},
    {878, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::Dark},
    {879, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::Hero},
    {879, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::Dark},
    {880, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::Hero},
    {880, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::Dark},
    {881, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::Hero},
    {881, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::None},
    {882, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages3[1] = {
    {905, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages20[4] = {
    {937, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {938, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::None},
    {939, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::None},
    {940, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages19[5] = {
    {942, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.25f, Type::None},
    {943, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.5f, Type::None},
    {944, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.75f, Type::None},
    {945, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FROM_END, 1, 0.0f, Type::None},
    {946, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages7[5] = {
    {981, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {982, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::None},
    {983, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::None},
    {984, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::None},
    {985, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages10[5] = {
    {1029, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {1030, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::None},
    {1031, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::None},
    {1032, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::None},
    {1033, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages26[2] = {
    {1075, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
    {1077, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages16[10] = {
    {1103, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {1104, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::None},
    {1105, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::None},
    {1106, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::None},
    {1107, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 5, 0.0f, Type::None},
    {1108, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 6, 0.0f, Type::None},
    {1109, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 7, 0.0f, Type::None},
    {1110, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 8, 0.0f, Type::None},
    {1111, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 9, 0.0f, Type::None},
    {1112, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages22[4] = {
    {1135, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {1136, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::None},
    {1137, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::None},
    {1138, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages28[6] = {
    {1174, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.8f, Type::None},
    {1175, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.6f, Type::None},
    {1176, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.4f, Type::None},
    {1177, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.3f, Type::None},
    {1178, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 20.0f, Type::None},
    {1179, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages27[7] = {
    {1183, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::Dark},
    {1183, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::Normal},
    {1184, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::None},
    {1185, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::None},
    {1186, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::None},
    {1187, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 5, 0.0f, Type::None},
    {1188, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages34[7] = {
    {1247, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.8f, Type::None},
    {1248, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.6f, Type::None},
    {1249, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.4f, Type::None},
    {1250, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.3f, Type::None},
    {1251, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 20.0f, Type::None},
    {1252, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, Type::Hero},
    {1252, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, Type::Normal},
};

static const MessageRecord s_messages33[6] = {
    {1247, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.8f, Type::None},
    {1248, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.6f, Type::None},
    {1249, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.4f, Type::None},
    {1250, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.3f, Type::None},
    {1251, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 20.0f, Type::None},
    {1252, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, Type::Dark},
};

static const MessageRecord s_messages23[2] = {
    {1269, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
    {1270, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages30[3] = {
    {1290, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {1291, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::None},
    {1293, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageRecord s_messages32[5] = {
    {1314, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {1315, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, Type::None},
    {1316, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, Type::None},
    {1317, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, Type::None},
    {1318, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageList s_messageLists[41] = {
    {0, 0},                                                                  /* id 0 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 1 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 2 */
    {s_messages3, sizeof(s_messages3) / sizeof(s_messages3[0])},             /* id 3 */
    {s_messages4, sizeof(s_messages4) / sizeof(s_messages4[0])},             /* id 4 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 5 */
    {s_messages6, sizeof(s_messages6) / sizeof(s_messages6[0])},             /* id 6 */
    {s_messages7, sizeof(s_messages7) / sizeof(s_messages7[0])},             /* id 7 */
    {0, 0},                                                                  /* id 8 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 9 */
    {s_messages10, sizeof(s_messages10) / sizeof(s_messages10[0])},          /* id 10 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 11 */
    {s_messages12, sizeof(s_messages12) / sizeof(s_messages12[0])},          /* id 12 */
    {s_messages13, sizeof(s_messages13) / sizeof(s_messages13[0])},          /* id 13 */
    {s_messages14, sizeof(s_messages14) / sizeof(s_messages14[0])},          /* id 14 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 15 */
    {s_messages16, sizeof(s_messages16) / sizeof(s_messages16[0])},          /* id 16 */
    {s_messages17, sizeof(s_messages17) / sizeof(s_messages17[0])},          /* id 17 */
    {s_messages18, sizeof(s_messages18) / sizeof(s_messages18[0])},          /* id 18 */
    {s_messages19, sizeof(s_messages19) / sizeof(s_messages19[0])},          /* id 19 */
    {s_messages20, sizeof(s_messages20) / sizeof(s_messages20[0])},          /* id 20 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 21 */
    {s_messages22, sizeof(s_messages22) / sizeof(s_messages22[0])},          /* id 22 */
    {s_messages23, sizeof(s_messages23) / sizeof(s_messages23[0])},          /* id 23 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 24 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 25 */
    {s_messages26, sizeof(s_messages26) / sizeof(s_messages26[0])},          /* id 26 */
    {s_messages27, sizeof(s_messages27) / sizeof(s_messages27[0])},          /* id 27 */
    {s_messages28, sizeof(s_messages28) / sizeof(s_messages28[0])},          /* id 28 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 29 */
    {s_messages30, sizeof(s_messages30) / sizeof(s_messages30[0])},          /* id 30 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 31 */
    {s_messages32, sizeof(s_messages32) / sizeof(s_messages32[0])},          /* id 32 */
    {s_messages33, sizeof(s_messages33) / sizeof(s_messages33[0])},          /* id 33 */
    {s_messages34, sizeof(s_messages34) / sizeof(s_messages34[0])},          /* id 34 */
    {0, 0},                                                                  /* id 35 */
    {0, 0},                                                                  /* id 36 */
    {0, 0},                                                                  /* id 37 */
    {0, 0},                                                                  /* id 38 */
    {0, 0},                                                                  /* id 39 */
    {0, 0},                                                                  /* id 40 */
};

static const MessageRecord s_tgsMessages7[2] = {
    {984, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, Type::None},
    {985, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, Type::None},
};

static const MessageList s_tgsMessageLists[41] = {
    {0, 0},                                                                  /* id 0 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 1 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 2 */
    {s_messages3, sizeof(s_messages3) / sizeof(s_messages3[0])},             /* id 3 */
    {s_messages4, sizeof(s_messages4) / sizeof(s_messages4[0])},             /* id 4 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 5 */
    {s_messages6, sizeof(s_messages6) / sizeof(s_messages6[0])},             /* id 6 */
    {s_tgsMessages7, sizeof(s_tgsMessages7) / sizeof(s_tgsMessages7[0])},    /* id 7 */
    {0, 0},                                                                  /* id 8 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 9 */
    {s_messages10, sizeof(s_messages10) / sizeof(s_messages10[0])},          /* id 10 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 11 */
    {s_messages12, sizeof(s_messages12) / sizeof(s_messages12[0])},          /* id 12 */
    {s_messages13, sizeof(s_messages13) / sizeof(s_messages13[0])},          /* id 13 */
    {s_messages14, sizeof(s_messages14) / sizeof(s_messages14[0])},          /* id 14 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 15 */
    {s_messages16, sizeof(s_messages16) / sizeof(s_messages16[0])},          /* id 16 */
    {s_messages17, sizeof(s_messages17) / sizeof(s_messages17[0])},          /* id 17 */
    {s_messages18, sizeof(s_messages18) / sizeof(s_messages18[0])},          /* id 18 */
    {s_messages19, sizeof(s_messages19) / sizeof(s_messages19[0])},          /* id 19 */
    {s_messages20, sizeof(s_messages20) / sizeof(s_messages20[0])},          /* id 20 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 21 */
    {s_messages22, sizeof(s_messages22) / sizeof(s_messages22[0])},          /* id 22 */
    {s_messages23, sizeof(s_messages23) / sizeof(s_messages23[0])},          /* id 23 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 24 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 25 */
    {s_messages26, sizeof(s_messages26) / sizeof(s_messages26[0])},          /* id 26 */
    {s_messages27, sizeof(s_messages27) / sizeof(s_messages27[0])},          /* id 27 */
    {s_messages28, sizeof(s_messages28) / sizeof(s_messages28[0])},          /* id 28 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 29 */
    {s_messages30, sizeof(s_messages30) / sizeof(s_messages30[0])},          /* id 30 */
    {s_enemyMessages, sizeof(s_enemyMessages) / sizeof(s_enemyMessages[0])}, /* id 31 */
    {s_messages32, sizeof(s_messages32) / sizeof(s_messages32[0])},          /* id 32 */
    {s_messages33, sizeof(s_messages33) / sizeof(s_messages33[0])},          /* id 33 */
    {s_messages34, sizeof(s_messages34) / sizeof(s_messages34[0])},          /* id 34 */
    {0, 0},                                                                  /* id 35 */
    {0, 0},                                                                  /* id 36 */
    {0, 0},                                                                  /* id 37 */
    {0, 0},                                                                  /* id 38 */
    {0, 0},                                                                  /* id 39 */
    {0, 0},                                                                  /* id 40 */
};

namespace Mission {

const MessageRecord *GetMessageRecords(int id) {
    if (id >= 0 && id < 41) {
        if (g_gameState.buildSettings.rom == ROM_TGS) {
            return s_tgsMessageLists[id].records;
        }
        return s_messageLists[id].records;
    }
    return 0;
}

u32 GetMessageCount(int id) {
    if (id >= 0 && id < 41) {
        if (g_gameState.buildSettings.rom == ROM_TGS) {
            return s_tgsMessageLists[id].count;
        }
        return s_messageLists[id].count;
    }
    return 0;
}

} // namespace Mission
