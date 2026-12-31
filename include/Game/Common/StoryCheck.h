#ifndef GAME_COMMON_STORYCHECK_H
#define GAME_COMMON_STORYCHECK_H

#include <dolphin/types.h>
#include <map>
#include <string>
#include "Game/Stage/StageId.h"
#include "layout_check.h"

class SaveData;

namespace SavedataAnalyzer {

/* Works out which stages of the story, and which lines between them in the chart of the routes, the
 * player has cleared and which lie on the current route. The class name comes from the original's
 * type strings for the shared pointer that AdvReal::SelectMode keeps to one (the checked deleter
 * and counted implementation of SavedataAnalyzer::StoryCheck); the other names are inferred.
 * folderStoryRoute's file holds the out-of-line copy of the implicit destructor, which destroys the
 * tree at 0x4 and, in each 0x24-byte node, the string at 0xC. Addresses in this header are USA
 * (GUPE8P) ones. */
class StoryCheck {
  public:
    /* The bits of m_stageFlags. */
    enum StageFlag {
        STAGE_FLAG_CLEARED = 0x1,  /* the player has reached a goal in the stage */
        STAGE_FLAG_ON_ROUTE = 0x2, /* the current route has passed the stage */
        STAGE_FLAG_CURRENT = 0x4   /* the stage is the next one to be played on it */
    };

    /* The line from one stage to the next. The copy constructor of the pair of name and line
     * (0x801AC810) copies the string and then these three words. */
    struct Line {
        /* The bits of flags. */
        enum Flag {
            FLAG_CLEARED = 0x1, /* the mission that leads along the line is cleared */
            FLAG_ON_ROUTE = 0x2 /* the current route has passed the line */
        };

        /* 0x0 */ s32 fromStage; /* StageInfo::stageNumber of the stage where the line begins */
        /* 0x4 */ s32 toStage;   /* and of the one to which it leads */
        /* 0x8 */ s32 flags;
    };

    /* Constructs the empty map. save may be null, as folderStoryRoute passes it: Analyze then takes
     * SaveData::Instance(). */
    StoryCheck(SaveData *save);

    /* Fills m_lines and m_stageFlags anew from the save data. Returns false when there is no save
     * object and true otherwise; no known caller looks at the result, whose type is inferred from
     * the 0 and 1 in r3.
     *
     * Unchecked: the entries of the story's route (StoryProgress::route) up to and including the
     * one at clearedStageCount must be stages. For a cleared mission that no stage follows
     * (Stage::End), the number of the next stage is read from the bytes before the table of the
     * stages. */
    bool Analyze();

    /* Returns the StageFlag bits of stage, which is not checked. The original's parameter is the
     * enumeration too: the PS2 release (SLUS-21261) narrows it to a byte before it indexes the
     * words (0x45CB20). */
    s32 GetStageFlags(Stage::Id stage);

  private:
    /* Reconstruction safeguards: the object owns its tree and the native copy contract is unknown,
     * so copying and assignment are declared private and left undefined. */
    StoryCheck(const StoryCheck &);
    StoryCheck &operator=(const StoryCheck &);

    /* The save data to look at, or null for SaveData::Instance(). */
    /* 0x00 */ SaveData *m_save;
    /* The lines by their names in the chart, "line%3d-%3d" with the numbers of the two stages. The
     * search orders the names with std::less<std::string> (0x801AC308). Nothing in the GameCube
     * releases reads the map. */
    /* 0x04 */ std::map<std::string, Line> m_lines;
    /* One word for each stage, inferred from the size. */
    /* 0x14 */ s32 m_stageFlags[Stage::Count];
};
CHECK_SIZEOF(StoryCheck::Line, 0xC);
CHECK_SIZEOF(StoryCheck, 0x100);

} // namespace SavedataAnalyzer

#endif
