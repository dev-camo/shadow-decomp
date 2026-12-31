/* StageAction::Result2PAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/Action/StageActionResult2PAction.h"
#include "Game/CSD/csdTexList.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/GameInfo/TGameInfomation.h"
#include "Game/Event/EventControl.h"
#include "Game/Event/TPjsEventActionManager.h"
#include "Game/Common/CharacterId.h"
#include "Game/System/AllocateMemory.h"
#include "Game/System/FileManager.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/System/Fade.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/System/TBlockManage.h"
#include "Game/System/TCsdSystem.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Player/PlayerManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::CTexList;
using Chao::CSD::RCPtr;
using SonicteamUSA::System::Fade::FadeManager;

namespace ScreenMode = SonicteamUSA::System::Camera::ScreenMode;

namespace StageAction {

Result2PAction::Result2PAction() {
    PlayerManager::Instance()->EndAwake();
    g_gameState.currentStage.SetStopped(true);
    m_savedCanSkipEvent = g_gameState.sequence.canSkipEvent;
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = true;
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteFront));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&Result2PAction::OnDraw, this, _1));
    m_project = 0;

    FileRequest req;
    req.path = GetLocalizedTxdFileName("csdFiles/2P_Result");
    req.data = 0;
    req.size = 0;
    req.userData = this;
    req.callback = &Result2PAction::OnTexListLoaded;
    FileManager::Instance()->LoadAsync(&req, READ_PRIORITY_NORMAL);
    m_texListData = 0;
    m_texListSize = 0;
    m_texListLoadFailed = false;

    req.path = TCsdSystem::Instance()->GetProjectFileName("csdFiles/2P_Result", false);
    req.data = 0;
    req.size = 0;
    req.userData = this;
    req.callback = &Result2PAction::OnProjectLoaded;
    FileManager::Instance()->LoadAsync(&req, READ_PRIORITY_NORMAL);
    m_projectData = 0;
    m_projectSize = 0;
    m_projectLoadFailed = false;

    boost::shared_ptr<CharInfo> p0 = PlayerManager::Instance()->GetPlayerByUser(0).lock();
    boost::shared_ptr<CharInfo> p1 = PlayerManager::Instance()->GetPlayerByUser(1).lock();
    if (p0 && p1) {
        bool dead0 = IsPlayerDead(p0);
        bool dead1 = IsPlayerDead(p1);
        if (!dead0 && !dead1) {
            s32 rings0 = StageStatus::Instance()->GetPlayer(0)->m_rings.Get();
            s32 rings1 = StageStatus::Instance()->GetPlayer(1)->m_rings.Get();
            if (rings0 == rings1) {
                g_gameState.roundWinner = -1;
                m_result = RESULT_DRAW;
            } else if (rings0 < rings1) {
                g_gameState.sequence.playedRoundCount++;
                g_gameState.sequence.secondPlayerWins++;
                g_gameState.roundWinner = 1;
                m_result = RESULT_ROUND_WIN;
            } else {
                g_gameState.sequence.playedRoundCount++;
                g_gameState.sequence.firstPlayerWins++;
                g_gameState.roundWinner = 0;
                m_result = RESULT_ROUND_WIN;
            }
            m_state = STATE_PLAY_TIME_UP;
        } else if (dead0 && dead1) {
            g_gameState.roundWinner = -1;
            m_result = RESULT_DRAW;
            m_state = STATE_PLAY_DRAW;
        } else if (dead0) {
            g_gameState.sequence.playedRoundCount++;
            g_gameState.sequence.secondPlayerWins++;
            g_gameState.roundWinner = 1;
            m_result = RESULT_ROUND_WIN;
            m_state = STATE_WAIT_DEATH_DELAY;
            m_timer = 1.0f;
        } else {
            g_gameState.sequence.playedRoundCount++;
            g_gameState.sequence.firstPlayerWins++;
            g_gameState.roundWinner = 0;
            m_result = RESULT_ROUND_WIN;
            m_state = STATE_WAIT_DEATH_DELAY;
            m_timer = 1.0f;
        }
    }
}

Result2PAction::~Result2PAction() {
    g_gameState.sequence.canSkipEvent = m_savedCanSkipEvent;
    PlayerManager::Instance()->ShowPlayers();
    if (m_project) {
        delete m_project;
    }
    if (m_texListData) {
        FreeMemory(m_texListData);
    }
    if (m_projectData) {
        FreeMemory(m_projectData);
    }
}

void Result2PAction::Update() {
    RCPtr<CScene> scene;
    if (m_project) {
        m_project->Update();
    } else if (m_texListData && m_projectData) {
        m_project = new CProject();
        RCPtr<CTexList> texList(Chao::CSD::CreateTexList(0x2E525754));
        texList->LoadInDirectory(m_texListData, m_texListSize, 0);
        m_project->SetTexList(texList);
        m_project->Load(m_projectData, m_projectSize, 0);
        m_project->CreateScenes(0);
        scene = m_project->GetScene("Result");
        scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene->SetSpeed(0.0f);
        scene = m_project->GetScene("TimeUp");
        scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene->SetSpeed(0.0f);
    }

    m_timer -= g_gameState.frameTime.play.time;

    switch (m_state) {
    case STATE_PLAY_TIME_UP:
        if (m_project) {
            scene = m_project->GetScene("TimeUp");
            scene->SetMotion("Default");
            scene->SetSpeed(1.0f);
            m_state = STATE_WAIT_TIME_UP;
        }
        break;
    case STATE_WAIT_TIME_UP:
        if (m_project->GetScene("TimeUp")->IsPaused()) {
            if (m_result == RESULT_DRAW) {
                m_state = STATE_PLAY_DRAW;
            } else {
                AudioManager::Instance()->StopBGM();
                g_gameState.sequence.canSkipEvent = false;
                s32 winsNeeded = g_gameState.sequence.roundCount / 2 + 1;
                if (g_gameState.sequence.firstPlayerWins == winsNeeded ||
                    g_gameState.sequence.secondPlayerWins == winsNeeded) {
                    static const RwRGBA kWhite = {0xFF, 0xFF, 0xFF, 0xFF};
                    SetFadeColor(&kWhite);
                    m_result = RESULT_MATCH_WIN;
                } else {
                    static const RwRGBA kBlack = {0, 0, 0, 0};
                    SetFadeColor(&kBlack);
                }
                FadeOut(FALSE, TRUE, 1.0f);
                m_state = STATE_START_EVENT;
            }
        }
        break;
    case STATE_PLAY_DRAW:
        if (m_project) {
            scene = m_project->GetScene("Result");
            scene->SetMotion("Draw");
            scene->SetSpeed(1.0f);
            m_state = STATE_WAIT_DRAW;
        }
        break;
    case STATE_WAIT_DRAW:
        if (m_project->GetScene("Result")->IsPaused()) {
            static const RwRGBA kBlack = {0, 0, 0, 0};
            SetFadeColor(&kBlack);
            FadeOut(FALSE, TRUE, 1.0f);
            m_state = STATE_FINISH;
        }
        break;
    case STATE_WAIT_DEATH_DELAY:
        if (m_timer < 0.0f) {
            AudioManager::Instance()->StopBGM();
            g_gameState.sequence.canSkipEvent = false;
            s32 winsNeeded = g_gameState.sequence.roundCount / 2 + 1;
            if (g_gameState.sequence.firstPlayerWins == winsNeeded ||
                g_gameState.sequence.secondPlayerWins == winsNeeded) {
                static const RwRGBA kWhite = {0xFF, 0xFF, 0xFF, 0xFF};
                SetFadeColor(&kWhite);
                m_result = RESULT_MATCH_WIN;
            } else {
                static const RwRGBA kBlack = {0, 0, 0, 0};
                SetFadeColor(&kBlack);
            }
            FadeOut(FALSE, TRUE, 1.0f);
            m_state = STATE_START_EVENT;
        }
        break;
    case STATE_START_EVENT:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            int eventId;
            switch (g_gameState.sequence.characters[g_gameState.roundWinner]) {
            case CHARACTER_SHADOW:
                eventId = 951;
                break;
            case CHARACTER_2P_YELLOW:
                eventId = 979;
                break;
            case CHARACTER_2P_GUN_PINK:
                eventId = 977;
                break;
            case CHARACTER_2P_GUN_BLUE:
                eventId = 971;
                break;
            case CHARACTER_2P_CANNON_ORANGE:
                eventId = 975;
                break;
            case CHARACTER_2P_CANNON_GREEN:
                eventId = 973;
                break;
            default:
                eventId = 950;
                break;
            }
            EventControl::Instance()->StartEvent(eventId);
            g_gameState.displayFlags.isShown[0] = 0;
            PlayerManager::Instance()->HidePlayers();
            m_state = STATE_WAIT_EVENT_START;
        }
        break;
    case STATE_WAIT_EVENT_START: {
        TPjsEventActionManager *ev = EventControl::Instance()->GetManager();
        if (ev) {
            if (ev->m_state != TPjsEventActionManager::STATE_PLAY) {
                break;
            }
            ev->SetScenePaused(true);
            m_waitFrames = 0;
            m_state = STATE_WAIT_BLOCK_LOAD;
        } else {
            m_waitFrames = 0;
            m_state = STATE_WAIT_BLOCK_LOAD;
        }
        break;
    }
    case STATE_WAIT_BLOCK_LOAD:
        m_waitFrames++;
        if (m_waitFrames > 2) {
            TBlockManage *blockManager = TBlockManage::s_instances[0];
            if ((blockManager->m_loading | (blockManager->m_waitFrames != 0)) == 0) {
                TPjsEventActionManager *ev = EventControl::Instance()->GetManager();
                if (ev) {
                    ev->SetScenePaused(false);
                }
                FadeIn(TRUE, 0.0f);
                g_gameState.splitScreen.screenMode = ScreenMode::Single;
                m_state = STATE_SHOW_RESULT;
                m_timer = 3.8f;
            }
        }
        break;
    case STATE_SHOW_RESULT:
        if (GetFadeState() == FadeManager::STATE_CLEAR && m_project) {
            if (m_result == RESULT_MATCH_WIN) {
                scene = m_project->GetScene("Result");
                scene->SetMotion("Winner");
                scene->SetSpeed(1.0f);
                m_state = STATE_WAIT_MATCH_RESULT;
                if (g_gameState.sequence.roundCount == 1) {
                    AudioManager::Instance()->PlaySerif(0x28, -1, -1);
                } else if (g_gameState.sequence.roundCount ==
                           g_gameState.sequence.playedRoundCount) {
                    AudioManager::Instance()->PlaySerif(0x28, -1, -1);
                } else {
                    AudioManager::Instance()->PlaySerif(0x24, -1, -1);
                }
            } else {
                m_state = STATE_WAIT_ROUND_RESULT;
                if (g_gameState.sequence.playedRoundCount == 1) {
                    AudioManager::Instance()->PlaySerif(0x22, -1, -1);
                } else {
                    AudioManager::Instance()->PlaySerif(0x26, -1, -1);
                }
            }
        }
        break;
    case STATE_WAIT_ROUND_RESULT:
        if (m_timer < 0.0f) {
            static const RwRGBA kBlack = {0, 0, 0, 0};
            SetFadeColor(&kBlack);
            FadeOut(FALSE, TRUE, 1.0f);
            m_state = STATE_FINISH;
        }
        break;
    case STATE_WAIT_MATCH_RESULT:
        if (m_timer < 0.0f) {
            static const RwRGBA kBlack = {0, 0, 0, 0};
            SetFadeColor(&kBlack);
            FadeOut(FALSE, TRUE, 1.0f);
            m_state = STATE_FINISH;
        }
        break;
    case STATE_FINISH:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            if (m_result == RESULT_DRAW) {
                StageActionManager::Instance()->ChangeEntry(StageAction::Restart, true);
            } else {
                g_gameState.sequence.canSkipEvent = true;
                EventControl::Instance()->RequestSkip();
                if (m_result == RESULT_MATCH_WIN) {
                    StageActionManager::Instance()->ChangeEntry(StageAction::TryAgain, true);
                } else {
                    StageActionManager *mgr = StageActionManager::Instance();
                    mgr->m_endMode = StageBase::EndMode::Normal;
                    StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
                }
            }
        }
        break;
    }
}

void Result2PAction::OnDraw(RednerDrawArgs &args) {
    if (m_project) {
        m_project->Draw();
    }
}

void Result2PAction::OnTexListLoaded(FileRequest *request) {
    void *data = request->data;
    Result2PAction *self = static_cast<Result2PAction *>(request->userData);
    u32 size = request->size;
    self->m_texListData = data;
    self->m_texListSize = size;
    if (!data) {
        self->m_texListLoadFailed = true;
    }
}

void Result2PAction::OnProjectLoaded(FileRequest *request) {
    void *data = request->data;
    Result2PAction *self = static_cast<Result2PAction *>(request->userData);
    u32 size = request->size;
    self->m_projectData = data;
    self->m_projectSize = size;
    if (!data) {
        self->m_projectLoadFailed = true;
    }
}

} // namespace StageAction
