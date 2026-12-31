/* StageAction::ShowAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/Action/StageActionShowAction.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/GameInfo/TGameInfomation.h"
#include "Game/Event/EventControl.h"
#include "Game/Event/TPjsEventActionManager.h"
#include "Game/Common/CharacterId.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/System/Fade.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/System/TCsdSystem.h"
#include "Game/Sound/AudioManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;
using SonicteamUSA::System::Fade::FadeManager;

namespace ScreenMode = SonicteamUSA::System::Camera::ScreenMode;

namespace StageAction {

ShowAction::ShowAction() : m_state(STATE_START_P1) {
    g_gameState.currentStage.SetStopped(true);
    AudioManager::Instance()->SetPause(AudioManager::PAUSE_GAME);
    g_gameState.splitScreen.screenMode = ScreenMode::Single;
    g_gameState.sequence.canSkipEvent = false;
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteFront));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&ShowAction::OnDraw, this, _1));
    m_project = new CProject();
    if (m_project) {
        TCsdSystem::Instance()->LoadTexDictionary(m_project,
                                                  GetLocalizedTxdFileName("CsdFiles/2P_Start"));
        m_project->LoadFile(TCsdSystem::Instance()->GetProjectFileName("CsdFiles/2P_Start", false));
        m_project->CreateScenes(0);
    }
    g_gameState.displayFlags.isShown[0] = 0;
    AudioManager::Instance()->StopBGM();
}

ShowAction::~ShowAction() {
    AudioManager::Instance()->ReleasePause();
    g_gameState.sequence.canSkipEvent = true;
    if (m_project) {
        delete m_project;
    }
    g_gameState.displayFlags.isShown[0] = 1;
    AudioManager::Instance()->PlayBGM("sng_stg0800.adx");
}

/* The event that introduces a player's character before the battle. Matching workaround: an
 * inferred function (name inferred). Update runs its switch twice. The GameCube releases get the
 * event control after it (USA (GUPE8P) 0x80348A3C and 0x80348C08), the PS2 release (SLUS-21261)
 * before it (0x65A1A8 and 0x65A28C). With the switch written out in Update, one source does not
 * give both. Revisit when a release with a copy turns up. */
static int GetIntroEventId(int character) {
    switch (character) {
    case CHARACTER_SHADOW:
        return 950;
    case CHARACTER_2P_YELLOW:
        return 978;
    case CHARACTER_2P_GUN_PINK:
        return 976;
    case CHARACTER_2P_GUN_BLUE:
        return 970;
    case CHARACTER_2P_CANNON_ORANGE:
        return 974;
    case CHARACTER_2P_CANNON_GREEN:
        return 972;
    }
    return 950;
}

void ShowAction::Update() {
    RCPtr<CScene> scene;
    switch (m_state) {
    case STATE_START_P1:
        EventControl::Instance()->StartEvent(GetIntroEventId(g_gameState.sequence.characters[0]));
        EventControl::Instance()->GetManager()->SetPlayer(0);
        m_state = STATE_WAIT_P1;
        m_sceneStarted = false;
        PlayIntroVoice(0);
        break;
    case STATE_WAIT_P1:
        if (!m_sceneStarted) {
            if (EventControl::Instance()->HasManager() &&
                GetFadeState() != FadeManager::STATE_CLEAR) {
                break;
            }
            scene = m_project->GetScene("Start");
            if (scene) {
                scene->SetMotion("1P");
                scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
                scene->SetFrame(scene->GetMotionStart("1P"));
                scene->Resume();
            }
            m_sceneStarted = true;
        } else if (EventControl::Instance()->HasManager() == false) {
            EventControl::Instance()->StartEvent(
                GetIntroEventId(g_gameState.sequence.characters[1]));
            EventControl::Instance()->GetManager()->SetPlayer(1);
            m_state = STATE_WAIT_P2;
            m_sceneStarted = false;
            PlayIntroVoice(1);
        }
        break;
    case STATE_WAIT_P2:
        if (!m_sceneStarted) {
            if (EventControl::Instance()->HasManager() &&
                GetFadeState() != FadeManager::STATE_CLEAR) {
                break;
            }
            scene = m_project->GetScene("Start");
            if (scene) {
                scene->SetMotion("2P");
                scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
                scene->SetFrame(scene->GetMotionStart("2P"));
                scene->Resume();
            }
            m_sceneStarted = true;
        } else if (EventControl::Instance()->HasManager() == false) {
            FadeIn(TRUE, 0.0f);
            g_gameState.frameTime.play.scale = 1.0f;
            g_gameState.splitScreen.screenMode = ScreenMode::LeftRight;
            g_gameState.splitScreen.cameraUnitIndices[0] = 0;
            g_gameState.splitScreen.cameraUnitIndices[1] = 1;
            m_state = STATE_PLAY_START;
            m_sceneStarted = false;
            AudioManager::Instance()->ReleasePause();
        }
        break;
    case STATE_PLAY_START:
        scene = m_project->GetScene("Start");
        if (!m_sceneStarted) {
            if (GetFadeState() != FadeManager::STATE_CLEAR) {
                break;
            }
            scene = m_project->GetScene("Start");
            if (scene) {
                scene->SetMotion("Start");
                scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
                scene->SetFrame(scene->GetMotionStart("Start"));
                scene->Resume();
            }
            m_sceneStarted = true;
        } else if (scene->IsPaused()) {
            m_state = STATE_DONE;
        }
        break;
    case STATE_DONE:
        StageActionManager::Instance()->ChangeEntry(StageAction::Play, true);
        break;
    }
    if (m_project && m_sceneStarted) {
        m_project->Update();
    }
}

void ShowAction::OnDraw(RednerDrawArgs &args) {
    if (!m_project || !m_sceneStarted) {
        return;
    }
    m_project->Draw();
}

void ShowAction::PlayIntroVoice(int player) {
    if (g_gameState.sequence.playedRoundCount == 0) {
        switch (player) {
        case 0:
            AudioManager::Instance()->PlaySerif(0x1B, -1, -1);
            break;
        case 1:
            AudioManager::Instance()->PlaySerif(0x1D, -1, -1);
            break;
        }
    } else if (g_gameState.roundWinner == player) {
        AudioManager::Instance()->PlaySerif(0x1E, -1, -1);
    } else {
        AudioManager::Instance()->PlaySerif(0x20, -1, -1);
    }
}

} // namespace StageAction
