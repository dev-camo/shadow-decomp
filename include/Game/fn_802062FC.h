#ifndef GAME_FN_802062FC_H
#define GAME_FN_802062FC_H

extern "C" {
/* Resets a 0x60-byte stage/score state block (passed &lbl_8057D6A0.field_0xCC by Advertise):
 * zeroes 0x50 bytes at offset 0x08, sets byte 0x05 = 1, clears bytes 0x58..0x5A, and sets word
 * 0x5C = 5. Requires record non-null and pointing to at least 0x60 writable bytes. */
void fn_802062FC(void *record);

/* Performs the same reset as fn_802062FC and additionally stores 14 and 15 into the two 32-bit
 * words at offsets 0x70 and 0x74. Requires record non-null and at least 0x78 writable bytes. */
void fn_80206354(void *record);

/* Unloads the score data loaded by fn_802064E4: deletes the UnkTable_8040E61C wrapper if
 * non-null, frees the raw file buffer via fn_80049B34 if non-null, and clears both pointers (note
 * that the cached row-table pointer is not cleared, so callers must not invoke fn_8020642C after
 * unloading). */
void fn_80206494(void);

/* Loads "common/ScoreData.bin" via fn_8004509C(fn_800371D8(), ...) (requires fn_800371D8()
 * non-null), wraps the buffer in a heap-allocated UnkTable_8040E61C (requires allocation to
 * succeed and field_0x14 to be a valid pointer to the 0x18-byte row array), and caches the row
 * array pointer for fn_8020642C. Calling again without fn_80206494 leaks the previous table and
 * buffer. */
void fn_802064E4(void);
}

#endif
