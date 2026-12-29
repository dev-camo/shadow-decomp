/* GiGameOver (class name from RTTI): the game-over screen task and the functions that
 * StageAction::TryAgainAction calls on it. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GiGameOver.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/TGameInfomation.h"
#include "Game/GameState.h"
#include "Game/Render.h"
#include "Game/TCsdSystem.h"
#include "Game/AudioManager.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <dolphin/types.h>

using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* The CSD project of the screen (name inferred). */
static const char *s_projectName = "csdFiles/GameOver";

/* The single instance (name inferred): the constructor sets it and the destructor clears it. */
static GiGameOver *s_instance;

bool GiGameOver::Create() {
    if (s_instance != 0) {
        return false;
    }
    new GiGameOver(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene));
    return true;
}

bool GiGameOver::Close() {
    if (s_instance == 0) {
        return false;
    }
    s_instance->Finish();
    return true;
}

bool GiGameOver::IsBusy() {
    if (s_instance != 0) {
        return s_instance->m_busy;
    }
    return false;
}

void GiGameOver::SetChoice(bool yes) {
    if (s_instance != 0) {
        s_instance->m_yes = yes;
    }
}

void GiGameOver::Confirm() {
    if (s_instance != 0) {
        s_instance->m_confirmed = true;
        s_instance->m_busy = true;
    }
}

GiGameOver::GiGameOver(Task *parent) : Task(parent) {
    m_wait = 0.0f;
    m_yes = false;
    m_confirmed = false;
    m_busy = true;
    m_name = "GiGameOver";
    s_instance = this;

    m_project = new CProject;
    if (m_project != 0) {
        TCsdSystem::Instance()->LoadTexDictionary(m_project,
                                                  GetLocalizedTxdFileName(s_projectName));
        m_project->LoadFile(TCsdSystem::Instance()->GetProjectFileName(s_projectName, false));
        m_project->CreateScenes(0);

        RCPtr<CScene> scene = m_project->GetScene("GameOver");
        if (scene != NULL) {
            if (g_gameState.currentStage.isTwoPlayer) {
                scene->SetMotion("ContinueOpen");
                m_state = STATE_CONTINUE_OPEN;
            } else {
                scene->SetMotion("GameoverOpen");
                m_state = STATE_GAMEOVER_OPEN;
            }
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }

        scene = m_project->GetScene("Loop");
        if (scene != NULL) {
            scene->SetMotion("Loop");
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
        }
    }

    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_OnFade));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&GiGameOver::OnDraw, this, _1));
}

GiGameOver::~GiGameOver() {
    if (m_project != 0) {
        delete m_project;
    }
    s_instance = 0;
}

/* The corner colours of the "yes" and "no" nodes for each choice, and the tints that Update sets
 * in STATE_SELECT (names inferred). They are defined here, after the constructor: the original
 * .sdata holds them after the RTTI record of the binder that the constructor creates, and defined
 * at the top of the file they come before it. */
static u32 s_yesChosen = 0xFFFFFFFF;
static u32 s_noUnchosen = 0x660000FF;
static u32 s_yesUnchosen = 0x660000FF;
static u32 s_noChosen = 0xFFFFFFFF;
static u32 s_noTint = 0xFFFFFFFF;
static u32 s_yesTint = 0xFFFFFFFF;

void GiGameOver::Update(float dt) {
    if (m_project == 0) {
        Finish();
        return;
    }

    RCPtr<CScene> scene = m_project->GetScene("GameOver");
    switch (m_state) {
    case STATE_GAMEOVER_OPEN:
        if (scene->IsPaused()) {
            scene->SetMotion("ContinueOpen");
            scene->SetFrame(scene->GetMotionStart("ContinueOpen"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->Resume();
            m_state++;
        }
        break;
    case STATE_CONTINUE_OPEN:
        if (scene->IsPaused()) {
            scene->SetMotion("Select");
            scene->SetFrame(scene->GetMotionStart("Select"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
            scene->Resume();
            m_busy = false;
            m_state++;
        }
        break;
    case STATE_SELECT:
        if (m_confirmed) {
            scene->SetMotion("On");
            scene->SetFrame(scene->GetMotionStart("On"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->Resume();
            if (m_yes) {
                if (!g_gameState.currentStage.isTwoPlayer) {
                    AudioManager::Instance()->PlaySerif(0x2A, -1, -1);
                    if (g_gameState.languageSettings.language == LANGUAGE_JAPANESE) {
                        m_wait = 3.29f;
                    } else {
                        m_wait = 1.97f;
                    }
                } else {
                    m_wait = 0.0f;
                }
            }
            m_state++;
        }
        break;
    case STATE_CONFIRMED:
        m_wait -= dt;
        if (m_wait < 0.0f) {
            scene->SetMotion("ContinueOpen");
            scene->SetFrame(scene->GetMotionEnd("ContinueOpen"));
            scene->SetSpeed(-1.0f);
            scene->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->Resume();
            m_state++;
        }
        break;
    case STATE_CLOSE:
        if (scene->IsPaused()) {
            Finish();
        }
        break;
    }

    for (int corner = 0; corner < 4; corner++) {
        if (m_yes) {
            scene->GetNode("yes")->SetColor(corner, s_yesChosen);
            scene->GetNode("no")->SetColor(corner, s_noUnchosen);
        } else {
            scene->GetNode("yes")->SetColor(corner, s_yesUnchosen);
            scene->GetNode("no")->SetColor(corner, s_noChosen);
        }
    }

    if (m_state == STATE_SELECT) {
        if (m_yes) {
            scene->GetNode("yes")->ClearTint();
            scene->GetNode("no")->SetTint(s_noTint);
        } else {
            scene->GetNode("yes")->SetTint(s_yesTint);
            scene->GetNode("no")->ClearTint();
        }
    }

    m_project->Update();
}

void GiGameOver::OnDraw(RednerDrawArgs &args) {
    if (m_project != 0) {
        m_project->Draw();
    }
}
