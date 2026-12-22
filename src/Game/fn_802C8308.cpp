/* Two small menu/system helpers (placeholder file name; original TU name unknown):
 * - UnkHolder_802C8390 (constructor 0x802C8390, fn_802C8338, fn_802C8308): holds an owned
 *   SavedataAnalyzer::StoryCheck pointer.
 * - UnkBgmSelector_802C8460 (constructor 0x802C8460, fn_802C839C): selects system BGM tracks
 *   ("sng_sys01.adx".."sng_sys05.adx") via UnkSoundManagerSingleton_80053164::Instance() /
 *   fn_801D524C / fn_801D522C. The classes are declared in Game/fn_802C8308.h. Definitions are in
 *   reverse address order (deferred inlining emits functions last-defined first). / */
#include "Game/fn_802C8308.h"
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

/* System BGM table indexed by bgmId in [1, 5] (entry 0 is empty because bgmId 0 stops BGM). */
static UnkBgmEntry_80557B68 lbl_80557B68[6] = {
    {{0, 0}, 0},
    {{"sng_sys01.adx", 0}, 0},
    {{"sng_sys02.adx", 0}, 0},
    {{"sng_sys03.adx", 0}, 0},
    {{"sng_sys04.adx", 0}, 0},
    {{"sng_sys05.adx", 0}, 0},
};

UnkBgmSelector_802C8460::UnkBgmSelector_802C8460() {
    field_0x0 = 0;
}

void UnkBgmSelector_802C8460::fn_802C839C(int bgmId) {
    if (bgmId == 0) {
        fn_801D522C(UnkSoundManagerSingleton_80053164::Instance());
        field_0x0 = 0;
        return;
    }
    if (field_0x0 != bgmId) {
        UnkBgmEntry_80557B68 *entry = &lbl_80557B68[bgmId];
        if (entry->tracks[entry->index] != 0) {
            fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(), entry->tracks[entry->index]);
        } else {
            entry->index = 0;
            fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(), entry->tracks[entry->index]);
        }
        entry->index++;
        if (entry->index >= 2) {
            entry->index = 0;
        }
        field_0x0 = bgmId;
    }
}

UnkHolder_802C8390::UnkHolder_802C8390() {
    field_0x0 = 0;
}

void UnkHolder_802C8390::fn_802C8338() {
    field_0x0 = new SavedataAnalyzer::StoryCheck(UnkObject_800BB74C::Instance());
    field_0x0->fn_801ABDB8();
}

void UnkHolder_802C8390::fn_802C8308() {
    if (field_0x0 != 0) {
        delete field_0x0;
    }
}
