/* ResultTask (class name from RTTI): the stage result screen. File name inferred from the class.
 * Method and member names are inferred. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/GameInfo/ResultTask.h"
#include "Game/CSD/csdmScene.h"
#include "Game/Common/TGameDefaultParam.h"
#include "Game/GameInfo/TGameInfomation.h"
#include "Game/System/AllocateMemory.h"
#include "Game/System/FileManager.h"
#include "Game/Common/PlayTime.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/GameInfo/ResultManager.h"
#include "Game/System/TCsdSystem.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Peripheral/PadButtonSet.h"
#include <cstdio>
#include <dolphin/types.h>

using Chao::CSD::CNode;
using Chao::CSD::CScene;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;

/* The lines of the result screen for each type (data of the file). */
static ResultItem s_heroItems[8] = {
    {ResultItem::TYPE_HERO_SCORE,
     20,
     "Hero Score",
     {{252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_DARK_SCORE,
     20,
     "Dark Score",
     {{252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_NORMAL_SCORE,
     20,
     "Normal Score",
     {{252,
       226,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       226,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_TIME,
     20,
     "Time",
     {{252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_RING,
     20,
     "Ring",
     {{318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_TIME_BONUS,
     20,
     "TimeBonus",
     {{252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_TOTAL,
     20,
     "Total",
     {{252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_END,
     120,
     "lol",
     {{82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
};

static ResultItem s_darkItems[8] = {
    {ResultItem::TYPE_DARK_SCORE,
     20,
     "Dark Score",
     {{252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_HERO_SCORE,
     20,
     "Hero Score",
     {{252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_NORMAL_SCORE,
     20,
     "Normal Score",
     {{252,
       226,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       226,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_TIME,
     20,
     "Time",
     {{252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_RING,
     20,
     "Ring",
     {{318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_TIME_BONUS,
     20,
     "TimeBonus",
     {{252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_TOTAL,
     20,
     "Total",
     {{252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_END,
     120,
     "lol",
     {{82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
};

static ResultItem s_normalItems[6] = {
    {ResultItem::TYPE_NORMAL_SCORE,
     20,
     "Normal Score",
     {{252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       158,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_TIME,
     20,
     "Time",
     {{252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       273,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_RING,
     20,
     "Ring",
     {{318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {318,
       294,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_TIME_BONUS,
     20,
     "TimeBonus",
     {{252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       316,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_TOTAL,
     20,
     "Total",
     {{252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       365,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_END,
     120,
     "lol",
     {{82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
};

static ResultItem s_bossItems[2] = {
    {ResultItem::TYPE_TIME,
     20,
     "Time",
     {{252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {252,
       192,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
    {ResultItem::TYPE_END,
     120,
     "lol",
     {{82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT},
      {82,
       413,
       1.0f,
       1.0f,
       {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
       0.0f,
       -2.7f,
       TGiNumberDisplay::ALIGN_LEFT}}},
};

static ResultItem *s_items[4] = {s_heroItems, s_darkItems, s_normalItems, s_bossItems};
static const char *s_openMotions[4] = {"HeroOpen", "DarkOpen", "NormalOpen", "BossOpen"};

/* The load request for the project file; Init fills it in and OnLoaded reads it. */
static FileRequest s_request;

/* How it must be used (from what the functions check and what they do not):
 * - Init requires live TCsdSystem::Instance() and FileManager::Instance() objects and a language in
 *   g_gameState.languageSettings that selects one of the six suffixes. It fills the static request
 *   (whose user data is the raw `this`) and passes it to the file manager's LoadAsync, ignoring the
 *   result: when the request is not queued, OnLoaded is never called and the task stays in
 *   STATE_LOADING. The file queue takes the request's words, including the raw task pointer, so the
 *   task must outlive the queued load (nothing here cancels it). The descriptor is one static
 *   object that every Init overwrites; nothing checks that a previous request is still queued, so a
 *   caller must not start a second result screen while one is loading.
 * - OnLoaded sets STATE_FAILED when the request has no data or the project gives no scene list.
 *   Otherwise it takes the "Main" and "Rank" scenes without checking either result, and Update and
 *   ShowRank then use both scenes.
 * - Update does nothing in STATE_LOADING. It draws the project only while
 *   g_gameState.displayFlags.isShown[1] is set, and uses the number display created by Init without
 *   a check.
 * - The lines come from the table for m_type, which must be RESULT_TYPE_HERO to RESULT_TYPE_BOSS;
 *   the table must end with a line of ResultItem::TYPE_END before RevealNext passes its end. The
 *   layout index g_resultLayoutIndex must be 0 or 1 (it is not checked).
 * - ShowRank reads the current stage's record of the static TGameDefaultParam object
 *   (g_gameState.currentStage.stage is not checked); RESULT_TYPE_BOSS must reach ShowRank with
 *   g_gameState.currentStage.isBoss set. The stage time g_gameState.clock.stageTime must be finite
 *   with a truncated value that fits in s32 (PlayTime's conversion). */
ResultTask::ResultTask(Task *parent, ResultType type) : Task(parent), m_type(type) {
    m_name = "ResultTask";
    Init();
    m_rankSoundTimer = 1.0833334f;
    m_rankVoiceTimer = 1.0f;
}

ResultTask::~ResultTask() {}

void ResultTask::Update(float dt) {
    if (m_state == STATE_LOADING) {
        return;
    }

    /* Whether either scene still plays a motion (TPjsSceneTour::Update gives 1 or 0 for each).
     * Matching workaround: the two results in int locals added in that order. One expression calls
     * the "Rank" scene first or swaps the add's operands, and bool locals keep a separate mask;
     * with the int locals the code is the original's. Revisit when another build shows the form. */
    int mainPlaying = m_main.Update(false);
    int rankPlaying = m_rank.Update(false);
    bool playing = (mainPlaying + rankPlaying) != 0;
    if (g_gameState.displayFlags.isShown[1]) {
        m_project.Draw();
    }

    switch (m_state) {
    case STATE_OPEN:
        if (!playing) {
            m_items = s_items[m_type];
            ComputeTotal();
            m_state = STATE_REVEAL;
        }
        break;
    case STATE_REVEAL:
        DrawItems();
        if (RevealNext(dt)) {
            /* ShowRank sets STATE_FAILED when the "Rank" scene has no "rank_alphabet" node, but the
             * state then becomes STATE_RANK here all the same. */
            ShowRank();
            m_state = STATE_RANK;
        }
        break;
    case STATE_RANK:
        DrawItems();
        m_timer -= dt;
        m_rankSoundTimer -= dt;
        if (m_rankSoundTimer <= 0.0f) {
            AudioManager::Instance()->Play(SE_SY09_RANKING, 0, 0);
            m_rankSoundTimer = 10000.0f;
        }
        if (m_timer <= 0.0f) {
            m_state = STATE_WAIT;
            m_timer = 4.0f;
        }
        break;
    case STATE_WAIT:
        m_timer -= dt;
        if (m_timer <= 0.0f || IsButtonSetPressed(BUTTON_SET_DECIDE, 4)) {
            m_state = STATE_DONE;
        }
        if (m_rankVoiceTimer < 0.0f) {
            if (g_gameState.currentStage.rank == RANK_A) {
                m_rankVoiceTimer = 10000.0f;
                AudioManager::Instance()->PlaySerif(0x24E, -1, -1);
            }
        } else {
            m_rankVoiceTimer -= dt;
        }
        DrawItems();
        break;
    case STATE_DONE:
    case STATE_UNUSED_6:
        DrawItems();
        break;
    case STATE_FAILED:
        break;
    }
}

/* Requests the project file and creates the number display; returns true. The request is the
 * static s_request (see the contract above the constructor). */
bool ResultTask::Init() {
    char path[64];
    const Language language = g_gameState.languageSettings.language;
    sprintf(path, "CsdFiles/Result%s", g_languageSuffixes[language]);
    s_request.path = TCsdSystem::Instance()->GetProjectFileName(path, false);
    s_request.data = 0;
    s_request.size = 0;
    s_request.userData = this;
    s_request.callback = OnLoaded;
    FileManager::Instance()->LoadAsync(&s_request, READ_PRIORITY_NORMAL);

    m_numbers = boost::shared_ptr<TGiNumberDisplay>(new TGiNumberDisplay);
    m_numbers->FindTexture(g_numberTexDictionary, "ad_hpasc1");
    m_numbers->SetupGlyphs(64, 64, 16, 18, 4);
    m_state = STATE_LOADING;
    return true;
}

void ResultTask::OnLoaded(FileRequest *request) {
    ResultTask *task = static_cast<ResultTask *>(request->userData);
    if (!request->data) {
        task->m_state = STATE_FAILED;
        return;
    }

    task->m_project.Load(request->data, request->size, 0);
    FreeMemory(request->data);
    RCPtr<CSceneList> scenes = task->m_project.CreateScenes(0);
    if (scenes != RCPtr<CSceneList>(0)) {
        task->m_main.SetScene(scenes->GetScene("Main"));
        task->m_rank.SetScene(scenes->GetScene("Rank"));
        task->m_main.Stop();
        task->m_rank.Stop();
        task->m_main.AddMotion(s_openMotions[task->m_type], TPjsSceneTour::REPEAT_ONCE);
        task->m_state = STATE_OPEN;
        task->m_timer = 1.6666666f;
        task->m_count = 0;
        return;
    }
    task->m_state = STATE_FAILED;
}

/* Draws the first m_count lines. The values are read when they are drawn: counters 1, 2 and 0 of
 * player 0's entry (hero, dark and normal score), the stage time, the rings of player 0's ring
 * count record, the time bonus and the total in g_gameState.currentStage.score. */
void ResultTask::DrawItems() {
    /* Sizes 29 to 36 give the original frame (measured). An integer field is at most 11
     * characters; the time text is 8 for a non-negative time (minutes below 100, or the fixed
     * "99:59:99"). */
    char text[32];

    for (int i = 0; i < m_count; i++) {
        ResultItem *item = &m_items[i];
        TGiNumberDisplay::Layout *layout = &item->layouts[g_resultLayoutIndex];
        switch (item->type) {
        case ResultItem::TYPE_HERO_SCORE:
            m_numbers->SetColors(layout->colors);
            m_numbers->SetDepth(layout->depth);
            m_numbers->SetScale(layout->scaleX, layout->scaleY);
            m_numbers->SetSpacing(layout->spacing);
            sprintf(text, "%8d", StageStatus::Instance()->GetPlayer(0)->m_scores.m_heroScore);
            m_numbers->Draw(layout->x, layout->y, text, layout->align);
            break;
        case ResultItem::TYPE_DARK_SCORE:
            m_numbers->SetColors(layout->colors);
            m_numbers->SetDepth(layout->depth);
            m_numbers->SetScale(layout->scaleX, layout->scaleY);
            m_numbers->SetSpacing(layout->spacing);
            sprintf(text, "%8d", StageStatus::Instance()->GetPlayer(0)->m_scores.m_darkScore);
            m_numbers->Draw(layout->x, layout->y, text, layout->align);
            break;
        case ResultItem::TYPE_NORMAL_SCORE:
            m_numbers->SetColors(layout->colors);
            m_numbers->SetDepth(layout->depth);
            m_numbers->SetScale(layout->scaleX, layout->scaleY);
            m_numbers->SetSpacing(layout->spacing);
            sprintf(text, "%8d", StageStatus::Instance()->GetPlayer(0)->m_scores.m_normalScore);
            m_numbers->Draw(layout->x, layout->y, text, layout->align);
            break;
        case ResultItem::TYPE_TIME: {
            m_numbers->SetColors(layout->colors);
            m_numbers->SetDepth(layout->depth);
            m_numbers->SetScale(layout->scaleX, layout->scaleY);
            m_numbers->SetSpacing(layout->spacing);
            PlayTime time(g_gameState.clock.stageTime);
            if (time.m_minutes >= 100) {
                sprintf(text, "99:59:99");
            } else {
                sprintf(text, "%02d:%02d:%02d", time.m_minutes, time.m_seconds,
                        time.m_centiseconds);
            }
            m_numbers->Draw(layout->x, layout->y, text, layout->align);
            break;
        }
        case ResultItem::TYPE_RING:
            m_numbers->SetColors(layout->colors);
            m_numbers->SetDepth(layout->depth);
            m_numbers->SetScale(layout->scaleX, layout->scaleY);
            m_numbers->SetSpacing(layout->spacing);
            sprintf(text, "%3d", StageStatus::Instance()->GetPlayer(0)->m_rings.Get());
            m_numbers->Draw(layout->x, layout->y, text, layout->align);
            break;
        case ResultItem::TYPE_TIME_BONUS:
            m_numbers->SetColors(layout->colors);
            m_numbers->SetDepth(layout->depth);
            m_numbers->SetScale(layout->scaleX, layout->scaleY);
            m_numbers->SetSpacing(layout->spacing);
            sprintf(text, "%8d", m_timeBonus);
            m_numbers->Draw(layout->x, layout->y, text, layout->align);
            break;
        case ResultItem::TYPE_TOTAL:
            m_numbers->SetColors(layout->colors);
            m_numbers->SetDepth(layout->depth);
            m_numbers->SetScale(layout->scaleX, layout->scaleY);
            m_numbers->SetSpacing(layout->spacing);
            sprintf(text, "%8d", g_gameState.currentStage.score);
            m_numbers->Draw(layout->x, layout->y, text, layout->align);
            break;
        }
    }
}

/* Counts the timer down; when it runs out, shows one more line and waits that line's delay. Returns
 * true when the line just shown is the end marker (ResultItem::TYPE_END), otherwise requests sound
 * SE_SY07_COUNTEND and returns false. */
bool ResultTask::RevealNext(float dt) {
    m_timer -= dt;
    if (m_timer <= 0.0f) {
        m_count++;
        m_timer = m_items[m_count - 1].delay / 60.0f;
        if (m_items[m_count - 1].type == ResultItem::TYPE_END) {
            return true;
        }
        AudioManager::Instance()->Play(SE_SY07_COUNTEND, 0, 0);
    }
    return false;
}

/* Shows the rank (called from Update in STATE_REVEAL, which sets STATE_RANK afterwards): the index
 * of the first of the four thresholds of the stage's record (that of TGameDefaultParam for
 * g_gameState.currentStage.stage, which is not checked) that the total reaches, or 4 when it
 * reaches none. It sets the "rank_alphabet" node's pattern, plays "RankOpen" and stores the rank in
 * g_gameState.currentStage.rank. While currentStage.isBoss is set (GoalAction then creates
 * RESULT_TYPE_BOSS, whose only line is the time), the total must be at most Mission::Type::Normal's
 * threshold; otherwise it must be at least the threshold of the type's mission. It sets
 * STATE_FAILED and returns when the "Rank" scene has no "rank_alphabet" node. kind is left unset
 * for RESULT_TYPE_BOSS while isBoss is clear, so RESULT_TYPE_BOSS must reach it with isBoss set. */
void ResultTask::ShowRank() {
    RCPtr<CNode> node = m_rank.GetScene()->GetNode("rank_alphabet");
    if (node == RCPtr<CNode>(0)) {
        m_state = STATE_FAILED;
        return;
    }

    int rank;
    Mission::Type::Id kind;
    for (rank = 0; rank < 4; rank++) {
        if (g_gameState.currentStage.isBoss) {
            kind = Mission::Type::Normal;
            if (g_gameState.currentStage.score <= TGameDefaultParam::Instance()
                                                      ->m_stages[g_gameState.currentStage.stage]
                                                      .missions[kind]
                                                      .rankScores[rank]) {
                break;
            }
        } else {
            switch (m_type) {
            case RESULT_TYPE_DARK:
                kind = Mission::Type::Dark;
                break;
            case RESULT_TYPE_HERO:
                kind = Mission::Type::Hero;
                break;
            case RESULT_TYPE_NORMAL:
                kind = Mission::Type::Normal;
                break;
            }
            if (g_gameState.currentStage.score >= TGameDefaultParam::Instance()
                                                      ->m_stages[g_gameState.currentStage.stage]
                                                      .missions[kind]
                                                      .rankScores[rank]) {
                break;
            }
        }
    }
    node->SetPattern(rank);
    m_rank.AddMotion("RankOpen", TPjsSceneTour::REPEAT_ONCE);
    g_gameState.currentStage.rank = static_cast<StageRank>(rank);
}

/* Computes the time bonus and the total. With the stage time's whole seconds (minutes * 60 +
 * seconds of g_gameState.clock.stageTime), the bonus is 50000 below 90 seconds and otherwise
 * 50000 - 80 * seconds, not below 0 (so it drops to 42800 at 90 seconds). A hero result adds the
 * hero score and subtracts the dark score, a dark one the reverse, and both then add the normal
 * score and the bonus; a normal result adds the normal score and the bonus; a boss result
 * (RESULT_TYPE_BOSS) is the whole seconds, with the bonus set to 0. The total, not below 0, goes to
 * g_gameState.currentStage.score. */
void ResultTask::ComputeTotal() {
    StageStatus *stageStatus = StageStatus::Instance();
    g_gameState.currentStage.score = 0;
    m_timeBonus = 0;

    PlayTime time(g_gameState.clock.stageTime);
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
    case RESULT_TYPE_HERO:
        g_gameState.currentStage.score += stageStatus->GetPlayer(0)->m_scores.m_heroScore;
        g_gameState.currentStage.score -= stageStatus->GetPlayer(0)->m_scores.m_darkScore;
        g_gameState.currentStage.score += stageStatus->GetPlayer(0)->m_scores.m_normalScore;
        g_gameState.currentStage.score += m_timeBonus;
        break;
    case RESULT_TYPE_DARK:
        g_gameState.currentStage.score -= stageStatus->GetPlayer(0)->m_scores.m_heroScore;
        g_gameState.currentStage.score += stageStatus->GetPlayer(0)->m_scores.m_darkScore;
        g_gameState.currentStage.score += stageStatus->GetPlayer(0)->m_scores.m_normalScore;
        g_gameState.currentStage.score += m_timeBonus;
        break;
    case RESULT_TYPE_NORMAL:
        g_gameState.currentStage.score += stageStatus->GetPlayer(0)->m_scores.m_normalScore;
        g_gameState.currentStage.score += m_timeBonus;
        break;
    case RESULT_TYPE_BOSS:
        m_timeBonus = 0;
        g_gameState.currentStage.score = seconds;
        break;
    }
    if (g_gameState.currentStage.score < 0) {
        g_gameState.currentStage.score = 0;
    }
}

bool ResultManager::Open(ResultType type) {
    Close();
    m_task = new ResultTask(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite), type);
    return true;
}

bool ResultManager::IsFinished() {
    if (m_task) {
        ResultTask *task = dynamic_cast<ResultTask *>(m_task);
        if (task) {
            if (task->m_state == ResultTask::STATE_DONE ||
                task->m_state == ResultTask::STATE_FAILED) {
                return true;
            }
            return false;
        }
    }
    return true;
}
