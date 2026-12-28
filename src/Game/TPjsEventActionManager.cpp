/* TPjsEventActionManager (class name from RTTI), the task that runs an event (USA (GUPE8P)
 * 0x80172F48-0x80173C70). File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). Method names are inferred from the
 * implementations and callers.
 *
 * Matching workaround: EffectLauncher.h, FrameRotationAxes.h and TNumEdit.h come first, for data
 * that no code here reads: .rodata starts with the zero templates of ToRwV3d.h and of
 * EffectLauncher.h, which includes it (0x28 bytes at USA 0x804C3C90), the axes and the class names
 * of TNumEdit.h. The linker drops the other RTTI data of TNumEdit.h, as in the original. Revisit
 * when the source of this data is known. */
#include "Game/EffectLauncher.h"
#include "Game/FrameRotationAxes.h"
#include "Game/TNumEdit.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/EventControl.h"
#include "Game/TPjsEventActionScene.h"
/* Matching workaround: nothing in this file uses the next header. The first copy of its class's
 * instance pointer (UnkObject_801DDE9C, USA (GUPE8P) 0x805EF2C0) stands behind the .sbss of
 * Game/TPjsEventActionData.cpp and in front of the pointer that Game/fn_80174234.cpp has
 * (0x805EF2C8). This file and Game/UnkManager_80170D8C.cpp are linked between those two, so one of
 * them includes the class (see Game/Singleton.h). That it is this one is inferred. Revisit if
 * something shows which file it is. */
#include "Game/DeltaMorphAnimManagerTask.h"
#include "Game/Singleton.h"
#include "Game/Fade.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80170D8C.h"
#include "Game/FrameEffectPool.h"
#include "Game/TPjsEventActionFade.h"
#include "Game/InitManager.h"
#include "Game/SetManager.h"
#include "Game/AudioManager.h"
#include "Game/MotionBinding.h"
#include "Game/CameraRender.h"
#include "Game/TBlockManage.h"
#include "Game/IsndADX.h"
#include "Game/PlayerManager.h"
#include "Game/UnkObject_80051734.h"
#include <cstdio>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;
using SonicteamUSA::System::Fade::FadeManager;

const char *TPjsEventActionManager::s_name = "TPjsEventActionManager";

TPjsEventActionManager::TPjsEventActionManager(Task *parent, int eventId) : Task(parent) {
    field_0x34 = false;
    field_0x44 = 0;
    field_0x50 = false;
    m_name = s_name;
    SetManager::Instance()->Suspend();
    fn_80172EE8();
    s_eventId = eventId;
    ScanScenes();
    UnkManagerSingleton_80170D8C::Instance()->fn_8017411C();
    Singleton<UnkFrameEffectPool_803284B4, CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
        ->fn_80328494();
    TPjsEventActionFade::Allow();
    field_0x38 = g_gameState.frameTime.frameInterval;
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
    lbl_805EF948 = 1;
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
    UnkManagerSingleton_80170D8C::Instance()->fn_8017409C();
    Singleton<UnkFrameEffectPool_803284B4, CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
        ->fn_80328474();
    UnkObject_801723E0::Instance()->field_0x0 = 0;
    ReleasePacks();
    if (!field_0x50 || !g_gameState.sequence.keepBgm) {
        AudioManager::Instance()->StopBGM();
        AudioManager::Instance()->StopSubBGM();
    }
    SetManager::Instance()->Resume();
    if (s_isHalfRate) {
        s_isHalfRate = false;
        g_gameState.frameTime.frameInterval = field_0x38;
    }
    g_gameState.frameTime.SetMaxFrameCount(3);
    s_keyIndex = -1;
    InitManagerSingleton::Instance()->Unregister(this);
    AudioManager::Instance()->ResetBGMVolume();
    lbl_805EF948 = 0;
    SetLargeBoundingSpheres(false);
    if (TBlockManage::s_instances[0] != 0) {
        TBlockManage::s_instances[0]->m_waitFrames = 2;
    }
}

void TPjsEventActionManager::ScanScenes() {
    m_slot = 0;
    m_state = STATE_INIT;
    field_0x30 = 0.0f;
    Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->fn_802DFC78();
    field_0x84 = 0;
    field_0x88 = 0;
    for (int i = 0; i < 12; i++) {
        char path[0x40];
        sprintf(path, "event\\event%04d_scene%c.one", s_eventId, (char)('A' + i));
        FileManager *files = FileManager::Instance();
        if (files->m_exists(path)) {
            field_0x54[field_0x84] = i;
            field_0x84++;
        }
    }
    if (field_0x84 <= 0) {
        m_state = STATE_FINISH;
    }
}

void TPjsEventActionManager::ReleasePacks() {
    Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->ReleaseAll();
}

void TPjsEventActionManager::RequestSkip() {
    if (g_gameState.sequence.canSkipEvent) {
        field_0x34 = true;
    }
}

/* The file name of the event's song, built by Update (placeholder name). */
static char lbl_80580240[0x20];

void TPjsEventActionManager::Update(float) {
    if (GetFadeState() == FadeManager::STATE_CLEAR &&
        (UnkObjectSingleton_80051734::Instance()->GetElement(4).pressed & 0x400) == 0x400 &&
        !UnkObject_801723E0::Instance()->field_0x8 && g_gameState.sequence.canSkipEvent) {
        field_0x34 = true;
    }
    if (field_0x34 && m_state == STATE_PLAY) {
        if (fn_80174234(s_eventId)) {
            Finish();
            return;
        }
        TPjsEventActionFade::Stop();
        FadeOut(FALSE, TRUE, 1.0f);
        if (s_scenes[(m_slot + 1) % 2] == 0 ||
            s_scenes[GetNextSlot()]->m_loadState ==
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
    for (int i = 0; i < field_0x84; i++) {
        if (s_scenes[m_slot] == 0 || field_0x54[i] != s_scenes[m_slot]->field_0x28) {
            if (s_scenes[(m_slot + 1) % 2] != 0 &&
                field_0x54[i] == s_scenes[(m_slot + 1) % 2]->field_0x28) {
                GetNextSlot();
            }
        }
    }

    switch (m_state) {
    case STATE_INIT:
        if (CreateScene(field_0x54[field_0x88++], 0)) {
            m_state = STATE_INIT_WAIT;
            field_0x40 = 2;
            field_0x48 = 0;
        } else {
            m_state = STATE_FINISH;
        }
        break;
    case STATE_INIT_WAIT: {
        TPjsEventActionScene *scene = s_scenes[m_slot];
        if (scene->m_loadState == TPjsEventActionScene::LOAD_STATE_LOAD_SCENE_FINISH) {
            scene->field_0x68 = false;
            field_0x40--;
            if (field_0x40 == 0) {
                m_state = STATE_START_SONG;
                s_frame = 0.0f;
                field_0x40 = 2;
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
        s_scenes[m_slot]->field_0x68 = true;
        if (field_0x40 == 0) {
            if (!(blockManager->m_loading | (blockManager->m_waitFrames != 0))) {
                field_0x30 += s_scenes[m_slot]->field_0x30;
                s_sceneId = s_scenes[m_slot]->field_0x28;
                m_state = STATE_WAIT_FOR_SONG;
                if (IsBattleEvent()) {
                    if (m_player == 0) {
                        AudioManager::Instance()->PlayBGM("sng_Battle1.adx");
                    } else {
                        AudioManager::Instance()->PlayBGM("sng_Battle2.adx");
                    }
                } else {
                    if (g_gameState.languageSettings.voiceLanguage == 0) {
                        sprintf(lbl_80580240, "sng_EV%04d_J.adx", s_eventId);
                    } else {
                        sprintf(lbl_80580240, "sng_EV%04d_E.adx", s_eventId);
                    }
                    if (s_eventId == 8203) {
                        AudioManager::Instance()->PlaySubBGM(lbl_80580240);
                    } else {
                        AudioManager::Instance()->PlayBGM(lbl_80580240);
                    }
                }
            }
        } else {
            field_0x40--;
        }
        break;
    }
    case STATE_WAIT_FOR_SONG: {
        int song = IsndADX::BGM_GetStatus();
        if ((song == 1 || song == 2) && ++field_0x48 <= 100) {
            break;
        }
        m_state = STATE_CREATE_NEXT_SCENE;
        FadeIn(TRUE, 0.0f);
        s_scenes[m_slot]->SetVisible(true);
        s_scenes[m_slot]->field_0x68 = false;
        break;
    }
    case STATE_CREATE_NEXT_SCENE:
        if (field_0x88 < field_0x84) {
            CreateScene(field_0x54[field_0x88++], -1);
        }
        m_state = STATE_PLAY;
        break;
    case STATE_PLAY:
        if (s_scenes[m_slot] == 0) {
            m_state = STATE_FINISH;
            break;
        }
        if (s_scenes[m_slot]->IsFinished()) {
            TPjsEventActionScene *next = s_scenes[(m_slot + 1) % 2];
            if (next != 0 &&
                next->m_loadState != TPjsEventActionScene::LOAD_STATE_LOAD_SCENE_FINISH) {
                break;
            }
            Singleton<UnkFrameEffectPool_803284B4,
                      CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
                ->StopEffects();
            s_scenes[m_slot]->Finish();
            s_scenes[m_slot] = 0;
            field_0x44 = 0;
            m_slot = (m_slot + 1) % 2;
            if (s_scenes[m_slot] != 0) {
                s_scenes[m_slot]->field_0x2C = field_0x30;
                s_sceneId = s_scenes[m_slot]->field_0x28;
                s_scenes[m_slot]->SetVisible(true);
                s_scenes[m_slot]->field_0x68 = false;
                field_0x30 = s_scenes[m_slot]->field_0x30;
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
        if (s_scenes[(m_slot + 1) % 2] == 0) {
            TPjsEventActionScene *scene = s_scenes[m_slot];
            if (scene != 0 && scene->field_0x30 - scene->field_0x34 - scene->field_0x2C < 50.0f) {
                field_0x44++;
                if (field_0x44 > 2) {
                    field_0x50 = true;
                    if (g_gameState.sequence.canSkipEvent) {
                        field_0x34 = true;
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
            field_0x34 = true;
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
    if (s_scenes[slot] == 0) {
        s_scenes[slot] =
            new TPjsEventActionScene(UnkObject_801723E0::Instance()->field_0x0, sceneId);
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
    if (scene == 0) {
        return;
    }
    if (paused) {
        scene->field_0x68 = true;
    } else {
        scene->field_0x68 = false;
    }
}
