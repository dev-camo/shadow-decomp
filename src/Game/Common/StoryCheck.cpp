/* SavedataAnalyzer::StoryCheck (USA (GUPE8P) .text 0x801ABDB8..0x801AC8E4, Japan (GUPJ8P)
 * 0x801AC11C..0x801ACC48, PAL (GUPP8P) 0x801AC158..0x801ACC84). File name inferred from the class.
 * The North American Xbox release links this file (0x2A0D20) between ResourceOneFileReq.cpp and
 * WaitInitialize.cpp, which fits the alphabetical order that many of its folders have. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Common/StoryCheck.h"

#include <cstdio>
#include <cstring>
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"

static char s_lineBuf[0x20];

namespace SavedataAnalyzer {

StoryCheck::StoryCheck(SaveData *save) {
    m_save = save;
}

s32 StoryCheck::GetStageFlags(Stage::Id stage) {
    return m_stageFlags[stage];
}

bool StoryCheck::Analyze() {
    SaveData *save;
    if (m_save) {
        save = m_save;
    } else {
        SaveData *globalSave = SaveData::Instance();
        save = globalSave;
        if (!globalSave) {
            return false;
        }
    }

    m_lines.clear();
    std::memset(m_stageFlags, 0, sizeof(m_stageFlags));

    /* What the player has cleared so far. */
    for (int stage = 0; stage < Stage::Count; ++stage) {
        StageRecord &record = save->m_current.game.stageRecords[stage];
        if (record.clearCount != 0) {
            m_stageFlags[stage] |= STAGE_FLAG_CLEARED;
            for (int mission = 0; mission < Mission::Type::Count; ++mission) {
                if (record.missions[mission].isCleared) {
                    Line line;
                    //! @bug The original adds the flag to line.flags before anything sets the word.
#ifndef SHADOW_MATCHING
                    line.flags = 0;
#endif
                    const StageInfo *info =
                        StageInfoTable::Instance()->GetRecord(static_cast<Stage::Id>(stage));
                    line.fromStage = info->stageNumber;
                    Stage::Id next = info->missions[mission].nextStage;
                    line.toStage = StageInfoTable::Instance()->GetRecord(next)->stageNumber;
                    line.flags |= Line::FLAG_CLEARED;

                    std::sprintf(s_lineBuf, "line%3d-%3d", line.fromStage, line.toStage);
                    std::string name = std::string(s_lineBuf);
                    std::map<std::string, Line>::iterator it = m_lines.find(name);
                    if (it == m_lines.end()) {
                        m_lines.insert(std::pair<const std::string, Line>(name, line));
                    }
                }
            }
        }
    }

    /* The current route. */
    int i;
    StoryProgress *progress = &save->m_current.game.progress;
    for (i = 0; i < progress->clearedStageCount; ++i) {
        m_stageFlags[progress->route[i]] |= STAGE_FLAG_ON_ROUTE;

        Line line;
        //! @bug The original adds the flag to line.flags before anything sets the word.
#ifndef SHADOW_MATCHING
        line.flags = 0;
#endif
        line.fromStage = StageInfoTable::Instance()->GetRecord(progress->route[i])->stageNumber;
        line.toStage = StageInfoTable::Instance()->GetRecord(progress->route[i + 1])->stageNumber;
        line.flags |= Line::FLAG_ON_ROUTE;

        std::sprintf(s_lineBuf, "line%3d-%3d", line.fromStage, line.toStage);
        std::string name = std::string(s_lineBuf);
        std::map<std::string, Line>::iterator it = m_lines.find(name);
        if (it == m_lines.end()) {
            m_lines.insert(std::pair<const std::string, Line>(name, line));
        } else {
            it->second.flags |= Line::FLAG_ON_ROUTE;
        }
    }

    m_stageFlags[progress->route[progress->clearedStageCount]] |= STAGE_FLAG_CURRENT;
    return true;
}

} // namespace SavedataAnalyzer
