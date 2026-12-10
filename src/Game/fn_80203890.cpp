/* The helpers on two records of lbl_8057D6A0 (placeholder file name): the record at 0xA8
 * (UnkRecord_802039C8) and the frame-time record at 0xC (UnkRecord_80203A10). They are declared
 * in Game/UnkGlobal_8057D6A0.h. The unit spans the code between ResultTask and NpcNameDisplay;
 * that fn_80203A10 shares the original file with the other helpers rests only on its address.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_800B74B4.h"

void fn_80203A10(UnkRecord_80203A10 *record, int count, float time) {
    record->field_0x0 = count;
    if (record->field_0x0 < 1) {
        record->field_0x0 = 1;
    }
    record->field_0x1C = time * record->field_0x10;
    record->field_0x20 = time * record->field_0x18;
    record->field_0xC = time * record->field_0x10;
    record->field_0x14 = time * record->field_0x18;
}

bool fn_802039E8(const UnkRecord_802039C8 *record) {
    return record->field_0x21 || record->field_0x23;
}

void fn_802039E0(UnkRecord_802039C8 *record, bool value) {
    record->field_0x21 = value;
}

bool fn_802039D8(const UnkRecord_802039C8 *record) {
    return record->field_0x22;
}

void fn_802039D0(UnkRecord_802039C8 *record, bool value) {
    record->field_0x22 = value;
}

bool fn_802039C8(const UnkRecord_802039C8 *record) {
    return record->field_0x23;
}

void fn_802039C0(UnkRecord_802039C8 *record, bool value) {
    record->field_0x23 = value;
}

bool fn_80203970(UnkRecord_802039C8 *record, bool set) {
    if (set && !record->field_0x20) {
        record->field_0x20 = 1;
        return true;
    }
    if (!set && record->field_0x20) {
        record->field_0x20 = 0;
        return true;
    }
    return false;
}

bool fn_802038B4(UnkRecord_802039C8 *record, int number) {
    record->field_0x0 = number;
    record->field_0x4 = fn_80176C04(fn_800B74B4(), record->field_0x0);

    /* Matching workaround: three statements stand for a lookup through the object
     * (fn_800B74B4()->record(index), inferred): the original reads the index, calls fn_800B74B4,
     * discards the result and takes the table address, which it tests for null. Its class is only
     * declared (layout and size unknown), so it cannot have the member here. Revisit when
     * UnkObject_800B74B4 is defined. */
    int index = record->field_0x4;
    fn_800B74B4();
    const UnkRecord_80176C3C *stage = &lbl_804C4A18[index];

    if (stage == 0) {
        fn_80203890(record);
        return false;
    }

    record->field_0x9 = stage->field_0x8 & 0x1;
    record->field_0xA = (stage->field_0x8 >> 2) & 0x1;
    record->field_0xB = (stage->field_0x8 >> 3) & 0x1;
    record->field_0xC = (stage->field_0x8 >> 5) & 0x1;
    record->field_0x8 = record->field_0x9;
    record->field_0x21 = false;
    record->field_0x23 = false;
    record->field_0xD = 0;
    record->field_0x18 = 0;
    record->field_0x19 = 0;
    return true;
}

void fn_80203890(UnkRecord_802039C8 *record) {
    record->field_0x0 = -1;
    record->field_0x4 = -1;
    if (record->field_0x20) {
        record->field_0x20 = 0;
    }
}
