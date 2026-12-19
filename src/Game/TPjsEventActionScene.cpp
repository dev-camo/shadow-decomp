/* TPjsEventActionScene (class name from RTTI): one scene of an event, with its file loading, and
 * the event's shared state. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). Function names are placeholders
 * unless stated. */
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkManager_80170D8C.h"
#include <cstring>

/* Set while the event's frame value is being reset (meaning unknown; placeholder name). */
static u8 lbl_805EF2B4;

/* The object fn_801723E0 returns and the pointer it caches. */
static UnkObject_801723E0 lbl_80580208;
static UnkObject_801723E0 *lbl_805EF294;

UnkObject_801723E0 *fn_801723E0(void) {
    if (lbl_805EF294 == 0) {
        lbl_805EF294 = &lbl_80580208;
    }
    return lbl_805EF294;
}

/* The manager passed in is not read. */
void fn_80172EE8(TPjsEventActionManager *manager) {
    lbl_805EF2A0 = -1;
    lbl_805EF2A4 = -1;
    lbl_805EF2A8 = 0.0f;
    memset(lbl_805EF2AC, 0, sizeof(lbl_805EF2AC));
    memset(&lbl_80580218, 0, sizeof(lbl_80580218));
    lbl_805EF2B4 = 0;
}

/* Adds amount to the count, clamped to 0..99, and when amount is nonzero stores
 * lbl_8057D6A0.field_0x88.field_0x8 with it (a frame count, meaning inferred); returns the
 * count. */
s32 fn_8016EF8C(UnkCount_8016EF8C *count, int amount) {
    if (amount == 0) {
        return count->field_0x0;
    }
    count->field_0x0 += amount;
    if (count->field_0x0 > 99) {
        count->field_0x0 = 99;
    } else if (count->field_0x0 < 0) {
        count->field_0x0 = 0;
    }
    count->field_0x4 = lbl_8057D6A0.field_0x88.field_0x8;
    return count->field_0x0;
}

s32 fn_8016EF84(const UnkCount_8016EF8C *count) {
    return count->field_0x0;
}

u32 fn_8016EF7C(const UnkCount_8016EF8C *count) {
    return count->field_0x4;
}

void fn_8016EF74(s32 *value, int amount) {
    *value = amount;
}

s32 fn_8016EF38(s32 *value, int amount) {
    *value += amount;
    if (*value >= 999) {
        *value = 999;
    } else if (*value < 0) {
        *value = 0;
    }
    return *value;
}

s32 fn_8016EF30(const s32 *value) {
    return *value;
}

void fn_8016EF10(UnkEntry_80178B5C *entry) {
    entry->field_0x0 = 0;
    entry->field_0x4 = 0;
    entry->field_0x8 = 0;
    entry->field_0x10 = 0;
    entry->field_0x14 = 0;
    entry->field_0x18 = 0;
}

void fn_8016EF08(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x0 = value;
}

void fn_8016EF00(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x4 = value;
}

void fn_8016EEF8(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x8 = value;
}

void fn_8016EEF0(UnkEntry_80178B5C *entry, int value) {
    entry->field_0xC = value;
}

void fn_8016EEE8(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x10 = value;
}

void fn_8016EEE0(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x14 = value;
}

void fn_8016EED8(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x18 = value;
}

s32 fn_8016EED0(const UnkEntry_80178B5C *entry) {
    return entry->field_0x0;
}

s32 fn_8016EEC8(const UnkEntry_80178B5C *entry) {
    return entry->field_0x8;
}

s32 fn_8016EEC0(const UnkEntry_80178B5C *entry) {
    return entry->field_0xC;
}
