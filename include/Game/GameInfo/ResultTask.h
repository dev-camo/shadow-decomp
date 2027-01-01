#ifndef GAME_GAMEINFO_RESULTTASK_H
#define GAME_GAMEINFO_RESULTTASK_H

#include "Game/CSD/csdmProject.h"
#include "Game/GameInfo/GiNumberDisplay.h"
#include "Game/System/Task.h"
#include "Game/Event/PjsSceneTour.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"
#include "Game/GameInfo/ResultManager.h"

struct FileRequest;

/* One line of the result screen (name inferred). The draw function selects the value by type;
 * TYPE_END (-1) ends the list. delay is the number of frames (at 60 a second) before the next line
 * appears. name is not read by any code of the file. layouts[g_resultLayoutIndex] is used. */
struct ResultItem {
    /* Line kinds of the result screen (names inferred from the table's strings; four-byte
     * enumeration in the GameCube builds, single-byte signed enumeration in the PS2 release
     * SLUS-21261 at 0x4BF8E8). */
    enum Type {
        TYPE_END = -1,
        TYPE_HERO_SCORE = 0,
        TYPE_DARK_SCORE = 1,
        TYPE_NORMAL_SCORE = 2,
        TYPE_TIME = 3,
        TYPE_RING = 4,
        TYPE_TIME_BONUS = 5,
        TYPE_TOTAL = 6
    };

    /* 0x00 */ Type type;
    /* 0x04 */ s32 delay;
    /* 0x08 */ const char *name;
    /* 0x0C */ TGiNumberDisplay::Layout layouts[2];
};
CHECK_SIZEOF(ResultItem, 0xC4);

/* ResultTask (class name from RTTI): the stage result screen. It loads the CSD project
 * CsdFiles/Result with the language suffix, plays the scenes "Main" and "Rank", shows the lines of
 * the table for its type one after another (the counters of player 0's entry, the time, the
 * rings, the time bonus and the total), then the rank. Member names are inferred. */
class ResultTask : public Task {
  public:
    /* Screen states (names inferred from Update, OnLoaded, Init, and ShowRank; four-byte
     * enumeration in the GameCube builds, single-byte enumeration in the PS2 release SLUS-21261 at
     * 0x4BF540, 0x4C02EC, and 0x4C0478). STATE_UNUSED_6 is never stored and shares the STATE_DONE
     * branch. */
    enum State {
        STATE_LOADING = 0,
        STATE_OPEN = 1,
        STATE_REVEAL = 2,
        STATE_RANK = 3,
        STATE_WAIT = 4,
        STATE_DONE = 5,
        STATE_UNUSED_6 = 6,
        STATE_FAILED = 7
    };

    /* type: RESULT_TYPE_HERO, RESULT_TYPE_DARK, RESULT_TYPE_NORMAL, or RESULT_TYPE_BOSS (from the
     * tables' first lines and the motions "HeroOpen", "DarkOpen", "NormalOpen" and "BossOpen"). */
    ResultTask(Task *parent, ResultType type);
    virtual ~ResultTask();
    virtual void Update(float dt);

    bool Init();
    static void OnLoaded(FileRequest *request);
    void DrawItems();
    bool RevealNext(float dt);
    void ShowRank();
    void ComputeTotal();

    /* 0x28 */ Chao::CSD::CProject m_project;
    /* 0x74 */ TPjsSceneTour m_main;
    /* 0x88 */ TPjsSceneTour m_rank;
    /* 0x9C */ ResultType m_type;
    /* STATE_LOADING while the project loads (and for good when the request was not queued),
     * STATE_OPEN once loaded, STATE_REVEAL while the lines appear, STATE_RANK after the rank,
     * STATE_WAIT while it waits, STATE_DONE when done, STATE_FAILED when the request had no data or
     * the project no scene list. ShowRank also sets STATE_FAILED when the "Rank" scene has no
     * "rank_alphabet" node, but Update sets STATE_RANK right after it. */
    /* 0xA0 */ State m_state;
    /* Unused enumeration slot (State inferred; occupies at most 2 bytes in the PS2 release
     * (SLUS-21261), where m_count is at 0xA4 (0x4BF7D0), m_timer at 0xA8 (0x4BF7BC), and
     * m_timeBonus at 0xB4 (0x4BF0C4), versus 4 bytes on GameCube). */
    /* 0xA4 */ State field_0xA4;
    /* 0xA8 */ ResultItem *m_items;
    /* The number of lines shown. */
    /* 0xAC */ s32 m_count;
    /* 0xB0 */ float m_timer;
    /* Counts down in STATE_RANK; SE_SY09_RANKING plays when it runs out. */
    /* 0xB4 */ float m_rankSoundTimer;
    /* Counts down in STATE_WAIT; when it runs out with rank RANK_A (0), voice 0x24E plays. */
    /* 0xB8 */ float m_rankVoiceTimer;
    /* 0xBC */ s32 m_timeBonus;
    /* 0xC0 */ boost::shared_ptr<TGiNumberDisplay> m_numbers;
};
CHECK_SIZEOF_GC(ResultTask, 0xC8);
CHECK_SIZEOF_PS2(ResultTask, 0xC0);

#endif
