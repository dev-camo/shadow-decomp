#ifndef GAME_RESULTTASK_H
#define GAME_RESULTTASK_H

#include "Game/CSD/csdmProject.h"
#include "Game/TGiNumberDisplay.h"
#include "Game/Task.h"
#include "Game/UnkSceneMotions_8003DD20.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkFileRequest_80045044;

/* How one of the result screen's numbers is drawn (placeholder name; member names inferred from
 * how the draw function passes them to the digit display). */
struct ResultItemStyle {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 y;
    /* 0x08 */ float scaleX;
    /* 0x0C */ float scaleY;
    /* 0x10 */ TGiNumberDisplay::Color colors[4];
    /* Passed to TGiNumberDisplay::fn_800BCB2C, which does not read it. */
    /* 0x50 */ float z;
    /* 0x54 */ float spacing;
    /* 0x58 */ s32 align;
};
CHECK_SIZEOF(ResultItemStyle, 0x5C);

/* One line of the result screen (placeholder name). The draw function selects the value by
 * type (0 to 6); type -1 ends the list. delay is the number of frames (at 60 a second) before
 * the next line appears. name is not read by any code of the file. styles[g_gameInfomationUnk_805EE690] is
 * used. */
struct ResultItem {
    /* 0x00 */ s32 type;
    /* 0x04 */ s32 delay;
    /* 0x08 */ const char *name;
    /* 0x0C */ ResultItemStyle styles[2];
};
CHECK_SIZEOF(ResultItem, 0xC4);

/* ResultTask (class name from RTTI): the stage result screen. It loads the CSD project
 * CsdFiles/Result with the language suffix, plays the scenes "Main" and "Rank", shows the lines of
 * the table for its type one after another (the counters of player 0's entry, the time, the
 * rings, the time bonus and the total), then the rank. Member names are inferred. */
class ResultTask : public Task {
  public:
    /* type: 0 hero, 1 dark, 2 normal, 3 boss (from the tables' first lines and the motions
     * "HeroOpen", "DarkOpen", "NormalOpen" and "BossOpen"). */
    ResultTask(Task *parent, int type);
    virtual ~ResultTask();
    virtual void Update(float dt);

    bool Init();
    static void OnLoaded(UnkFileRequest_80045044 *request);
    void DrawItems();
    bool RevealNext(float dt);
    void ShowRank();
    void ComputeTotal();

    /* 0x28 */ Chao::CSD::CProject m_project;
    /* 0x74 */ UnkSceneMotions_8003DD20 m_main;
    /* 0x88 */ UnkSceneMotions_8003DD20 m_rank;
    /* 0x9C */ s32 m_type;
    /* 0 while the project loads (and for good when the request was not queued), 1 once loaded, 2
     * while the lines appear, 3 after the rank, 4 while it waits, 5 when done, 7 when the request
     * had no data or the project no scene list. ShowRank also sets 7 when the "Rank" scene has no
     * "rank_alphabet" node, but Update sets 3 right after it. */
    /* 0xA0 */ s32 m_state;
    /* 0xA4 */ u8 field_0xA4[0xA8 - 0xA4];
    /* 0xA8 */ ResultItem *m_items;
    /* The number of lines shown. */
    /* 0xAC */ s32 m_count;
    /* 0xB0 */ float m_timer;
    /* Counts down in state 3; sound 0xE009 plays when it runs out. */
    /* 0xB4 */ float field_0xB4;
    /* Counts down in state 4; when it runs out with rank 0, voice 0x24E plays. */
    /* 0xB8 */ float field_0xB8;
    /* 0xBC */ s32 m_timeBonus;
    /* 0xC0 */ boost::shared_ptr<TGiNumberDisplay> m_numbers;
};
CHECK_SIZEOF(ResultTask, 0xC8);

#endif
