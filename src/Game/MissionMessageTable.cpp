/* The mission message lists and their lookups (file, table and struct names inferred; see
 * Game/Message.h). The lists, the two tables of 41 entries that point at them and the functions
 * are in address order of the data, with the functions in reverse order (deferred inlining emits
 * functions last-defined first). The values are the original's; their meanings are described at
 * MessageRecord. s_enemyMessages is shared by the 11 MISSION_KIND_ENEMY ids in MissionFactory. */
#include "Game/Message.h"
#include "Game/GameState.h"
#include "layout_check.h"

using Mission::MessageRecord;

/* One entry of the two list tables: a mission's message records and how many there are
 * (name inferred). */
struct MessageList {
    const MessageRecord *records;
    u32 count;
};
CHECK_SIZEOF(MessageList, 0x8);

static const MessageRecord s_enemyMessages[6] = {
    {711, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {712, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.25f, -1},
    {713, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.5f, -1},
    {714, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.75f, -1},
    {715, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FROM_END, 1, 0.0f, -1},
    {716, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages12[6] = {
    {717, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 10, 0.0f, -1},
    {718, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.25f, -1},
    {719, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.5f, -1},
    {720, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.75f, -1},
    {721, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FROM_END, 10, 0.0f, -1},
    {722, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages6[2] = {
    {777, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
    {778, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, -1},
};

static const MessageRecord s_messages14[27] = {
    {801, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {802, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, -1},
    {803, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, -1},
    {804, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, -1},
    {805, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 5, 0.0f, -1},
    {806, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 6, 0.0f, -1},
    {807, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 7, 0.0f, -1},
    {808, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 8, 0.0f, -1},
    {809, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 9, 0.0f, -1},
    {810, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 10, 0.0f, -1},
    {811, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 11, 0.0f, -1},
    {812, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 12, 0.0f, -1},
    {813, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 13, 0.0f, -1},
    {814, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 14, 0.0f, -1},
    {815, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 15, 0.0f, -1},
    {816, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 16, 0.0f, -1},
    {817, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 17, 0.0f, -1},
    {818, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 18, 0.0f, -1},
    {819, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 19, 0.0f, -1},
    {820, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
    {838, MessageRecord::KIND_TIMER, MessageRecord::TIMER_ELAPSED, 0, 60.0f, -1},
    {839, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 300.0f, -1},
    {840, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 180.0f, -1},
    {841, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 60.0f, -1},
    {842, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 30.0f, -1},
    {843, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, 2},
    {843, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, 1},
};

static const MessageRecord s_messages13[11] = {
    {822, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {823, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, -1},
    {824, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, -1},
    {825, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, -1},
    {826, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
    {838, MessageRecord::KIND_TIMER, MessageRecord::TIMER_ELAPSED, 0, 60.0f, -1},
    {839, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 300.0f, -1},
    {840, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 180.0f, -1},
    {841, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 60.0f, -1},
    {842, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 30.0f, -1},
    {843, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, 0},
};

static const MessageRecord s_messages4[5] = {
    {848, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {849, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, -1},
    {850, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, -1},
    {851, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, -1},
    {852, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages18[9] = {
    {871, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, 2},
    {871, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, 0},
    {872, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, 2},
    {872, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, 0},
    {873, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, 2},
    {873, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, 0},
    {874, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, 2},
    {874, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, 0},
    {875, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages17[9] = {
    {878, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, 2},
    {878, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, 0},
    {879, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, 2},
    {879, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, 0},
    {880, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, 2},
    {880, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, 0},
    {881, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, 2},
    {881, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, -1},
    {882, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages3[1] = {
    {905, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages20[4] = {
    {937, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {938, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, -1},
    {939, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, -1},
    {940, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages19[5] = {
    {942, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.25f, -1},
    {943, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.5f, -1},
    {944, MessageRecord::KIND_COUNT, MessageRecord::COUNT_RATIO, 0, 0.75f, -1},
    {945, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FROM_END, 1, 0.0f, -1},
    {946, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages7[5] = {
    {981, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {982, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, -1},
    {983, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, -1},
    {984, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, -1},
    {985, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages10[5] = {
    {1029, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {1030, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, -1},
    {1031, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, -1},
    {1032, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, -1},
    {1033, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages26[2] = {
    {1075, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
    {1077, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, -1},
};

static const MessageRecord s_messages16[10] = {
    {1103, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {1104, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, -1},
    {1105, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, -1},
    {1106, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, -1},
    {1107, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 5, 0.0f, -1},
    {1108, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 6, 0.0f, -1},
    {1109, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 7, 0.0f, -1},
    {1110, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 8, 0.0f, -1},
    {1111, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 9, 0.0f, -1},
    {1112, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages22[4] = {
    {1135, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {1136, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, -1},
    {1137, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, -1},
    {1138, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages28[6] = {
    {1174, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.8f, -1},
    {1175, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.6f, -1},
    {1176, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.4f, -1},
    {1177, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.3f, -1},
    {1178, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 20.0f, -1},
    {1179, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, -1},
};

static const MessageRecord s_messages27[7] = {
    {1183, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, 0},
    {1183, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, 1},
    {1184, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, -1},
    {1185, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, -1},
    {1186, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, -1},
    {1187, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 5, 0.0f, -1},
    {1188, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages34[7] = {
    {1247, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.8f, -1},
    {1248, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.6f, -1},
    {1249, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.4f, -1},
    {1250, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.3f, -1},
    {1251, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 20.0f, -1},
    {1252, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, 2},
    {1252, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, 1},
};

static const MessageRecord s_messages33[6] = {
    {1247, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.8f, -1},
    {1248, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.6f, -1},
    {1249, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.4f, -1},
    {1250, MessageRecord::KIND_TIMER, MessageRecord::TIMER_RATIO, 0, 0.3f, -1},
    {1251, MessageRecord::KIND_TIMER, MessageRecord::TIMER_REMAINING, 0, 20.0f, -1},
    {1252, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, 0},
};

static const MessageRecord s_messages23[2] = {
    {1269, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
    {1270, MessageRecord::KIND_BASIC, MessageRecord::BASIC_FAILED, 0, 0.0f, -1},
};

static const MessageRecord s_messages30[3] = {
    {1290, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {1291, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, -1},
    {1293, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
};

static const MessageRecord s_messages32[5] = {
    {1314, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {1315, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 2, 0.0f, -1},
    {1316, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 3, 0.0f, -1},
    {1317, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 4, 0.0f, -1},
    {1318, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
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
    {984, MessageRecord::KIND_COUNT, MessageRecord::COUNT_FIXED, 1, 0.0f, -1},
    {985, MessageRecord::KIND_BASIC, MessageRecord::BASIC_COMPLETE, 0, 0.0f, -1},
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
