/* ResultTask (class name from RTTI): the stage result screen. File name inferred from the class.
 * Method and member names are inferred. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/ResultTask.h"
#include "Game/CSD/csdmScene.h"
#include "Game/TGameDefaultParam.h"
#include "Game/TGameInfomation.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGameTime_801E45A4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkManager_80117578.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_803560C8.h"
#include <cstdio>
#include <dolphin/types.h>

using Chao::CSD::CNode;
using Chao::CSD::CScene;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;

/* The lines of the result screen for each type (data of the file). */
static ResultItem s_heroItems[8] = {
    {0,
     20,
     "Hero Score",
     {{252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {1,
     20,
     "Dark Score",
     {{252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {2,
     20,
     "Normal Score",
     {{252,
       226,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       226,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {3,
     20,
     "Time",
     {{252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {4,
     20,
     "Ring",
     {{318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {5,
     20,
     "TimeBonus",
     {{252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {6,
     20,
     "Total",
     {{252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {-1,
     120,
     "lol",
     {{82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
};

static ResultItem s_darkItems[8] = {
    {1,
     20,
     "Dark Score",
     {{252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {0,
     20,
     "Hero Score",
     {{252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {2,
     20,
     "Normal Score",
     {{252,
       226,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       226,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {3,
     20,
     "Time",
     {{252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {4,
     20,
     "Ring",
     {{318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {5,
     20,
     "TimeBonus",
     {{252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {6,
     20,
     "Total",
     {{252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {-1,
     120,
     "lol",
     {{82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
};

static ResultItem s_normalItems[6] = {
    {2,
     20,
     "Normal Score",
     {{252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {3,
     20,
     "Time",
     {{252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {4,
     20,
     "Ring",
     {{318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {5,
     20,
     "TimeBonus",
     {{252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {6,
     20,
     "Total",
     {{252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {-1,
     120,
     "lol",
     {{82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
};

static ResultItem s_bossItems[2] = {
    {3,
     20,
     "Time",
     {{252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
    {-1,
     120,
     "lol",
     {{82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0},
      {82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       0}}},
};

static ResultItem *s_items[4] = {s_heroItems, s_darkItems, s_normalItems, s_bossItems};
static const char *s_openMotions[4] = {"HeroOpen", "DarkOpen", "NormalOpen", "BossOpen"};

/* The load request for the project file; Init fills it in and OnLoaded reads it. */
static UnkFileRequest_80045044 s_request;

/* How it must be used (from what the functions check and what they do not):
 * - Init requires live TCsdSystem::Instance() and UnkFileManager_800371D8::Instance() objects and a
 *   language index in lbl_8057D6A0.field_0x58 that selects one of the six suffixes. It fills the
 *   static request (whose user data is the raw `this`) and passes it to the file manager's
 *   LoadAsync, ignoring the result: when the request is not queued, OnLoaded is never called and
 *   the task stays in state 0. The file queue takes the request's words, including the raw task
 *   pointer, so the task must outlive the queued load (nothing here cancels it). The descriptor is
 *   one static object that every Init overwrites; nothing checks that a previous request is still
 *   queued, so a caller must not start a second result screen while one is loading.
 * - OnLoaded sets state 7 when the request has no data or the project gives no scene list.
 *   Otherwise it takes the "Main" and "Rank" scenes without checking either result, and Update
 *   and ShowRank then use both scenes.
 * - Update does nothing in state 0. It draws the project only while
 *   lbl_8057D6A0.field_0x148.field_0x0[1] is set, and uses the number display created by Init
 *   without a check.
 * - The lines come from the table for m_type, which must be 0 to 3; the table must end with a
 *   line of type -1 before RevealNext passes its end. The style index g_gameInfomationUnk_805EE690
 *   must be 0 or 1 (it is not checked).
 * - Player 0's entry (fn_80178B5C(UnkManager_80079808::Instance(), 0)) must exist whenever
 *   DrawItems shows a score or ring line and when ComputeTotal runs for types 0 to 2. ShowRank
 *   reads the static TGameDefaultParam object's records with lbl_8057D6A0.field_0xA8.field_0x4 as
 *   the index, which must be 0 to 58; type 3 must reach ShowRank with field_0x9 of that record set.
 *   The stage time lbl_8057D6A0.field_0x88.field_0xC must be finite with a truncated value that
 *   fits in s32 (UnkGameTime_801E45A4's conversion). */
ResultTask::ResultTask(Task *parent, int type) : Task(parent), m_type(type) {
    m_name = "ResultTask";
    Init();
    field_0xB4 = 1.0833334f;
    field_0xB8 = 1.0f;
}

ResultTask::~ResultTask() {}

void ResultTask::Update(float dt) {
    if (m_state == 0) {
        return;
    }

    /* Whether either scene still plays a motion (fn_8003D914 gives 1 or 0 for each).
     * Matching workaround: the two results in int locals added in that order. One expression
     * calls the "Rank" scene first or swaps the add's operands, and bool locals keep a separate
     * mask; with the int locals the code is the original's. Revisit when another build shows the
     * form. */
    int mainPlaying = m_main.fn_8003D914(false);
    int rankPlaying = m_rank.fn_8003D914(false);
    bool playing = (mainPlaying + rankPlaying) != 0;
    if (lbl_8057D6A0.field_0x148.field_0x0[1]) {
        m_project.Draw();
    }

    switch (m_state) {
    case 1:
        if (!playing) {
            m_items = s_items[m_type];
            ComputeTotal();
            m_state = 2;
        }
        break;
    case 2:
        DrawItems();
        if (RevealNext(dt)) {
            /* ShowRank sets state 7 when the "Rank" scene has no "rank_alphabet" node, but the
             * state then becomes 3 here all the same. */
            ShowRank();
            m_state = 3;
        }
        break;
    case 3:
        DrawItems();
        m_timer -= dt;
        field_0xB4 -= dt;
        if (field_0xB4 <= 0.0f) {
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE009, 0, 0);
            field_0xB4 = 10000.0f;
        }
        if (m_timer <= 0.0f) {
            m_state = 4;
            m_timer = 4.0f;
        }
        break;
    case 4:
        m_timer -= dt;
        if (m_timer <= 0.0f || fn_80356260(1, 4)) {
            m_state = 5;
        }
        if (field_0xB8 < 0.0f) {
            if (lbl_8057D6A0.field_0xA8.field_0x14 == 0) {
                field_0xB8 = 10000.0f;
                fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), 0x24E, -1, -1);
            }
        } else {
            field_0xB8 -= dt;
        }
        DrawItems();
        break;
    case 5:
    case 6:
        DrawItems();
        break;
    case 7:
        break;
    }
}

/* Requests the project file and creates the number display; returns true. The request is the
 * static s_request (see the contract above the constructor).
 *
 * Matching workaround: disable dead assignment elimination only for Init. Even with a
 * language local, the default puts the address of lbl_8057D6A0 in r4 instead of r6 at USA
 * (GUPE8P) 0x80203328, changing four of 70 words. A shared inline lookup gives the same
 * difference. Applying the setting file-wide changes seven other functions, three retained.
 * Revisit with the original language accessor or compiler settings. */
#pragma opt_dead_assignments off
bool ResultTask::Init() {
    char path[64];
    const s32 language = lbl_8057D6A0.field_0x58.field_0x0;
    sprintf(path, "CsdFiles/Result%s", lbl_8051D528[language]);
    s_request.path = TCsdSystem::Instance()->fn_800423B8(path, 0);
    s_request.data = 0;
    s_request.field_0x8 = 0;
    s_request.userData = this;
    s_request.callback = OnLoaded;
    UnkFileManager_800371D8::Instance()->LoadAsync(&s_request, 1);

    m_numbers = boost::shared_ptr<TGiNumberDisplay>(new TGiNumberDisplay);
    m_numbers->fn_800BCEA8(lbl_805EE68C, "ad_hpasc1");
    m_numbers->fn_800BCC54(64, 64, 16, 18, 4);
    m_state = 0;
    return true;
}
#pragma opt_dead_assignments reset

void ResultTask::OnLoaded(UnkFileRequest_80045044 *request) {
    ResultTask *task = static_cast<ResultTask *>(request->userData);
    if (request->data == 0) {
        task->m_state = 7;
        return;
    }

    task->m_project.Load(static_cast<const u32 *>(request->data), request->field_0x8, 0);
    fn_80049B34(request->data);
    RCPtr<CSceneList> scenes = task->m_project.fn_8036D598(0);
    if (scenes != RCPtr<CSceneList>(0)) {
        task->m_main.fn_800BAC10(scenes->fn_8036F470("Main"));
        task->m_rank.fn_800BAC10(scenes->fn_8036F470("Rank"));
        task->m_main.fn_8003D9B0();
        task->m_rank.fn_8003D9B0();
        task->m_main.fn_8003DA58(s_openMotions[task->m_type], 1);
        task->m_state = 1;
        task->m_timer = 1.6666666f;
        task->m_count = 0;
        return;
    }
    task->m_state = 7;
}

/* Draws the first m_count lines. The values are read when they are drawn: counters 1, 2 and 0 of
 * player 0's entry (hero, dark and normal score), the stage time, the rings of player 0's ring
 * count record, the time bonus and the total in lbl_8057D6A0.field_0xA8.field_0x10. */
void ResultTask::DrawItems() {
    /* Sizes 29 to 36 give the original frame (measured). An integer field is at most 11
     * characters; the time text is 8 for a non-negative time (minutes below 100, or the fixed
     * "99:59:99"). */
    char text[32];

    for (int i = 0; i < m_count; i++) {
        ResultItem *item = &m_items[i];
        ResultItemStyle *style = &item->styles[g_gameInfomationUnk_805EE690];
        switch (item->type) {
        case 0:
            m_numbers->fn_800BCB7C(style->colors);
            m_numbers->fn_800BCB2C(style->z);
            m_numbers->SetScale(style->scaleX, style->scaleY);
            m_numbers->SetSpacing(style->spacing);
            sprintf(text, "%8d",
                    fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x2C.field_0x0[1]);
            m_numbers->fn_800BC7BC(text, style->align, style->x, style->y);
            break;
        case 1:
            m_numbers->fn_800BCB7C(style->colors);
            m_numbers->fn_800BCB2C(style->z);
            m_numbers->SetScale(style->scaleX, style->scaleY);
            m_numbers->SetSpacing(style->spacing);
            sprintf(text, "%8d",
                    fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x2C.field_0x0[2]);
            m_numbers->fn_800BC7BC(text, style->align, style->x, style->y);
            break;
        case 2:
            m_numbers->fn_800BCB7C(style->colors);
            m_numbers->fn_800BCB2C(style->z);
            m_numbers->SetScale(style->scaleX, style->scaleY);
            m_numbers->SetSpacing(style->spacing);
            sprintf(text, "%8d",
                    fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x2C.field_0x0[0]);
            m_numbers->fn_800BC7BC(text, style->align, style->x, style->y);
            break;
        case 3: {
            m_numbers->fn_800BCB7C(style->colors);
            m_numbers->fn_800BCB2C(style->z);
            m_numbers->SetScale(style->scaleX, style->scaleY);
            m_numbers->SetSpacing(style->spacing);
            UnkGameTime_801E45A4 time(lbl_8057D6A0.field_0x88.field_0xC);
            if (time.m_minutes >= 100) {
                sprintf(text, "99:59:99");
            } else {
                sprintf(text, "%02d:%02d:%02d", time.m_minutes, time.m_seconds,
                        time.m_centiseconds);
            }
            m_numbers->fn_800BC7BC(text, style->align, style->x, style->y);
            break;
        }
        case 4:
            m_numbers->fn_800BCB7C(style->colors);
            m_numbers->fn_800BCB2C(style->z);
            m_numbers->SetScale(style->scaleX, style->scaleY);
            m_numbers->SetSpacing(style->spacing);
            sprintf(text, "%3d",
                    fn_8016F280(&fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x28));
            m_numbers->fn_800BC7BC(text, style->align, style->x, style->y);
            break;
        case 5:
            m_numbers->fn_800BCB7C(style->colors);
            m_numbers->fn_800BCB2C(style->z);
            m_numbers->SetScale(style->scaleX, style->scaleY);
            m_numbers->SetSpacing(style->spacing);
            sprintf(text, "%8d", m_timeBonus);
            m_numbers->fn_800BC7BC(text, style->align, style->x, style->y);
            break;
        case 6:
            m_numbers->fn_800BCB7C(style->colors);
            m_numbers->fn_800BCB2C(style->z);
            m_numbers->SetScale(style->scaleX, style->scaleY);
            m_numbers->SetSpacing(style->spacing);
            sprintf(text, "%8d", lbl_8057D6A0.field_0xA8.field_0x10);
            m_numbers->fn_800BC7BC(text, style->align, style->x, style->y);
            break;
        }
    }
}

/* Counts the timer down; when it runs out, shows one more line and waits that line's delay.
 * Returns true when the line just shown is the end marker (type -1), otherwise requests sound
 * 0xE007 and returns false. */
bool ResultTask::RevealNext(float dt) {
    m_timer -= dt;
    if (m_timer <= 0.0f) {
        m_count++;
        m_timer = m_items[m_count - 1].delay / 60.0f;
        if (m_items[m_count - 1].type == -1) {
            return true;
        }
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE007, 0, 0);
    }
    return false;
}

/* Shows the rank (called from Update in state 2, which sets state 3 afterwards): the index of
 * the first of the four thresholds of the stage's record (the TGameDefaultParam record selected
 * by lbl_8057D6A0.field_0xA8.field_0x4, which must be 0 to 58) that the total reaches, or 4 when
 * it reaches none. It sets the "rank_alphabet" node's pattern, plays "RankOpen" and stores the rank
 * in lbl_8057D6A0.field_0xA8.field_0x14. While field_0x9 of the record at 0xA8 is set
 * (StageActionGoalAction then creates type 3, whose only line is the time), the total must be at
 * most the RANK_N threshold; otherwise it must be at least the threshold of the type's element.
 * It sets state 7 and returns when the "Rank" scene has no "rank_alphabet" node. kind is left unset
 * for type 3 while field_0x9 is clear, so type 3 must reach it with field_0x9 set. */
void ResultTask::ShowRank() {
    RCPtr<CNode> node = m_rank.fn_8003CBEC()->fn_803666B4("rank_alphabet");
    if (node == RCPtr<CNode>(0)) {
        m_state = 7;
        return;
    }

    int rank;
    UnkRankIndex kind;
    for (rank = 0; rank < 4; rank++) {
        if (lbl_8057D6A0.field_0xA8.field_0x9) {
            kind = RANK_N;
            if (lbl_8057D6A0.field_0xA8.field_0x10 <=
                TGameDefaultParam::Instance()
                    ->field_0x10[lbl_8057D6A0.field_0xA8.field_0x4]
                    .field_0x50[kind]
                    .field_0x0[rank]) {
                break;
            }
        } else {
            switch (m_type) {
            case 1:
                kind = RANK_D;
                break;
            case 0:
                kind = RANK_H;
                break;
            case 2:
                kind = RANK_N;
                break;
            }
            if (lbl_8057D6A0.field_0xA8.field_0x10 >=
                TGameDefaultParam::Instance()
                    ->field_0x10[lbl_8057D6A0.field_0xA8.field_0x4]
                    .field_0x50[kind]
                    .field_0x0[rank]) {
                break;
            }
        }
    }
    node.Get()->SetPattern(rank);
    m_rank.fn_8003DA58("RankOpen", 1);
    lbl_8057D6A0.field_0xA8.field_0x14 = rank;
}

/* Computes the time bonus and the total. With the stage time's whole seconds (minutes * 60 +
 * seconds of lbl_8057D6A0.field_0x88.field_0xC), the bonus is 50000 below 90 seconds and otherwise
 * 50000 - 80 * seconds, not below 0 (so it drops to 42800 at 90 seconds). A hero result adds the
 * hero score and subtracts the dark score, a dark one the reverse, and both then add the normal
 * score and the bonus; a normal result adds the normal score and the bonus; a boss result (type 3)
 * is the whole seconds, with the bonus set to 0. The total, not below 0, goes to
 * lbl_8057D6A0.field_0xA8.field_0x10. */
void ResultTask::ComputeTotal() {
    UnkManager_80079808 *manager = UnkManager_80079808::Instance();
    lbl_8057D6A0.field_0xA8.field_0x10 = 0;
    m_timeBonus = 0;

    UnkGameTime_801E45A4 time(lbl_8057D6A0.field_0x88.field_0xC);
    int seconds = time.m_minutes * 60 + time.m_seconds;
    if (seconds < 90) {
        m_timeBonus = 50000;
    } else {
        m_timeBonus = 50000 - seconds * 80;
        if (m_timeBonus < 0) {
            m_timeBonus = 0;
        }
    }

    switch (m_type) {
    case 0:
        lbl_8057D6A0.field_0xA8.field_0x10 += fn_80178B5C(manager, 0)->field_0x2C.field_0x0[1];
        lbl_8057D6A0.field_0xA8.field_0x10 -= fn_80178B5C(manager, 0)->field_0x2C.field_0x0[2];
        lbl_8057D6A0.field_0xA8.field_0x10 += fn_80178B5C(manager, 0)->field_0x2C.field_0x0[0];
        lbl_8057D6A0.field_0xA8.field_0x10 += m_timeBonus;
        break;
    case 1:
        lbl_8057D6A0.field_0xA8.field_0x10 -= fn_80178B5C(manager, 0)->field_0x2C.field_0x0[1];
        lbl_8057D6A0.field_0xA8.field_0x10 += fn_80178B5C(manager, 0)->field_0x2C.field_0x0[2];
        lbl_8057D6A0.field_0xA8.field_0x10 += fn_80178B5C(manager, 0)->field_0x2C.field_0x0[0];
        lbl_8057D6A0.field_0xA8.field_0x10 += m_timeBonus;
        break;
    case 2:
        lbl_8057D6A0.field_0xA8.field_0x10 += fn_80178B5C(manager, 0)->field_0x2C.field_0x0[0];
        lbl_8057D6A0.field_0xA8.field_0x10 += m_timeBonus;
        break;
    case 3:
        m_timeBonus = 0;
        lbl_8057D6A0.field_0xA8.field_0x10 = seconds;
        break;
    }
    if (lbl_8057D6A0.field_0xA8.field_0x10 < 0) {
        lbl_8057D6A0.field_0xA8.field_0x10 = 0;
    }
}

bool fn_80202688(UnkManager_80117578 *manager, int mode) {
    fn_80177FA4(manager);
    manager->field_0x0 = new ResultTask(UnkLayerManager_80046178::Instance()->GetLevel(14), mode);
    return true;
}

bool fn_8020261C(UnkManager_80117578 *manager) {
    if (manager->field_0x0 != 0) {
        ResultTask *task = dynamic_cast<ResultTask *>(manager->field_0x0);
        if (task != 0) {
            if (task->m_state == 5 || task->m_state == 7) {
                return true;
            }
            return false;
        }
    }
    return true;
}
