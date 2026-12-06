/* Two small menu/system helpers (placeholder file name; original TU name unknown):
 * - UnkHolder_802C8390 (fn_802C8390 / fn_802C8338 / fn_802C8308): holds an owned
 *   UnkObject_801AC1B4 pointer.
 * - UnkBgmSelector_802C8460 (fn_802C8460 / fn_802C839C): selects system BGM tracks
 *   ("sng_sys01.adx".."sng_sys05.adx") via fn_80053164() / fn_801D524C / fn_801D522C.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 */
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_801AC1B4.h"
#include "Game/UnkSoundManager_80053164.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkBgmEntry_80557B68 {
    /* 0x0 */ const char *tracks[2];
    /* 0x8 */ s32 index;
};
CHECK_SIZEOF(UnkBgmEntry_80557B68, 0xC);

struct UnkHolder_802C8390 {
    /* Initializes the holder's pointer to null (behaviour inferred). */
    void fn_802C8390();
    /* Allocates an UnkObject_801AC1B4 with fn_800BB74C(), stores it in field_0x0, and calls
     * fn_801ABDB8() (field_0x0 should not hold an unfreed object, and allocation must succeed as
     * fn_801ABDB8() is called without a null check; behaviour inferred). */
    void fn_802C8338();
    /* Deletes field_0x0 when non-null without clearing the pointer (callers must not destroy twice
     * without reinitializing; behaviour inferred). */
    void fn_802C8308();

    /* 0x0 */ UnkObject_801AC1B4 *field_0x0;
};
CHECK_SIZEOF(UnkHolder_802C8390, 0x4);

struct UnkBgmSelector_802C8460 {
    /* Initializes the BGM selector's current id to 0 (behaviour inferred). */
    void fn_802C8460();
    /* Switches system BGM: bgmId 0 stops BGM and clears field_0x0; a nonzero bgmId (must be in
     * [1, 5]) that differs from field_0x0 plays the next track in lbl_80557B68[bgmId], advances
     * and wraps its 2-slot index, and records bgmId (behaviour inferred). */
    void fn_802C839C(int bgmId);

    /* 0x0 */ int field_0x0;
};
CHECK_SIZEOF(UnkBgmSelector_802C8460, 0x4);

/* System BGM table indexed by bgmId in [1, 5] (entry 0 is empty because bgmId 0 stops BGM). */
static UnkBgmEntry_80557B68 lbl_80557B68[6] = {
    {{0, 0}, 0},
    {{"sng_sys01.adx", 0}, 0},
    {{"sng_sys02.adx", 0}, 0},
    {{"sng_sys03.adx", 0}, 0},
    {{"sng_sys04.adx", 0}, 0},
    {{"sng_sys05.adx", 0}, 0},
};

void UnkBgmSelector_802C8460::fn_802C8460() {
    field_0x0 = 0;
}

void UnkBgmSelector_802C8460::fn_802C839C(int bgmId) {
    if (bgmId == 0) {
        fn_801D522C(fn_80053164());
        field_0x0 = 0;
        return;
    }
    if (field_0x0 != bgmId) {
        UnkBgmEntry_80557B68 *entry = &lbl_80557B68[bgmId];
        if (entry->tracks[entry->index] != 0) {
            fn_801D524C(fn_80053164(), entry->tracks[entry->index]);
        } else {
            entry->index = 0;
            fn_801D524C(fn_80053164(), entry->tracks[entry->index]);
        }
        entry->index++;
        if (entry->index >= 2) {
            entry->index = 0;
        }
        field_0x0 = bgmId;
    }
}

void UnkHolder_802C8390::fn_802C8390() {
    field_0x0 = 0;
}

void UnkHolder_802C8390::fn_802C8338() {
    field_0x0 = new UnkObject_801AC1B4(fn_800BB74C());
    field_0x0->fn_801ABDB8();
}

void UnkHolder_802C8390::fn_802C8308() {
    if (field_0x0 != 0) {
        delete field_0x0;
    }
}
