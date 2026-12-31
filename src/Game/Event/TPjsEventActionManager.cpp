/* TPjsEventActionManager (class name from RTTI), the task that runs an event (USA (GUPE8P)
 * 0x80172F48-0x80173C70). File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). Method names are inferred from the
 * implementations and callers.
 *
 * Matching workaround: EffectLauncher.h and FrameRotationAxes.h come first, for data that no code
 * here reads: .rodata starts with the zero templates of ToRwV3d.h and of EffectLauncher.h, which
 * includes it (0x28 bytes at USA 0x804C3C90), and the axes. The type names of TNumEdit.h, which
 * come with SetManager.h, follow them. Revisit when the source of this data is known. */
#include "Game/Effect/EffectLauncher.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Event/TPjsEventActionManager.h"
#include "Game/Event/EventControl.h"
#include "Game/Event/TPjsEventActionScene.h"
/* Matching workaround: nothing in this file uses the next header. The first copy of its class's
 * instance pointer (UnkObject_801DDE9C, USA (GUPE8P) 0x805EF2C0) stands behind the .sbss of
 * TPjsEventActionData.cpp and in front of the pointer that EventControl.cpp has
 * (0x805EF2C8). This file and PjsEventScript.cpp are linked between those two, so one of them
 * includes the class (see Singleton.h). That it is this one is inferred. Revisit if something
 * shows which file it is. */
#include "Game/Common/DeltaMorphAnimManagerTask.h"
#include "Game/System/Singleton.h"
#include "Game/System/Fade.h"
#include "Game/Event/EventPackList.h"
#include "Game/System/FileManager.h"
#include "Game/GameState/GameState.h"
#include "Game/Event/PjsEventScript.h"
#include "Game/Event/PjsEventActionEffect.h"
#include "Game/Event/TPjsEventActionFade.h"
#include "Game/System/InitManager.h"
#include "Game/Set/SetManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/Camera/CameraRender.h"
#include "Game/System/TBlockManage.h"
#include "Game/Sound/IsndADX.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "CRI/adx_t.h"
#include <cstdio>

using Sonicteam::System::Peripheral::PadState;
using SonicteamUSA::System::Fade::FadeManager;

const char *TPjsEventActionManager::s_name = "TPjsEventActionManager";

TPjsEventActionManager::TPjsEventActionManager(Task *parent, int eventId) : Task(parent) {
    m_isSkipRequested = false;
    m_nearEndCount = 0;
    m_isNearEnd = false;
    m_name = s_name;
    SetManager::Instance()->Suspend();
    Reset();
    s_eventId = eventId;
    ScanScenes();
    PjsEventScriptSingleton::Instance()->Load();
    PjsEventActionEffectSingleton::Instance()->Initialize();
    TPjsEventActionFade::Allow();
    m_savedFrameInterval = g_gameState.frameTime.frameInterval;
    s_isHalfRate = true;
    g_gameState.frameTime.frameInterval = 2;
    g_gameState.frameTime.SetMaxFrameCount(60);
    InitManagerSingleton::Instance()->Register(this, 1, "EventManager");
    s_holdsLastFrame = s_eventId < 950;
    PlayerManager::Instance()->EndAwake();
    if (eventId == 8203) {
        g_gameState.sequence.keepBgm = false;
    }
    AudioManager::Instance()->SetBGMVolume(-20);
    g_yieldOnFrameUpdate = true;
    switch (eventId) {
    case 7001:
    case 7011:
    case 7201:
    case 7211:
    case 7811:
        SetLargeBoundingSpheres(true);
        break;
    }
}

TPjsEventActionManager::~TPjsEventActionManager() {
    PjsEventScriptSingleton::Instance()->Release();
    PjsEventActionEffectSingleton::Instance()->Finalize();
    EventControl::Instance()->m_manager = 0;
    ReleasePacks();
    if (!m_isNearEnd || !g_gameState.sequence.keepBgm) {
        AudioManager::Instance()->StopBGM();
        AudioManager::Instance()->StopSubBGM();
    }
    SetManager::Instance()->Resume();
    if (s_isHalfRate) {
        s_isHalfRate = false;
        g_gameState.frameTime.frameInterval = m_savedFrameInterval;
    }
    g_gameState.frameTime.SetMaxFrameCount(3);
    s_cut = -1;
    InitManagerSingleton::Instance()->Unregister(this);
    AudioManager::Instance()->ResetBGMVolume();
    g_yieldOnFrameUpdate = false;
    SetLargeBoundingSpheres(false);
    if (TBlockManage::s_instances[0]) {
        TBlockManage::s_instances[0]->m_waitFrames = 2;
    }
}

void TPjsEventActionManager::ScanScenes() {
    m_slot = 0;
    m_state = STATE_INIT;
    m_sceneEndFrame = 0.0f;
    EventPackListSingleton::Instance()->Initialize();
    m_sceneCount = 0;
    m_nextSceneIndex = 0;
    for (int i = 0; i < SCENE_MAX; i++) {
        char path[0x40];
        sprintf(path, "event\\event%04d_scene%c.one", s_eventId, (char)('A' + i));
        FileManager *files = FileManager::Instance();
        if (files->m_exists(path)) {
            m_sceneIds[m_sceneCount] = i;
            m_sceneCount++;
        }
    }
    if (m_sceneCount <= 0) {
        m_state = STATE_FINISH;
    }
}

void TPjsEventActionManager::ReleasePacks() {
    EventPackListSingleton::Instance()->ReleaseAll();
}

void TPjsEventActionManager::RequestSkip() {
    if (g_gameState.sequence.canSkipEvent) {
        m_isSkipRequested = true;
    }
}

/* The file name of the event's song, built by Update (name inferred). */
static char s_songFileName[0x20];

void TPjsEventActionManager::Update(float) {
    if (GetFadeState() == FadeManager::STATE_CLEAR &&
        GamePeripheralSingleton::Instance()->IsPressed(4, PadState::BUTTON_START) &&
        !EventControl::Instance()->m_isFirstTime && g_gameState.sequence.canSkipEvent) {
        m_isSkipRequested = true;
    }
    if (m_isSkipRequested && m_state == STATE_PLAY) {
        if (IsStageEvent(s_eventId)) {
            Finish();
            return;
        }
        TPjsEventActionFade::Stop();
        FadeOut(FALSE, TRUE, 1.0f);
        if (!s_scenes[(m_slot + 1) % 2] || s_scenes[GetNextSlot()]->m_loadState ==
                                               TPjsEventActionScene::LOAD_STATE_LOAD_SCENE_FINISH) {
            if (GetFadeState() == FadeManager::STATE_COVERED) {
                Finish();
                return;
            }
        }
    }

    /* What is left of a debug list: for each of the event's scene files the Xbox release prints a
     * line here, which says whether the scene plays, has loaded or loads. For the next scene the
     * line needs the load state, and of that only the call for its slot is left. */
    for (int i = 0; i < m_sceneCount; i++) {
        if (!s_scenes[m_slot] || m_sceneIds[i] != s_scenes[m_slot]->m_sceneId) {
            if (s_scenes[(m_slot + 1) % 2] &&
                m_sceneIds[i] == s_scenes[(m_slot + 1) % 2]->m_sceneId) {
                GetNextSlot();
            }
        }
    }

    switch (m_state) {
    case STATE_INIT:
        if (CreateScene(m_sceneIds[m_nextSceneIndex++], 0)) {
            m_state = STATE_INIT_WAIT;
            m_waitCount = 2;
            m_songWaitCount = 0;
        } else {
            m_state = STATE_FINISH;
        }
        break;
    case STATE_INIT_WAIT: {
        TPjsEventActionScene *scene = s_scenes[m_slot];
        if (scene->m_loadState == TPjsEventActionScene::LOAD_STATE_LOAD_SCENE_FINISH) {
            scene->m_isPaused = false;
            m_waitCount--;
            if (m_waitCount == 0) {
                m_state = STATE_START_SONG;
                s_totalFrame = 0.0f;
                m_waitCount = 2;
            }
        } else if (scene->m_loadState == TPjsEventActionScene::LOAD_STATE_ERROR) {
            scene->Finish();
            s_scenes[m_slot] = 0;
            m_state = STATE_FINISH;
        }
        break;
    }
    case STATE_START_SONG: {
        TBlockManage *blockManager = TBlockManage::s_instances[0];
        s_scenes[m_slot]->m_isPaused = true;
        if (m_waitCount == 0) {
            if (!(blockManager->m_loading | (blockManager->m_waitFrames != 0))) {
                m_sceneEndFrame += s_scenes[m_slot]->m_endFrame;
                s_sceneId = s_scenes[m_slot]->m_sceneId;
                m_state = STATE_WAIT_FOR_SONG;
                if (IsBattleEvent()) {
                    if (m_player == 0) {
                        AudioManager::Instance()->PlayBGM("sng_Battle1.adx");
                    } else {
                        AudioManager::Instance()->PlayBGM("sng_Battle2.adx");
                    }
                } else {
                    if (g_gameState.languageSettings.voiceLanguage == LANGUAGE_JAPANESE) {
                        sprintf(s_songFileName, "sng_EV%04d_J.adx", s_eventId);
                    } else {
                        sprintf(s_songFileName, "sng_EV%04d_E.adx", s_eventId);
                    }
                    if (s_eventId == 8203) {
                        AudioManager::Instance()->PlaySubBGM(s_songFileName);
                    } else {
                        AudioManager::Instance()->PlayBGM(s_songFileName);
                    }
                }
            }
        } else {
            m_waitCount--;
        }
        break;
    }
    case STATE_WAIT_FOR_SONG: {
        int status = IsndADX::BGM_GetStatus();
        if ((status == ADXT_STAT_DECINFO || status == ADXT_STAT_PREP) && ++m_songWaitCount <= 100) {
            break;
        }
        m_state = STATE_CREATE_NEXT_SCENE;
        FadeIn(TRUE, 0.0f);
        s_scenes[m_slot]->SetVisible(true);
        s_scenes[m_slot]->m_isPaused = false;
        break;
    }
    case STATE_CREATE_NEXT_SCENE:
        if (m_nextSceneIndex < m_sceneCount) {
            CreateScene(m_sceneIds[m_nextSceneIndex++], -1);
        }
        m_state = STATE_PLAY;
        break;
    case STATE_PLAY:
        if (!s_scenes[m_slot]) {
            m_state = STATE_FINISH;
            break;
        }
        if (s_scenes[m_slot]->IsFinished()) {
            TPjsEventActionScene *next = s_scenes[(m_slot + 1) % 2];
            if (next && next->m_loadState != TPjsEventActionScene::LOAD_STATE_LOAD_SCENE_FINISH) {
                break;
            }
            PjsEventActionEffectSingleton::Instance()->StopEffects();
            s_scenes[m_slot]->Finish();
            s_scenes[m_slot] = 0;
            m_nearEndCount = 0;
            m_slot = (m_slot + 1) % 2;
            if (s_scenes[m_slot]) {
                s_scenes[m_slot]->m_startFrame = m_sceneEndFrame;
                s_sceneId = s_scenes[m_slot]->m_sceneId;
                s_scenes[m_slot]->SetVisible(true);
                s_scenes[m_slot]->m_isPaused = false;
                m_sceneEndFrame = s_scenes[m_slot]->m_endFrame;
                if (s_scenes[m_slot]->m_loadState ==
                    TPjsEventActionScene::LOAD_STATE_LOAD_SCENE_FINISH) {
                    m_state = STATE_CREATE_NEXT_SCENE;
                } else {
                    m_state = STATE_WAIT_FOR_NEXT_SCENE;
                }
            } else {
                m_state = STATE_FINISH;
            }
        }
        if (!s_scenes[(m_slot + 1) % 2]) {
            TPjsEventActionScene *scene = s_scenes[m_slot];
            if (scene && scene->m_endFrame - scene->m_subFrame - scene->m_startFrame < 50.0f) {
                m_nearEndCount++;
                if (m_nearEndCount > 2) {
                    m_isNearEnd = true;
                    if (g_gameState.sequence.canSkipEvent) {
                        m_isSkipRequested = true;
                    }
                    switch (s_eventId) {
                    case 4301:
                    case 4311:
                    case 5001:
                    case 5301:
                    case 5401:
                    case 5402:
                    case 6101:
                    case 6103:
                    case 6104:
                    case 6201:
                    case 6401:
                    case 7011:
                    case 7911:
                    case 8006:
                    case 8101:
                    case 8103:
                    case 8104:
                    case 8106:
                    case 8202:
                        g_gameState.sequence.keepBgm = true;
                        break;
                    }
                }
            }
        }
        break;
    case STATE_WAIT_FOR_NEXT_SCENE:
        if (s_scenes[m_slot]->m_loadState == TPjsEventActionScene::LOAD_STATE_LOAD_SCENE_FINISH) {
            m_isSkipRequested = true;
            m_state = STATE_CREATE_NEXT_SCENE;
            FadeOut(FALSE, TRUE, 1.0f);
        }
        break;
    case STATE_FINISH:
        Finish();
        break;
    }
}

bool TPjsEventActionManager::CreateScene(int sceneId, int slot) {
    if (slot < 0) {
        slot = (m_slot + 1) % 2;
    }
    if (!s_scenes[slot]) {
        s_scenes[slot] = new TPjsEventActionScene(EventControl::Instance()->m_manager, sceneId);
        return true;
    }
    return false;
}

int TPjsEventActionManager::GetNextSlot() {
    return (GetSlot() + 1) % 2;
}

bool TPjsEventActionManager::IsBattleEvent() {
    switch (s_eventId) {
    case 950:
    case 951:
    case 970:
    case 972:
    case 974:
    case 976:
    case 978:
        return true;
    default:
        return false;
    }
}

void TPjsEventActionManager::SetScenePaused(bool paused) {
    TPjsEventActionScene *scene = s_scenes[m_slot];
    if (!scene) {
        return;
    }
    if (paused) {
        scene->m_isPaused = true;
    } else {
        scene->m_isPaused = false;
    }
}
