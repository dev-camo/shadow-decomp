/* SavedataAnalyzer::StoryCheck (placeholder file name after its constructor; USA (GUPE8P) .text
 * 0x801ABDB8..0x801AC8E4, Japan (GUPJ8P) 0x801AC11C..0x801ACC48, PAL (GUPP8P)
 * 0x801AC158..0x801ACC84). Rebuilds the route stage-flag array (field_0x14) and "line%3d-%3d"
 * edge map (field_0x4) from save data. Definitions are in reverse address order because the C++
 * compiler emits them in reverse definition order.
 *
 * NonMatching: 28/34 functions (1,700/2,860 code bytes, 59.44% exact / 91.01% fuzzy) and 32/112
 * data bytes (.bss s_lineBuf) match in GUPE8P, GUPJ8P, and GUPP8P (raw USA section sizes: .text
 * 0x1204 vs 0xB2C, .rodata 0x67 vs 0x48, .bss 0x20 vs 0x20, .sdata 0x3 vs 0x8, .sbss 0x1 vs 0x0).
 * fn_801ABDB8 is 99.95% (one r20 vs r23 register difference on the second route index load and
 * multiply in loop 2); remaining differences are MSL std::less<std::string>::operator() /
 * operator< / basic_string::compare and allocator<pair>::construct inlining pair's copy
 * constructor, plus linker-discarded weak basic_string / __tree_ops copies and metadata. */
#include "Game/UnkObject_801AC1B4.h"

#include <cstdio>
#include <cstring>
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"

static char s_lineBuf[0x20];

SavedataAnalyzer::StoryCheck::StoryCheck(UnkObject_800BB74C *value) {
    field_0x0 = value;
}

s32 SavedataAnalyzer::StoryCheck::fn_801AC1A4(int index) {
    return field_0x14[index];
}

bool SavedataAnalyzer::StoryCheck::fn_801ABDB8() {
    UnkObject_800BB74C *save;
    if (field_0x0 != NULL) {
        save = field_0x0;
    } else {
        UnkObject_800BB74C *globalSave = fn_800BB74C();
        save = globalSave;
        if (globalSave == NULL) {
            return false;
        }
    }

    field_0x4.clear();
    std::memset(field_0x14, 0, sizeof(field_0x14));

    for (int i = 0; i < 0x3B; ++i) {
        UnkRecord_801E5684 &record = save->field_0x0.field_0x30.field_0x78[i];
        if (record.field_0x0 != 0) {
            field_0x14[i] |= 1;
            for (int j = 0; j < 3; ++j) {
                if (record.field_0x4[j].field_0x0 != 0) {
                    UnkValue_801AC810 value;
#ifndef SHADOW_MATCHING
                    /* Matching workaround: the original reads value.field_0x8 before initializing
                     * it (lwz/ori/stw); initialize to 0 in portable builds. */
                    value.field_0x8 = 0;
#endif
                    /* Matching workaround: unused fn_800B74B4() call plus direct table read stands
                     * in for an inferred inline accessor on fn_800B74B4(). */
                    fn_800B74B4();
                    value.field_0x0 = lbl_804C4A18[i].field_0x0;
                    int next = lbl_804C4A18[i].field_0x1C[j][0];
                    fn_800B74B4();
                    value.field_0x4 = lbl_804C4A18[next].field_0x0;
                    value.field_0x8 |= 1;

                    std::sprintf(s_lineBuf, "line%3d-%3d", value.field_0x0, value.field_0x4);
                    std::string key = std::string(s_lineBuf);
                    std::map<std::string, UnkValue_801AC810>::iterator it = field_0x4.find(key);
                    if (it == field_0x4.end()) {
                        field_0x4.insert(
                            std::pair<const std::string, UnkValue_801AC810>(key, value));
                    }
                }
            }
        }
    }

    int i;
    UnkObject_801E5614 *route = &save->field_0x0.field_0x30;
    for (i = 0; i < route->field_0x0; ++i) {
        field_0x14[route->field_0x4[i]] |= 2;

        UnkValue_801AC810 value;
#ifndef SHADOW_MATCHING
        /* Matching workaround: the original reads value.field_0x8 before initializing it
         * (lwz/ori/stw); initialize to 0 in portable builds. */
        value.field_0x8 = 0;
#endif
        int cur = route->field_0x4[i];
        fn_800B74B4();
        value.field_0x0 = lbl_804C4A18[cur].field_0x0;
        int next = route->field_0x4[i + 1];
        fn_800B74B4();
        value.field_0x4 = lbl_804C4A18[next].field_0x0;
        value.field_0x8 |= 2;

        std::sprintf(s_lineBuf, "line%3d-%3d", value.field_0x0, value.field_0x4);
        std::string key = std::string(s_lineBuf);
        std::map<std::string, UnkValue_801AC810>::iterator it = field_0x4.find(key);
        if (it == field_0x4.end()) {
            field_0x4.insert(std::pair<const std::string, UnkValue_801AC810>(key, value));
        } else {
            it->second.field_0x8 |= 2;
        }
    }

    field_0x14[route->field_0x4[route->field_0x0]] |= 4;
    return true;
}
