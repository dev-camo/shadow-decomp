#ifndef GAME_FN_802062FC_H
#define GAME_FN_802062FC_H

struct UnkRecord_802062FC;

extern "C" {
/* Resets a UnkRecord_802062FC stage/score state block (e.g. &lbl_8057D6A0.field_0xCC):
 * zeroes field_0x8[0..19] (0x50 bytes), sets field_0x5 = 1, clears field_0x58..field_0x5A, and
 * sets field_0x5C = 5. Requires record non-null. */
void fn_802062FC(UnkRecord_802062FC *record);

/* Performs the same reset as fn_802062FC and additionally stores 14 and 15 into
 * field_0x70[0..1]. Requires record non-null. */
void fn_80206354(UnkRecord_802062FC *record);

/* Unloads the score data loaded by fn_802064E4: deletes the UnkTable_8040E61C wrapper if
 * non-null, frees the raw file buffer via fn_80049B34 if non-null, and clears both pointers.
 * The cached row-table pointer is not cleared, so callers must not invoke fn_8020642C with any
 * non-sentinel id after unloading (sentinel id 0x27 returns 0 before reading the cache). */
void fn_80206494(void);

/* Loads "common/ScoreData.bin" via UnkFileManager_800371D8::Instance()->Load(...) (requires
 * UnkFileManager_800371D8::Instance() non-null). When the load returns null, the previous
 * UnkTable_8040E61C wrapper and cached row pointer are left untouched. Otherwise wraps the borrowed
 * file buffer in a heap-allocated UnkTable_8040E61C (requires allocation to succeed) and reads a
 * row-base pointer through *static_cast<UnkScoreRow_8020642C **>(table->field_0x14) (requires
 * field_0x14 to point to a valid pointer to the 0x18-byte row array, and the file buffer and row
 * storage to remain valid until fn_80206494() unloads them). Calling again without fn_80206494()
 * leaks the previous table and buffer. */
void fn_802064E4(void);
}

#endif
