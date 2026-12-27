/* SavedataAnalyzer::StoryCheck (placeholder file name after its constructor; USA (GUPE8P) .text
 * 0x801ABDB8..0x801AC8E4, Japan (GUPJ8P) 0x801AC11C..0x801ACC48, PAL (GUPP8P)
 * 0x801AC158..0x801ACC84). Rebuilds the route stage-flag array (field_0x14) and "line%3d-%3d"
 * edge map (field_0x4) from save data. Definitions are in reverse address order because the C++
 * compiler emits them in reverse definition order. */
#include "Game/UnkObject_801AC1B4.h"

#include <cstdio>
#include <cstring>
#include "Game/StageInfoTable.h"
#include "Game/UnkObject_800BB74C.h"

static char s_lineBuf[0x20];

SavedataAnalyzer::StoryCheck::StoryCheck(UnkObject_800BB74C *value) {
    field_0x0 = value;
}

s32 SavedataAnalyzer::StoryCheck::fn_801AC1A4(Stage::Id stage) {
    return field_0x14[stage];
}

bool SavedataAnalyzer::StoryCheck::fn_801ABDB8() {
    UnkObject_800BB74C *save;
    if (field_0x0 != NULL) {
        save = field_0x0;
    } else {
        UnkObject_800BB74C *globalSave = UnkObject_800BB74C::Instance();
        save = globalSave;
        if (globalSave == NULL) {
            return false;
        }
    }

    field_0x4.clear();
    std::memset(field_0x14, 0, sizeof(field_0x14));

    for (int i = 0; i < Stage::Count; ++i) {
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
                    const StageInfo *info =
                        StageInfoTable::Instance()->GetRecord(static_cast<Stage::Id>(i));
                    value.field_0x0 = info->stageNumber;
                    Stage::Id next = info->missions[j].nextStage;
                    value.field_0x4 = StageInfoTable::Instance()->GetRecord(next)->stageNumber;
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
    UnkProgress_801E5040 *route = &save->field_0x0.field_0x30.progress;
    for (i = 0; i < route->field_0x0; ++i) {
        field_0x14[route->field_0x4[i]] |= 2;

        UnkValue_801AC810 value;
#ifndef SHADOW_MATCHING
        /* Matching workaround: the original reads value.field_0x8 before initializing it
         * (lwz/ori/stw); initialize to 0 in portable builds. */
        value.field_0x8 = 0;
#endif
        value.field_0x0 = StageInfoTable::Instance()->GetRecord(route->field_0x4[i])->stageNumber;
        value.field_0x4 =
            StageInfoTable::Instance()->GetRecord(route->field_0x4[i + 1])->stageNumber;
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
