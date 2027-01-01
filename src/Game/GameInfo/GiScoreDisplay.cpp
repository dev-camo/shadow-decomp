/* TGiScoreDisplay (class name from RTTI): the task that shows the stage time of the in-game
 * display, with its implementation class TGiScoreDisplayImpl (name from the RTTI name of its draw
 * callback's binder). File name inferred from the class, without its T (see VehicleCar.cpp). Method
 * and member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/GameInfo/GiScoreDisplay.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/GameInfo/GameInfomation.h"
#include "Game/GameInfo/GiNumberDisplay.h"
#include "Game/Common/PlayTime.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/System/CsdSystem.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <cstdio>
#include <dolphin/types.h>

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* The time display, drawn through a draw layer in its draw callback. The callback returns at once
 * while g_gameState.displayFlags.isShown[0] is clear, and in one-player play also when
 * StageStatus::GetPlayer(0) returns null. Otherwise:
 * - while g_gameState.clock.timeLimit is positive, it processes g_gameState.clock.remainingTime:
 *   UpdateRemainingTime colours m_numbers[4], updates the step state and pulse, and at a step asks
 *   for SE_SY22_SWITCH when g_gameState.displayFlags.isShown[2] is set. The time itself is drawn
 *   only while that is set too;
 * - it draws the stage time (clock.stageTime) with m_numbers[0], except in two-player play
 *   (g_gameState.currentStage.isTwoPlayer set) when the time in clock.remainingTime was just drawn:
 *   that time then takes its place at (320, 41). In one-player play both are drawn, the time in
 *   clock.remainingTime below the stage time;
 * - in one-player play, the three scores of player 0;
 * - in two-player play, the CSD project 2P_Star, whose star nodes star1P_1 and star1P_2 are shown
 *   while sequence.firstPlayerWins is above 0 and 1, and star2P_1 and star2P_2 while
 *   sequence.secondPlayerWins is (inferred: the rounds each player has won).
 *
 * How it must be used (from what the functions check and what they do not):
 * - TGiScoreDisplay's constructor assumes that allocating this object succeeds: this object's
 *   constructor sets up the draw callback, so the display exists only through it.
 * - The constructor requires live RenderLevelManager::Instance() and, in two-player play,
 *   TCsdSystem::Instance() objects and a non-null draw layer from CreateRender. It uses the new
 *   project and number displays without a null check (operator new is assumed to succeed) and
 *   checks the scene and node lookups.
 * - The draw callback holds the raw `this`: the layer must not draw after the object is destroyed,
 *   so nothing else may keep the layer drawing once m_layer is released.
 * - The draw callback reads g_gameState.currentStage.isTwoPlayer again on every call: the project
 *   exists only if the flag was set when the object was constructed, and the two-player branch uses
 *   it without a null check. In one-player play it requires a live StageStatus::Instance().
 * - The draw callback returns at once while g_gameState.displayFlags.isShown[0] is clear, so a step
 *   is measured against the time of the last call that reached UpdateRemainingTime, starting from
 *   the zero time that the constructor leaves in m_lastTime.
 * - TGiScoreDisplay's Update uses m_impl without a null check (the constructor always sets it).
 * - The sound request uses AudioManager::Instance(), which constructs its manager on first use, and
 *   ignores the result of AudioManager::Play, which can return false without playing anything.
 * - The times are split by PlayTime, which requires finite values whose truncated seconds fit in
 *   s32. A time of 100 minutes or more is shown as 99:59:99. The text buffer assumes times that are
 *   not negative; see its comment. */
class TGiScoreDisplayImpl {
  public:
    TGiScoreDisplayImpl();
    ~TGiScoreDisplayImpl();

    void OnDraw(RednerDrawArgs &args);
    /* Colours the digits for time and makes them pulse when it crosses a step (name and behaviour
     * inferred from the body; confirmed member function in the North American Xbox release at
     * 0x27FBE0). */
    void UpdateRemainingTime(boost::shared_ptr<TGiNumberDisplay> numbers, PlayTime time);

    /* Shrinks the pulse by dt, down to 1 (name inferred).
     * Matching workaround: an inline member, because TGiScoreDisplay::Update calls the scoped
     * pointer's operator-> out of line (USA (GUPE8P) 0x80201008, 0x58 bytes for Update), as happens
     * at the inline depth of 1 where the member called through it is inline (as for SetScale, whose
     * second caller is in the next file). Measured direct forms in Update (the arithmetic through
     * m_impl->, through a pointer from m_impl.operator->() or m_impl.get(), through a reference to
     * *m_impl or to the member) all expand the operator in place, giving a 0x28-byte Update without
     * the out-of-line accessor. No other code supports this member's boundary or name; revisit if
     * another build or caller shows it. */
    void UpdatePulse(float dt) {
        m_pulse -= dt;
        if (m_pulse < 1.0f) {
            m_pulse = 1.0f;
        }
    }

  private:
    /* 0x00 */ boost::shared_ptr<Render> m_layer;
    /* Created only in two-player play; null otherwise. */
    /* 0x08 */ CProject *m_project;
    /* The stage time, the three counters of player 0's entry (one-player play) and the time in
     * g_gameState.clock.remainingTime. */
    /* 0x0C */ boost::shared_ptr<TGiNumberDisplay> m_numbers[5];
    /* The time that UpdateRemainingTime was last given. */
    /* 0x34 */ PlayTime m_lastTime;
    /* The scale of the digits that UpdateRemainingTime colours: 1.5 after a step, shrinking to
     * 1. */
    /* 0x40 */ float m_pulse;
};
CHECK_SIZEOF(TGiScoreDisplayImpl, 0x44);

/* Writes time as minutes, seconds and centiseconds, or 99:59:99 from 100 minutes on. A file-local
 * helper for the four sites that format a time (not known from the original; with the four sites
 * written out the object is the same). The bytes pass the three values to the constant format
 * too. */
static inline void FormatTime(char *text, const PlayTime &time) {
    int minutes = time.m_minutes;
    if (minutes >= 100) {
        sprintf(text, "99:59:99", minutes, time.m_seconds, time.m_centiseconds);
    } else {
        sprintf(text, "%02d:%02d:%02d", minutes, time.m_seconds, time.m_centiseconds);
    }
}

TGiScoreDisplayImpl::TGiScoreDisplayImpl() {
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteFront));
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&TGiScoreDisplayImpl::OnDraw, this, _1));

    if (g_gameState.currentStage.isTwoPlayer) {
        m_project = new CProject;
        m_project->LoadFile(TCsdSystem::Instance()->GetProjectFileName("CsdFiles/2P_Star", false));
        m_project->CreateScenes(0);

        RCPtr<CScene> scene;
        scene = m_project->GetScene("Star");
        if (scene) {
            RCPtr<CNode> node;
            if ((node = scene->GetNode("star1P_1"))) {
                node->SetHidden(1);
            }
            if ((node = scene->GetNode("star1P_2"))) {
                node->SetHidden(1);
            }
            if ((node = scene->GetNode("star2P_1"))) {
                node->SetHidden(1);
            }
            if ((node = scene->GetNode("star2P_2"))) {
                node->SetHidden(1);
            }
        }
    } else {
        m_project = 0;
    }

    TGiNumberDisplay::Color colors[4] = {
        {255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}};
    for (int i = 0; i < 5; i++) {
        m_numbers[i] = boost::shared_ptr<TGiNumberDisplay>(new TGiNumberDisplay);
        m_numbers[i]->FindTexture(g_numberTexDictionary, "ad_hpasc1");
        m_numbers[i]->SetupGlyphs(64, 64, 16, 18, 4);
        m_numbers[i]->SetColors(colors);
        m_numbers[i]->SetDepth(-2.7f);
    }
    m_pulse = 1.0f;
}

TGiScoreDisplayImpl::~TGiScoreDisplayImpl() {
    if (m_project) {
        delete m_project;
    }
}

void TGiScoreDisplayImpl::OnDraw(RednerDrawArgs &args) {
    if (!g_gameState.displayFlags.isShown[0]) {
        return;
    }

    /* Its size is inferred: every size from 9 to 24 bytes gives the same frame. 16 holds any s32
     * counter in "%08d" or "%07d" (at most 11 characters). A time needs 9 bytes when it is not
     * negative (minutes below 100, seconds below 60, centiseconds below 100); a negative time
     * could need up to 22, so the callers' times are assumed not to be negative. Nothing here
     * bounds the counters. */
    char text[16];
    PlayTime time;

    if (g_gameState.currentStage.isTwoPlayer) {
        bool drawn = false;
        if (g_gameState.clock.timeLimit > 0.0f) {
            time = PlayTime(g_gameState.clock.remainingTime);
            UpdateRemainingTime(m_numbers[4], time);
            if (g_gameState.displayFlags.isShown[2]) {
                drawn = true;
                FormatTime(text, time);
                m_numbers[4]->Draw(320.0f, 41.0f, text, TGiNumberDisplay::ALIGN_CENTER);
            }
        }
        if (!drawn) {
            time = PlayTime(g_gameState.clock.stageTime);
            FormatTime(text, time);
            m_numbers[0]->Draw(320.0f, 41.0f, text, TGiNumberDisplay::ALIGN_CENTER);
        }

        /* Each player's two stars show the rounds that player has won. */
        RCPtr<CScene> scene = m_project->GetScene("Star");
        if (scene) {
            RCPtr<CNode> node;
            if ((node = scene->GetNode("star1P_1"))) {
                if (g_gameState.sequence.firstPlayerWins > 0) {
                    node->SetHidden(0);
                } else {
                    node->SetHidden(1);
                }
            }
            if ((node = scene->GetNode("star1P_2"))) {
                if (g_gameState.sequence.firstPlayerWins > 1) {
                    node->SetHidden(0);
                } else {
                    node->SetHidden(1);
                }
            }
            if ((node = scene->GetNode("star2P_1"))) {
                if (g_gameState.sequence.secondPlayerWins > 0) {
                    node->SetHidden(0);
                } else {
                    node->SetHidden(1);
                }
            }
            if ((node = scene->GetNode("star2P_2"))) {
                if (g_gameState.sequence.secondPlayerWins > 1) {
                    node->SetHidden(0);
                } else {
                    node->SetHidden(1);
                }
            }
        }
        m_project->Update();
        m_project->Draw();
    } else {
        PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(0);
        if (!playerStatus) {
            return;
        }

        time = PlayTime(g_gameState.clock.stageTime);
        FormatTime(text, time);
        m_numbers[0]->Draw(320.0f, 41.0f, text, TGiNumberDisplay::ALIGN_CENTER);

        sprintf(text, "%08d", playerStatus->m_scores.m_normalScore);
        m_numbers[1]->Draw(320.0f, 61.0f, text, TGiNumberDisplay::ALIGN_CENTER);
        sprintf(text, "%07d", playerStatus->m_scores.m_heroScore);
        m_numbers[2]->Draw(477.0f, 61.0f, text, TGiNumberDisplay::ALIGN_LEFT);
        sprintf(text, "%07d", playerStatus->m_scores.m_darkScore);
        m_numbers[3]->Draw(54.0f, 61.0f, text, TGiNumberDisplay::ALIGN_LEFT);

        if (g_gameState.clock.timeLimit > 0.0f) {
            time = PlayTime(g_gameState.clock.remainingTime);
            UpdateRemainingTime(m_numbers[4], time);
            if (g_gameState.displayFlags.isShown[2]) {
                FormatTime(text, time);
                m_numbers[4]->Draw(320.0f, 100.0f, text, TGiNumberDisplay::ALIGN_CENTER);
            }
        }
    }
}

void TGiScoreDisplayImpl::UpdateRemainingTime(boost::shared_ptr<TGiNumberDisplay> numbers,
                                              PlayTime time) {
    /* Yellow, green from one minute up, red below 30 seconds. */
    TGiNumberDisplay::Color colors[4] = {
        {255, 255, 0, 255}, {128, 128, 0, 255}, {64, 64, 0, 255}, {255, 255, 0, 255}};
    if (time.m_minutes >= 1) {
        colors[0].red = colors[1].red = colors[2].red = colors[3].red = 0;
    } else if (time.m_seconds < 30) {
        colors[0].green = colors[1].green = colors[2].green = colors[3].green = 0;
    }
    numbers->SetColors(colors);

    /* A step is each new minute, then every 10 seconds of the last minute, every 5 seconds below
     * 30 and every second below 10. */
    bool step = false;
    if (time.m_minutes < m_lastTime.m_minutes) {
        step = true;
    }
    if (time.m_minutes == 0) {
        if (time.m_seconds >= 30) {
            if (time.m_seconds / 10 < m_lastTime.m_seconds / 10) {
                step = true;
            }
        } else if (time.m_seconds >= 10) {
            if (time.m_seconds / 5 < m_lastTime.m_seconds / 5) {
                step = true;
            }
        } else if (time.m_seconds < m_lastTime.m_seconds) {
            step = true;
        }
    }
    if (step) {
        m_pulse = 1.5f;
        if (g_gameState.displayFlags.isShown[2]) {
            AudioManager::Instance()->Play(SE_SY22_SWITCH, 0, 0);
        }
    }
    m_lastTime = time;
    numbers->SetScale(m_pulse, m_pulse);
}

TGiScoreDisplay::TGiScoreDisplay(Task *parent) : Task(parent), m_impl(new TGiScoreDisplayImpl) {
    m_name = "TGiScoreDisplay";
}

TGiScoreDisplay::~TGiScoreDisplay() {}

void TGiScoreDisplay::Update(float dt) {
    m_impl->UpdatePulse(dt);
}
