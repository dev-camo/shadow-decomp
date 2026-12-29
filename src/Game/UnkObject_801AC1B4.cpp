/* SavedataAnalyzer::StoryCheck (placeholder file name after its constructor; USA (GUPE8P) .text
 * 0x801ABDB8..0x801AC8E4, Japan (GUPJ8P) 0x801AC11C..0x801ACC48, PAL (GUPP8P)
 * 0x801AC158..0x801ACC84). Rebuilds the route stage-flag array (field_0x14) and "line%3d-%3d"
 * edge map (field_0x4) from save data. Definitions are in reverse address order because the C++
 * compiler emits them in reverse definition order. */
#include "Game/UnkObject_801AC1B4.h"

#include <cstdio>
#include <cstring>
#include "Game/StageInfoTable.h"
#include "Game/SaveData.h"

static char s_lineBuf[0x20];

SavedataAnalyzer::StoryCheck::StoryCheck(SaveData *value) {
    field_0x0 = value;
}

s32 SavedataAnalyzer::StoryCheck::fn_801AC1A4(Stage::Id stage) {
    return field_0x14[stage];
}

bool SavedataAnalyzer::StoryCheck::fn_801ABDB8() {
    SaveData *save;
    if (field_0x0 != NULL) {
        save = field_0x0;
    } else {
        SaveData *globalSave = SaveData::Instance();
        save = globalSave;
        if (globalSave == NULL) {
            return false;
        }
    }

    field_0x4.clear();
    std::memset(field_0x14, 0, sizeof(field_0x14));

    for (int i = 0; i < Stage::Count; ++i) {
        StageRecord &record = save->m_current.game.stageRecords[i];
        if (record.clearCount != 0) {
            field_0x14[i] |= 1;
            for (int j = 0; j < 3; ++j) {
                if (record.missions[j].isCleared) {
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
    StoryProgress *route = &save->m_current.game.progress;
    for (i = 0; i < route->clearedStageCount; ++i) {
        field_0x14[route->route[i]] |= 2;

        UnkValue_801AC810 value;
#ifndef SHADOW_MATCHING
        /* Matching workaround: the original reads value.field_0x8 before initializing it
         * (lwz/ori/stw); initialize to 0 in portable builds. */
        value.field_0x8 = 0;
#endif
        value.field_0x0 = StageInfoTable::Instance()->GetRecord(route->route[i])->stageNumber;
        value.field_0x4 = StageInfoTable::Instance()->GetRecord(route->route[i + 1])->stageNumber;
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

    field_0x14[route->route[route->clearedStageCount]] |= 4;
    return true;
}
