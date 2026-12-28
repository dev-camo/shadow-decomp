/* StageAction::Result2PAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageActionResult2PAction.h"
#include "Game/CSD/CTexList.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/PlayerUtility.h"
#include "Game/TGameInfomation.h"
#include "Game/EventControl.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkCharacterId.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/Render.h"
#include "Game/Fade.h"
#include "Game/StageActionManager.h"
#include "Game/StageStatus.h"
#include "Game/TBlockManage.h"
#include "Game/TCsdSystem.h"
#include "Game/AudioManager.h"
#include "Game/PlayerManager.h"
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
    req.path = fn_800C02CC("csdFiles/2P_Result");
    req.data = 0;
    req.size = 0;
    req.userData = this;
    req.callback = &Result2PAction::OnTexListLoaded;
    FileManager::Instance()->LoadAsync(&req, READ_PRIORITY_NORMAL);
    m_texListData = 0;
    m_texListSize = 0;
    m_texListLoadFailed = false;

    req.path = TCsdSystem::Instance()->fn_800423B8("csdFiles/2P_Result", 0);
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
    if (p0.get() != 0 && p1.get() != 0) {
        bool dead0 = IsPlayerDead(p0);
        bool dead1 = IsPlayerDead(p1);
        if (!dead0 && !dead1) {
            s32 rings0 = StageStatus::Instance()->GetPlayer(0)->m_rings.Get();
            s32 rings1 = StageStatus::Instance()->GetPlayer(1)->m_rings.Get();
            if (rings0 == rings1) {
                g_gameState.roundWinner = -1;
                m_result = 0;
            } else if (rings0 < rings1) {
                g_gameState.sequence.playedRoundCount++;
                g_gameState.sequence.secondPlayerWins++;
                g_gameState.roundWinner = 1;
                m_result = 1;
            } else {
                g_gameState.sequence.playedRoundCount++;
                g_gameState.sequence.firstPlayerWins++;
                g_gameState.roundWinner = 0;
                m_result = 1;
            }
            m_state = 0;
        } else if (dead0 && dead1) {
            g_gameState.roundWinner = -1;
            m_result = 0;
            m_state = 2;
        } else if (dead0) {
            g_gameState.sequence.playedRoundCount++;
            g_gameState.sequence.secondPlayerWins++;
            g_gameState.roundWinner = 1;
            m_result = 1;
            m_state = 4;
            m_timer = 1.0f;
        } else {
            g_gameState.sequence.playedRoundCount++;
            g_gameState.sequence.firstPlayerWins++;
            g_gameState.roundWinner = 0;
            m_result = 1;
            m_state = 4;
            m_timer = 1.0f;
        }
    }
}

Result2PAction::~Result2PAction() {
    g_gameState.sequence.canSkipEvent = m_savedCanSkipEvent;
    PlayerManager::Instance()->ShowPlayers();
    if (m_project != 0) {
        delete m_project;
    }
    if (m_texListData != 0) {
        FreeMemory(m_texListData);
    }
    if (m_projectData != 0) {
        FreeMemory(m_projectData);
    }
}

void Result2PAction::Update() {
    RCPtr<CScene> scene;
    if (m_project != 0) {
        m_project->Update();
    } else if (m_texListData != 0 && m_projectData != 0) {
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
    case 0:
        if (m_project != 0) {
            scene = m_project->GetScene("TimeUp");
            scene->SetMotion("Default");
            scene->SetSpeed(1.0f);
            m_state = 1;
        }
        break;
    case 1:
        if (m_project->GetScene("TimeUp")->IsPaused()) {
            if (m_result == 0) {
                m_state = 2;
            } else {
                AudioManager::Instance()->StopBGM();
                g_gameState.sequence.canSkipEvent = false;
                s32 winsNeeded = g_gameState.sequence.roundCount / 2 + 1;
                if (g_gameState.sequence.firstPlayerWins == winsNeeded ||
                    g_gameState.sequence.secondPlayerWins == winsNeeded) {
                    static const RwRGBA kWhite = {0xFF, 0xFF, 0xFF, 0xFF};
                    SetFadeColor(&kWhite);
                    m_result = 2;
                } else {
                    static const RwRGBA kBlack = {0, 0, 0, 0};
                    SetFadeColor(&kBlack);
                }
                FadeOut(FALSE, TRUE, 1.0f);
                m_state = 5;
            }
        }
        break;
    case 2:
        if (m_project != 0) {
            scene = m_project->GetScene("Result");
            scene->SetMotion("Draw");
            scene->SetSpeed(1.0f);
            m_state = 3;
        }
        break;
    case 3:
        if (m_project->GetScene("Result")->IsPaused()) {
            static const RwRGBA kBlack = {0, 0, 0, 0};
            SetFadeColor(&kBlack);
            FadeOut(FALSE, TRUE, 1.0f);
            m_state = 11;
        }
        break;
    case 4:
        if (m_timer < 0.0f) {
            AudioManager::Instance()->StopBGM();
            g_gameState.sequence.canSkipEvent = false;
            s32 winsNeeded = g_gameState.sequence.roundCount / 2 + 1;
            if (g_gameState.sequence.firstPlayerWins == winsNeeded ||
                g_gameState.sequence.secondPlayerWins == winsNeeded) {
                static const RwRGBA kWhite = {0xFF, 0xFF, 0xFF, 0xFF};
                SetFadeColor(&kWhite);
                m_result = 2;
            } else {
                static const RwRGBA kBlack = {0, 0, 0, 0};
                SetFadeColor(&kBlack);
            }
            FadeOut(FALSE, TRUE, 1.0f);
            m_state = 5;
        }
        break;
    case 5:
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
            m_state = 6;
        }
        break;
    case 6: {
        TPjsEventActionManager *ev = EventControl::Instance()->GetManager();
        if (ev != 0) {
            if (ev->m_state != TPjsEventActionManager::STATE_PLAY) {
                break;
            }
            ev->SetScenePaused(true);
            m_waitFrames = 0;
            m_state = 7;
        } else {
            m_waitFrames = 0;
            m_state = 7;
        }
        break;
    }
    case 7:
        m_waitFrames++;
        if (m_waitFrames > 2) {
            TBlockManage *blockManager = TBlockManage::s_instances[0];
            if ((blockManager->m_loading | (blockManager->m_waitFrames != 0)) == 0) {
                TPjsEventActionManager *ev = EventControl::Instance()->GetManager();
                if (ev != 0) {
                    ev->SetScenePaused(false);
                }
                FadeIn(TRUE, 0.0f);
                g_gameState.splitScreen.screenMode = ScreenMode::Single;
                m_state = 8;
                m_timer = 3.8f;
            }
        }
        break;
    case 8:
        if (GetFadeState() == FadeManager::STATE_CLEAR && m_project != 0) {
            if (m_result == 2) {
                scene = m_project->GetScene("Result");
                scene->SetMotion("Winner");
                scene->SetSpeed(1.0f);
                m_state = 10;
                if (g_gameState.sequence.roundCount == 1) {
                    AudioManager::Instance()->PlaySerif(0x28, -1, -1);
                } else if (g_gameState.sequence.roundCount ==
                           g_gameState.sequence.playedRoundCount) {
                    AudioManager::Instance()->PlaySerif(0x28, -1, -1);
                } else {
                    AudioManager::Instance()->PlaySerif(0x24, -1, -1);
                }
            } else {
                m_state = 9;
                if (g_gameState.sequence.playedRoundCount == 1) {
                    AudioManager::Instance()->PlaySerif(0x22, -1, -1);
                } else {
                    AudioManager::Instance()->PlaySerif(0x26, -1, -1);
                }
            }
        }
        break;
    case 9:
        if (m_timer < 0.0f) {
            static const RwRGBA kBlack = {0, 0, 0, 0};
            SetFadeColor(&kBlack);
            FadeOut(FALSE, TRUE, 1.0f);
            m_state = 11;
        }
        break;
    case 10:
        if (m_timer < 0.0f) {
            static const RwRGBA kBlack = {0, 0, 0, 0};
            SetFadeColor(&kBlack);
            FadeOut(FALSE, TRUE, 1.0f);
            m_state = 11;
        }
        break;
    case 11:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            if (m_result == 0) {
                StageActionManager::Instance()->ChangeEntry(StageAction::Restart, true);
            } else {
                g_gameState.sequence.canSkipEvent = true;
                EventControl::Instance()->RequestSkip();
                if (m_result == 2) {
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
    if (m_project != 0) {
        m_project->Draw();
    }
}

void Result2PAction::OnTexListLoaded(FileRequest *request) {
    void *data = request->data;
    Result2PAction *self = static_cast<Result2PAction *>(request->userData);
    u32 size = request->size;
    self->m_texListData = data;
    self->m_texListSize = size;
    if (data == 0) {
        self->m_texListLoadFailed = true;
    }
}

void Result2PAction::OnProjectLoaded(FileRequest *request) {
    void *data = request->data;
    Result2PAction *self = static_cast<Result2PAction *>(request->userData);
    u32 size = request->size;
    self->m_projectData = data;
    self->m_projectSize = size;
    if (data == 0) {
        self->m_projectLoadFailed = true;
    }
}

} // namespace StageAction
