/* ScoreData.bin table loader and ScoreCommand dispatcher (USA (GUPE8P) 0x802062FC..0x80206574;
 * original file name unknown). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/fn_802062FC.h"
#include "Game/CharInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/SharedConstants.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkTable_8040E61C.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

/* View of the 0x78-byte stage/score state block at lbl_8057D6A0 + 0xCC (placeholder name). */
struct UnkScoreRecord_802062FC {
    /* 0x00 */ u8 field_0x0[0x05];
    /* 0x05 */ u8 field_0x5;
    /* 0x06 */ u8 field_0x6[0x08 - 0x06];
    /* 0x08 */ u8 field_0x8[0x50];
    /* 0x58 */ u8 field_0x58;
    /* 0x59 */ u8 field_0x59;
    /* 0x5A */ u8 field_0x5A;
    /* 0x5B */ u8 field_0x5B;
    /* 0x5C */ s32 field_0x5C;
    /* 0x60 */ u8 field_0x60[0x70 - 0x60];
    /* 0x70 */ s32 field_0x70;
    /* 0x74 */ s32 field_0x74;
};
CHECK_SIZEOF(UnkScoreRecord_802062FC, 0x78);

/* Five-word score payload copied from an entry of ScoreData.bin and forwarded to
 * ScoreCommand::ScoreCommand(int, int, int, int, int) (placeholder name; member meanings
 * unknown). */
struct UnkScorePayload_802063BC {
    UnkScorePayload_802063BC(s32 a0, s32 a1, s32 a2, s32 a3, s32 a4)
        : field_0x0(a0), field_0x4(a1), field_0x8(a2), field_0xC(a3), field_0x10(a4) {}

    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ s32 field_0x4;
    /* 0x08 */ s32 field_0x8;
    /* 0x0C */ s32 field_0xC;
    /* 0x10 */ s32 field_0x10;
};
CHECK_SIZEOF(UnkScorePayload_802063BC, 0x14);

/* 0x18-byte row in common/ScoreData.bin (placeholder name). */
struct UnkScoreRow_8020642C {
    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ s32 field_0x4;
    /* 0x08 */ s32 field_0x8;
    /* 0x0C */ s32 field_0xC;
    /* 0x10 */ s32 field_0x10;
    /* 0x14 */ u32 field_0x14;
};
CHECK_SIZEOF(UnkScoreRow_8020642C, 0x18);

/* Static initializer value truncated from lbl_805F4BF0 (USA 0x805EFC28; unused in this TU). */
static const s32 s_unk_805EFC28 = lbl_805F4BF0;
static void *s_scoreDataBuf;              /* USA 0x805EFC2C */
static UnkTable_8040E61C *s_scoreTable;   /* USA 0x805EFC30 */
static UnkScoreRow_8020642C *s_scoreRows; /* USA 0x805EFC34 */

extern "C" {
/* Allocates a ScoreCommand with the five words in payload (passes null if allocation fails) and
 * dispatches it to charInfo->fn_801DC980. Requires charInfo to hold a non-null CharInfo pointer.
 * Always returns 1. */
int fn_802063BC(const boost::shared_ptr<CharInfo> &charInfo,
                const UnkScorePayload_802063BC &payload);
}

void fn_802064E4(void) {
    u32 size = 0;
    s_scoreDataBuf = fn_8004509C(fn_800371D8(), "common/ScoreData.bin", &size);
    if (s_scoreDataBuf != 0) {
        s_scoreTable = new UnkTable_8040E61C(s_scoreDataBuf);
        s_scoreRows = *static_cast<UnkScoreRow_8020642C **>(s_scoreTable->field_0x14);
    }
}

void fn_80206494(void) {
    if (s_scoreTable != 0) {
        delete s_scoreTable;
        s_scoreTable = 0;
    }
    if (s_scoreDataBuf != 0) {
        fn_80049B34(s_scoreDataBuf);
        s_scoreDataBuf = 0;
    }
}

/* Dispatches row `id` from common/ScoreData.bin to charInfo (returns 0 without reading
 * s_scoreRows when id == 0x27). For any other id, requires fn_802064E4() to have loaded a valid
 * table (not subsequently unloaded via fn_80206494), id to be within the loaded table's bounds,
 * and charInfo to hold a non-null CharInfo pointer. */
int fn_8020642C(const boost::shared_ptr<CharInfo> &charInfo, int id) {
    if (id == 0x27) {
        return 0;
    }
    return fn_802063BC(
        charInfo, UnkScorePayload_802063BC(s_scoreRows[id].field_0x0, s_scoreRows[id].field_0x4,
                                           s_scoreRows[id].field_0x8, s_scoreRows[id].field_0xC,
                                           s_scoreRows[id].field_0x10));
}

int fn_802063BC(const boost::shared_ptr<CharInfo> &charInfo,
                const UnkScorePayload_802063BC &payload) {
    ScoreCommand *cmd = new ScoreCommand(payload.field_0x0, payload.field_0x4, payload.field_0x8,
                                         payload.field_0xC, payload.field_0x10);
    charInfo->fn_801DC980(cmd);
    return 1;
}

void fn_80206354(void *record) {
    UnkScoreRecord_802062FC *rec = static_cast<UnkScoreRecord_802062FC *>(record);
    memset(rec->field_0x8, 0, sizeof(rec->field_0x8));
    rec->field_0x5 = 1;
    rec->field_0x58 = 0;
    rec->field_0x59 = 0;
    rec->field_0x5A = 0;
    rec->field_0x5C = 5;
    rec->field_0x70 = 14;
    rec->field_0x74 = 15;
}

void fn_802062FC(void *record) {
    UnkScoreRecord_802062FC *rec = static_cast<UnkScoreRecord_802062FC *>(record);
    memset(rec->field_0x8, 0, sizeof(rec->field_0x8));
    rec->field_0x5 = 1;
    rec->field_0x58 = 0;
    rec->field_0x59 = 0;
    rec->field_0x5A = 0;
    rec->field_0x5C = 5;
}
