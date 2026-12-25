/* TPjsEventActionManager (class name from RTTI), the task that runs an event (USA (GUPE8P)
 * 0x80172F48-0x80173C70). File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). Function names are placeholders
 * unless stated.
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
/* Matching workaround: nothing in this file uses the next header. The first copy of its class's
 * instance pointer (UnkObject_801DDE9C, USA (GUPE8P) 0x805EF2C0) stands behind the .sbss of
 * Game/TPjsEventActionData.cpp and in front of the pointer that Game/fn_80174234.cpp has
 * (0x805EF2C8). This file and Game/UnkManager_80170D8C.cpp are linked between those two, so one of
 * them includes the class (see Game/Singleton.h). That it is this one is inferred. Revisit if
 * something shows which file it is. */
#include "Game/DeltaMorphAnimManagerTask.h"
#include "Game/Singleton.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80170D8C.h"
#include "Game/FrameEffectPool.h"
#include "Game/PlayerManage.h"
#include "Game/TPjsEventActionFade.h"
#include "Game/UnkManager_80014B90.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_80015A7C.h"
#include "Game/CameraRender.h"
#include "Game/TBlockManage.h"
#include "Game/IsndADX.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkObject_80051734.h"
#include <cstdio>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

const char *TPjsEventActionManager::s_name = "TPjsEventActionManager";

TPjsEventActionManager::TPjsEventActionManager(Task *parent, int eventId) : Task(parent) {
    field_0x34 = false;
    field_0x44 = 0;
    field_0x50 = false;
    m_name = s_name;
    fn_800CB4D8(UnkOwnerManager_800C9B84::Instance());
    fn_80172EE8();
    s_eventId = eventId;
    fn_80173908();
    UnkManagerSingleton_80170D8C::Instance()->fn_8017411C();
    Singleton<UnkFrameEffectPool_803284B4, CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
        ->fn_80328494();
    fn_80328640();
    field_0x38 = lbl_8057D6A0.field_0xC.field_0x4;
    s_isHalfRate = true;
    lbl_8057D6A0.field_0xC.field_0x4 = 2;
    lbl_8057D6A0.field_0xC.SetMaxFrameCount(60);
    fn_8025D1C4(UnkManagerSingleton_80014B90::Instance(), this, 1, "EventManager");
    s_holdsLastFrame = s_eventId < 950;
    fn_800A8D48(UnkManager_80074194::Instance());
    if (eventId == 8203) {
        lbl_8057D6A0.field_0xCC.field_0x58 = 0;
    }
    fn_801D4C38(UnkSoundManagerSingleton_80053164::Instance(), -20);
    lbl_805EF948 = 1;
    switch (eventId) {
    case 7001:
    case 7011:
    case 7201:
    case 7211:
    case 7811:
        fn_80015344(true);
        break;
    }
}

TPjsEventActionManager::~TPjsEventActionManager() {
    UnkManagerSingleton_80170D8C::Instance()->fn_8017409C();
    Singleton<UnkFrameEffectPool_803284B4, CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
        ->fn_80328474();
    UnkObject_801723E0::Instance()->field_0x0 = 0;
    fn_801738E4();
    if (!field_0x50 || !lbl_8057D6A0.field_0xCC.field_0x58) {
        fn_801D522C(UnkSoundManagerSingleton_80053164::Instance());
        fn_801D50D4(UnkSoundManagerSingleton_80053164::Instance());
    }
    fn_800CB4A8(UnkOwnerManager_800C9B84::Instance());
    if (s_isHalfRate) {
        s_isHalfRate = false;
        lbl_8057D6A0.field_0xC.field_0x4 = field_0x38;
    }
    lbl_8057D6A0.field_0xC.SetMaxFrameCount(3);
    s_keyIndex = -1;
    fn_8025D144(UnkManagerSingleton_80014B90::Instance(), this);
    fn_801D4C18(UnkSoundManagerSingleton_80053164::Instance());
    lbl_805EF948 = 0;
    fn_80015344(false);
    if (lbl_8051CE88[0] != 0) {
        lbl_8051CE88[0]->field_0x40 = 2;
    }
}

void TPjsEventActionManager::fn_80173908() {
    m_slot = 0;
    m_state = STATE_INIT;
    field_0x30 = 0.0f;
    Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->fn_802DFC78();
    field_0x84 = 0;
    field_0x88 = 0;
    for (int i = 0; i < 12; i++) {
        char path[0x40];
        sprintf(path, "event\\event%04d_scene%c.one", s_eventId, (char)('A' + i));
        UnkFileManager_800371D8 *files = UnkFileManager_800371D8::Instance();
        if (files->m_exists(path)) {
            field_0x54[field_0x84] = i;
            field_0x84++;
        }
    }
    if (field_0x84 <= 0) {
        m_state = STATE_FINISH;
    }
}

void TPjsEventActionManager::fn_801738E4() {
    Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->ReleaseAll();
}

void TPjsEventActionManager::fn_801738C4() {
    if (lbl_8057D6A0.field_0xCC.field_0x5 != 0) {
        field_0x34 = true;
    }
}

/* The file name of the event's song, built by Update (placeholder name). */
static char lbl_80580240[0x20];

void TPjsEventActionManager::Update(float) {
    if (fn_80044E10() == UnkManager_80044254::STATE_CLEAR &&
        (UnkObjectSingleton_80051734::Instance()->GetElement(4).field_0x8 & 0x400) == 0x400 &&
        !UnkObject_801723E0::Instance()->field_0x8 && lbl_8057D6A0.field_0xCC.field_0x5) {
        field_0x34 = true;
    }
    if (field_0x34 && m_state == STATE_PLAY) {
        if (fn_80174234(s_eventId)) {
            Finish();
            return;
        }
        fn_80328618();
        fn_80173878(1.0f, 0, 1);
        if (s_scenes[(m_slot + 1) % 2] == 0 ||
            s_scenes[fn_80172F80()]->m_loadState ==
                TPjsEventActionScene::LOAD_STATE_LOAD_SCENE_FINISH) {
            if (fn_80044E10() == UnkManager_80044254::STATE_COVERED) {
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
                fn_80172F80();
            }
        }
    }

    switch (m_state) {
    case STATE_INIT:
        if (fn_80172F9C(field_0x54[field_0x88++], 0)) {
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
        TBlockManage *blocks = lbl_8051CE88[0];
        s_scenes[m_slot]->field_0x68 = true;
        if (field_0x40 == 0) {
            if (!(blocks->field_0x978 | (blocks->field_0x40 != 0))) {
                field_0x30 += s_scenes[m_slot]->field_0x30;
                s_sceneId = s_scenes[m_slot]->field_0x28;
                m_state = STATE_WAIT_FOR_SONG;
                if (IsBattleEvent()) {
                    if (m_player == 0) {
                        fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(),
                                    "sng_Battle1.adx");
                    } else {
                        fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(),
                                    "sng_Battle2.adx");
                    }
                } else {
                    if (lbl_8057D6A0.field_0x58.field_0x4 == 0) {
                        sprintf(lbl_80580240, "sng_EV%04d_J.adx", s_eventId);
                    } else {
                        sprintf(lbl_80580240, "sng_EV%04d_E.adx", s_eventId);
                    }
                    if (s_eventId == 8203) {
                        fn_801D50F4(UnkSoundManagerSingleton_80053164::Instance(), lbl_80580240);
                    } else {
                        fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(), lbl_80580240);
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
        fn_80173834(0.0f, 1);
        s_scenes[m_slot]->fn_801712F4(true);
        s_scenes[m_slot]->field_0x68 = false;
        break;
    }
    case STATE_CREATE_NEXT_SCENE:
        if (field_0x88 < field_0x84) {
            fn_80172F9C(field_0x54[field_0x88++], -1);
        }
        m_state = STATE_PLAY;
        break;
    case STATE_PLAY:
        if (s_scenes[m_slot] == 0) {
            m_state = STATE_FINISH;
            break;
        }
        if (s_scenes[m_slot]->fn_80171124()) {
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
                s_scenes[m_slot]->fn_801712F4(true);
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
                    if (lbl_8057D6A0.field_0xCC.field_0x5) {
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
                        lbl_8057D6A0.field_0xCC.field_0x58 = 1;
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
            fn_80173878(1.0f, 0, 1);
        }
        break;
    case STATE_FINISH:
        Finish();
        break;
    }
}

bool TPjsEventActionManager::fn_80172F9C(int sceneId, int slot) {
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

int TPjsEventActionManager::fn_80172F80() {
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

void TPjsEventActionManager::fn_80172F48(bool arg0) {
    TPjsEventActionScene *scene = s_scenes[m_slot];
    if (scene == 0) {
        return;
    }
    if (arg0) {
        scene->field_0x68 = true;
    } else {
        scene->field_0x68 = false;
    }
}
