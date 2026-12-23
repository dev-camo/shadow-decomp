/* The mission message lists and their lookups (placeholder file name; see Game/Message.h). The
 * lists, the two tables of 41 entries that point at them and the functions are in address
 * order of the data, with the functions in reverse order (deferred inlining emits functions
 * last-defined first). The values are the original's; their meanings are described at
 * UnkMessageRecord_802EEBF8. */
#include "Game/Message.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "layout_check.h"

/* One entry of the two list tables: a mission's message records and how many there are
 * (placeholder name). */
struct UnkMessageList_802EEBF8 {
    const UnkMessageRecord_802EEBF8 *records;
    u32 count;
};
CHECK_SIZEOF(UnkMessageList_802EEBF8, 0x8);

static const UnkMessageRecord_802EEBF8 lbl_80507EF8[6] = {
    {711, 1, 0, 1, 0.0f, -1},  {712, 1, 1, 0, 0.25f, -1}, {713, 1, 1, 0, 0.5f, -1},
    {714, 1, 1, 0, 0.75f, -1}, {715, 1, 2, 1, 0.0f, -1},  {716, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80507F88[6] = {
    {717, 1, 0, 10, 0.0f, -1}, {718, 1, 1, 0, 0.25f, -1}, {719, 1, 1, 0, 0.5f, -1},
    {720, 1, 1, 0, 0.75f, -1}, {721, 1, 2, 10, 0.0f, -1}, {722, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508018[2] = {
    {777, 0, 0, 0, 0.0f, -1},
    {778, 0, 1, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508048[27] = {
    {801, 1, 0, 1, 0.0f, -1},   {802, 1, 0, 2, 0.0f, -1},   {803, 1, 0, 3, 0.0f, -1},
    {804, 1, 0, 4, 0.0f, -1},   {805, 1, 0, 5, 0.0f, -1},   {806, 1, 0, 6, 0.0f, -1},
    {807, 1, 0, 7, 0.0f, -1},   {808, 1, 0, 8, 0.0f, -1},   {809, 1, 0, 9, 0.0f, -1},
    {810, 1, 0, 10, 0.0f, -1},  {811, 1, 0, 11, 0.0f, -1},  {812, 1, 0, 12, 0.0f, -1},
    {813, 1, 0, 13, 0.0f, -1},  {814, 1, 0, 14, 0.0f, -1},  {815, 1, 0, 15, 0.0f, -1},
    {816, 1, 0, 16, 0.0f, -1},  {817, 1, 0, 17, 0.0f, -1},  {818, 1, 0, 18, 0.0f, -1},
    {819, 1, 0, 19, 0.0f, -1},  {820, 0, 0, 0, 0.0f, -1},   {838, 2, 0, 0, 60.0f, -1},
    {839, 2, 2, 0, 300.0f, -1}, {840, 2, 2, 0, 180.0f, -1}, {841, 2, 2, 0, 60.0f, -1},
    {842, 2, 2, 0, 30.0f, -1},  {843, 0, 1, 0, 0.0f, 2},    {843, 0, 1, 0, 0.0f, 1},
};

static const UnkMessageRecord_802EEBF8 lbl_805082D0[11] = {
    {822, 1, 0, 1, 0.0f, -1},   {823, 1, 0, 2, 0.0f, -1},   {824, 1, 0, 3, 0.0f, -1},
    {825, 1, 0, 4, 0.0f, -1},   {826, 0, 0, 0, 0.0f, -1},   {838, 2, 0, 0, 60.0f, -1},
    {839, 2, 2, 0, 300.0f, -1}, {840, 2, 2, 0, 180.0f, -1}, {841, 2, 2, 0, 60.0f, -1},
    {842, 2, 2, 0, 30.0f, -1},  {843, 0, 1, 0, 0.0f, 0},
};

static const UnkMessageRecord_802EEBF8 lbl_805083D8[5] = {
    {848, 1, 0, 1, 0.0f, -1}, {849, 1, 0, 2, 0.0f, -1}, {850, 1, 0, 3, 0.0f, -1},
    {851, 1, 0, 4, 0.0f, -1}, {852, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508450[9] = {
    {871, 1, 0, 1, 0.0f, 2}, {871, 1, 0, 1, 0.0f, 0}, {872, 1, 0, 2, 0.0f, 2},
    {872, 1, 0, 2, 0.0f, 0}, {873, 1, 0, 3, 0.0f, 2}, {873, 1, 0, 3, 0.0f, 0},
    {874, 1, 0, 4, 0.0f, 2}, {874, 1, 0, 4, 0.0f, 0}, {875, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508528[9] = {
    {878, 1, 0, 1, 0.0f, 2}, {878, 1, 0, 1, 0.0f, 0},  {879, 1, 0, 2, 0.0f, 2},
    {879, 1, 0, 2, 0.0f, 0}, {880, 1, 0, 3, 0.0f, 2},  {880, 1, 0, 3, 0.0f, 0},
    {881, 1, 0, 4, 0.0f, 2}, {881, 1, 0, 4, 0.0f, -1}, {882, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508600[1] = {
    {905, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508618[4] = {
    {937, 1, 0, 1, 0.0f, -1},
    {938, 1, 0, 2, 0.0f, -1},
    {939, 1, 0, 3, 0.0f, -1},
    {940, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508678[5] = {
    {942, 1, 1, 0, 0.25f, -1}, {943, 1, 1, 0, 0.5f, -1}, {944, 1, 1, 0, 0.75f, -1},
    {945, 1, 2, 1, 0.0f, -1},  {946, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_805086F0[5] = {
    {981, 1, 0, 1, 0.0f, -1}, {982, 1, 0, 2, 0.0f, -1}, {983, 1, 0, 3, 0.0f, -1},
    {984, 1, 0, 4, 0.0f, -1}, {985, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508768[5] = {
    {1029, 1, 0, 1, 0.0f, -1}, {1030, 1, 0, 2, 0.0f, -1}, {1031, 1, 0, 3, 0.0f, -1},
    {1032, 1, 0, 4, 0.0f, -1}, {1033, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_805087E0[2] = {
    {1075, 0, 0, 0, 0.0f, -1},
    {1077, 0, 1, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508810[10] = {
    {1103, 1, 0, 1, 0.0f, -1}, {1104, 1, 0, 2, 0.0f, -1}, {1105, 1, 0, 3, 0.0f, -1},
    {1106, 1, 0, 4, 0.0f, -1}, {1107, 1, 0, 5, 0.0f, -1}, {1108, 1, 0, 6, 0.0f, -1},
    {1109, 1, 0, 7, 0.0f, -1}, {1110, 1, 0, 8, 0.0f, -1}, {1111, 1, 0, 9, 0.0f, -1},
    {1112, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508900[4] = {
    {1135, 1, 0, 1, 0.0f, -1},
    {1136, 1, 0, 2, 0.0f, -1},
    {1137, 1, 0, 3, 0.0f, -1},
    {1138, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508960[6] = {
    {1174, 2, 1, 0, 0.8f, -1}, {1175, 2, 1, 0, 0.6f, -1},  {1176, 2, 1, 0, 0.4f, -1},
    {1177, 2, 1, 0, 0.3f, -1}, {1178, 2, 2, 0, 20.0f, -1}, {1179, 0, 1, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_805089F0[7] = {
    {1183, 1, 0, 1, 0.0f, 0},  {1183, 1, 0, 1, 0.0f, 1},  {1184, 1, 0, 2, 0.0f, -1},
    {1185, 1, 0, 3, 0.0f, -1}, {1186, 1, 0, 4, 0.0f, -1}, {1187, 1, 0, 5, 0.0f, -1},
    {1188, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508A98[7] = {
    {1247, 2, 1, 0, 0.8f, -1}, {1248, 2, 1, 0, 0.6f, -1},  {1249, 2, 1, 0, 0.4f, -1},
    {1250, 2, 1, 0, 0.3f, -1}, {1251, 2, 2, 0, 20.0f, -1}, {1252, 0, 1, 0, 0.0f, 2},
    {1252, 0, 1, 0, 0.0f, 1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508B40[6] = {
    {1247, 2, 1, 0, 0.8f, -1}, {1248, 2, 1, 0, 0.6f, -1},  {1249, 2, 1, 0, 0.4f, -1},
    {1250, 2, 1, 0, 0.3f, -1}, {1251, 2, 2, 0, 20.0f, -1}, {1252, 0, 1, 0, 0.0f, 0},
};

static const UnkMessageRecord_802EEBF8 lbl_80508BD0[2] = {
    {1269, 0, 0, 0, 0.0f, -1},
    {1270, 0, 1, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508C00[3] = {
    {1290, 1, 0, 1, 0.0f, -1},
    {1291, 1, 0, 2, 0.0f, -1},
    {1293, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageRecord_802EEBF8 lbl_80508C48[5] = {
    {1314, 1, 0, 1, 0.0f, -1}, {1315, 1, 0, 2, 0.0f, -1}, {1316, 1, 0, 3, 0.0f, -1},
    {1317, 1, 0, 4, 0.0f, -1}, {1318, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageList_802EEBF8 lbl_80508CC0[41] = {
    {0, 0},                                                         /* id 0 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 1 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 2 */
    {lbl_80508600, sizeof(lbl_80508600) / sizeof(lbl_80508600[0])}, /* id 3 */
    {lbl_805083D8, sizeof(lbl_805083D8) / sizeof(lbl_805083D8[0])}, /* id 4 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 5 */
    {lbl_80508018, sizeof(lbl_80508018) / sizeof(lbl_80508018[0])}, /* id 6 */
    {lbl_805086F0, sizeof(lbl_805086F0) / sizeof(lbl_805086F0[0])}, /* id 7 */
    {0, 0},                                                         /* id 8 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 9 */
    {lbl_80508768, sizeof(lbl_80508768) / sizeof(lbl_80508768[0])}, /* id 10 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 11 */
    {lbl_80507F88, sizeof(lbl_80507F88) / sizeof(lbl_80507F88[0])}, /* id 12 */
    {lbl_805082D0, sizeof(lbl_805082D0) / sizeof(lbl_805082D0[0])}, /* id 13 */
    {lbl_80508048, sizeof(lbl_80508048) / sizeof(lbl_80508048[0])}, /* id 14 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 15 */
    {lbl_80508810, sizeof(lbl_80508810) / sizeof(lbl_80508810[0])}, /* id 16 */
    {lbl_80508528, sizeof(lbl_80508528) / sizeof(lbl_80508528[0])}, /* id 17 */
    {lbl_80508450, sizeof(lbl_80508450) / sizeof(lbl_80508450[0])}, /* id 18 */
    {lbl_80508678, sizeof(lbl_80508678) / sizeof(lbl_80508678[0])}, /* id 19 */
    {lbl_80508618, sizeof(lbl_80508618) / sizeof(lbl_80508618[0])}, /* id 20 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 21 */
    {lbl_80508900, sizeof(lbl_80508900) / sizeof(lbl_80508900[0])}, /* id 22 */
    {lbl_80508BD0, sizeof(lbl_80508BD0) / sizeof(lbl_80508BD0[0])}, /* id 23 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 24 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 25 */
    {lbl_805087E0, sizeof(lbl_805087E0) / sizeof(lbl_805087E0[0])}, /* id 26 */
    {lbl_805089F0, sizeof(lbl_805089F0) / sizeof(lbl_805089F0[0])}, /* id 27 */
    {lbl_80508960, sizeof(lbl_80508960) / sizeof(lbl_80508960[0])}, /* id 28 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 29 */
    {lbl_80508C00, sizeof(lbl_80508C00) / sizeof(lbl_80508C00[0])}, /* id 30 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 31 */
    {lbl_80508C48, sizeof(lbl_80508C48) / sizeof(lbl_80508C48[0])}, /* id 32 */
    {lbl_80508B40, sizeof(lbl_80508B40) / sizeof(lbl_80508B40[0])}, /* id 33 */
    {lbl_80508A98, sizeof(lbl_80508A98) / sizeof(lbl_80508A98[0])}, /* id 34 */
    {0, 0},                                                         /* id 35 */
    {0, 0},                                                         /* id 36 */
    {0, 0},                                                         /* id 37 */
    {0, 0},                                                         /* id 38 */
    {0, 0},                                                         /* id 39 */
    {0, 0},                                                         /* id 40 */
};

static const UnkMessageRecord_802EEBF8 lbl_80508E08[2] = {
    {984, 1, 0, 1, 0.0f, -1},
    {985, 0, 0, 0, 0.0f, -1},
};

static const UnkMessageList_802EEBF8 lbl_80508E38[41] = {
    {0, 0},                                                         /* id 0 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 1 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 2 */
    {lbl_80508600, sizeof(lbl_80508600) / sizeof(lbl_80508600[0])}, /* id 3 */
    {lbl_805083D8, sizeof(lbl_805083D8) / sizeof(lbl_805083D8[0])}, /* id 4 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 5 */
    {lbl_80508018, sizeof(lbl_80508018) / sizeof(lbl_80508018[0])}, /* id 6 */
    {lbl_80508E08, sizeof(lbl_80508E08) / sizeof(lbl_80508E08[0])}, /* id 7 */
    {0, 0},                                                         /* id 8 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 9 */
    {lbl_80508768, sizeof(lbl_80508768) / sizeof(lbl_80508768[0])}, /* id 10 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 11 */
    {lbl_80507F88, sizeof(lbl_80507F88) / sizeof(lbl_80507F88[0])}, /* id 12 */
    {lbl_805082D0, sizeof(lbl_805082D0) / sizeof(lbl_805082D0[0])}, /* id 13 */
    {lbl_80508048, sizeof(lbl_80508048) / sizeof(lbl_80508048[0])}, /* id 14 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 15 */
    {lbl_80508810, sizeof(lbl_80508810) / sizeof(lbl_80508810[0])}, /* id 16 */
    {lbl_80508528, sizeof(lbl_80508528) / sizeof(lbl_80508528[0])}, /* id 17 */
    {lbl_80508450, sizeof(lbl_80508450) / sizeof(lbl_80508450[0])}, /* id 18 */
    {lbl_80508678, sizeof(lbl_80508678) / sizeof(lbl_80508678[0])}, /* id 19 */
    {lbl_80508618, sizeof(lbl_80508618) / sizeof(lbl_80508618[0])}, /* id 20 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 21 */
    {lbl_80508900, sizeof(lbl_80508900) / sizeof(lbl_80508900[0])}, /* id 22 */
    {lbl_80508BD0, sizeof(lbl_80508BD0) / sizeof(lbl_80508BD0[0])}, /* id 23 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 24 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 25 */
    {lbl_805087E0, sizeof(lbl_805087E0) / sizeof(lbl_805087E0[0])}, /* id 26 */
    {lbl_805089F0, sizeof(lbl_805089F0) / sizeof(lbl_805089F0[0])}, /* id 27 */
    {lbl_80508960, sizeof(lbl_80508960) / sizeof(lbl_80508960[0])}, /* id 28 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 29 */
    {lbl_80508C00, sizeof(lbl_80508C00) / sizeof(lbl_80508C00[0])}, /* id 30 */
    {lbl_80507EF8, sizeof(lbl_80507EF8) / sizeof(lbl_80507EF8[0])}, /* id 31 */
    {lbl_80508C48, sizeof(lbl_80508C48) / sizeof(lbl_80508C48[0])}, /* id 32 */
    {lbl_80508B40, sizeof(lbl_80508B40) / sizeof(lbl_80508B40[0])}, /* id 33 */
    {lbl_80508A98, sizeof(lbl_80508A98) / sizeof(lbl_80508A98[0])}, /* id 34 */
    {0, 0},                                                         /* id 35 */
    {0, 0},                                                         /* id 36 */
    {0, 0},                                                         /* id 37 */
    {0, 0},                                                         /* id 38 */
    {0, 0},                                                         /* id 39 */
    {0, 0},                                                         /* id 40 */
};

const UnkMessageRecord_802EEBF8 *fn_802EEBF8(int id) {
    if (id >= 0 && id < 41) {
        if (lbl_8057D6A0.field_0x38.rom == ROM_TGS) {
            return lbl_80508E38[id].records;
        }
        return lbl_80508CC0[id].records;
    }
    return 0;
}

u32 fn_802EEB9C(int id) {
    if (id >= 0 && id < 41) {
        if (lbl_8057D6A0.field_0x38.rom == ROM_TGS) {
            return lbl_80508E38[id].count;
        }
        return lbl_80508CC0[id].count;
    }
    return 0;
}
