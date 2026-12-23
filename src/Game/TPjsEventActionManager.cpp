/* TPjsEventActionManager (class name from RTTI), the task that runs an event (USA (GUPE8P)
 * 0x80172F48-0x80173C70), and the object that loads the event's script and runs its entries
 * (0x80173C70-0x80174234). File name inferred from the class. Function names are placeholders
 * unless stated.
 *
 * Matching workaround: FrameRotationAxes.h and TNumEdit.h come first, for data that no code here
 * reads: .rodata starts with the axes of the one and the class names of the other. The linker drops
 * the other RTTI data of TNumEdit.h, as in the original. Revisit when the source of this data is
 * known.
 *
 * Not matching, only in Update: the original also has 0x28 zero bytes in front of the axes (USA
 * 0x804C3C90, Japan (GUPJ8P) 0x804C4328, PAL (GUPP8P) 0x804C4D60), which no code reads and whose
 * source is unknown. Without them the song names stand 0x28 bytes lower, which changes the four
 * instructions that address one. Besides, the functions do not stand in the original's order yet,
 * and .rodata ends with a type name that the original does not have here
 * (boost::detail::sp_counted_base). */
#include "Game/FrameRotationAxes.h"
#include "Game/TNumEdit.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/Singleton.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80170D8C.h"
#include "Game/TFogSet.h"
#include "Game/fn_80043C58.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/FrameEffectPool.h"
#include "Game/PlayerManage.h"
#include "Game/TPjsEventActionFade.h"
#include "Game/UnkManager_80014B90.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_80015A7C.h"
#include "Game/CameraRender.h"
#include "Game/TBlockManage.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/TObjBGM.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkObject_80051734.h"
#include <cstdio>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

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

void TPjsEventActionManager::fn_801738C4() {
    if (lbl_8057D6A0.field_0xCC.field_0x5 != 0) {
        field_0x34 = true;
    }
}

/* Swaps the words of the loaded script, which the file has in little-endian order (behaviour from
 * the body). */
extern "C" void fn_80173ED0(UnkPoints_80170D8C *script) {
    if (script == 0) {
        return;
    }
    fn_80043D0C(&script->field_0x0, 4);
    fn_80043D0C(&script->field_0x4, 4);
    fn_80043D0C(script->field_0x8, sizeof(script->field_0x8));
    int i;
    UnkScriptEntry_80173ED0 *entry = script->field_0x188;
    for (i = 0; i < script->field_0x4; i++) {
        fn_80043D0C(&entry->field_0x0, 4);
        fn_80043D0C(&entry->field_0x4, 4);
        fn_80043D0C(&entry->field_0x8, 4);
        fn_80043D0C(&entry->field_0xC, 4);
        fn_80043D0C(&entry->field_0x10, 4);
        fn_80043D0C(&entry->field_0x34, 4);
        fn_80043D0C(&entry->field_0x38, 4);
        fn_80043D0C(&entry->field_0x3C, 4);
        fn_80043D0C(&entry->field_0x40, 4);
        //! @bug The far plane at 0x44 is not swapped: the 15000 of event 8004 is read as a negative
        //! number and ignored, and the 50000 of event 8001 as 1354956800.
        entry++;
    }
}

/* The callback of the script's request: keeps the script and swaps it. */
extern "C" void fn_80173FA8(UnkFileRequest_80045044 *request) {
    UnkManager_80170D8C *loader = static_cast<UnkManager_80170D8C *>(request->userData);
    loader->m_state = UnkManager_80170D8C::STATE_LOADED;
    loader->field_0x8 = static_cast<UnkPoints_80170D8C *>(request->data);
    fn_80173ED0(loader->field_0x8);
}

int UnkManager_80170D8C::fn_80173C70(int id) const {
    if (UnkManager_80109D64::Instance()->field_0x24 != 0) {
        fn_801FAAA4(UnkManager_80109D64::Instance());
        fn_801FAF00(UnkManager_80109D64::Instance(), id, 0, 1, 0);
        fn_801FAAB4(UnkManager_80109D64::Instance());
    }
    return 0;
}

bool UnkManager_80170D8C::fn_80173CD4(int sceneNumber, float current, float previous) const {
    if (m_state != STATE_LOADED) {
        return false;
    }
    UnkScriptEntry_80173ED0 *entries = field_0x8->field_0x188;
    for (int i = 0; i < field_0x8->field_0x4; i++) {
        if (entries[i].field_0x4 > previous && entries[i].field_0x4 <= current) {
            if (entries[i].field_0x8 >= 0) {
                fn_80173C70(entries[i].field_0x8);
            }
            if (entries[i].field_0xC >= 0) {
                fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), entries[i].field_0xC, -1,
                            -1);
            }
            if (entries[i].field_0x10 >= 0) {
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), entries[i].field_0x10, 0,
                            0);
            }
            if (entries[i].field_0x14[0] != 0) {
                fn_801D5138(UnkSoundManagerSingleton_80053164::Instance(), entries[i].field_0x14);
            }
            if (entries[i].field_0x34 > 0) {
                if (UnkObject_801723E0::Instance()->GetManager() != 0) {
                    TPjsEventActionScene *scene =
                        UnkObject_801723E0::Instance()->GetManager()->GetScene();
                    if (scene != 0) {
                        scene->fn_80170C58(entries[i].field_0x34, entries[i].field_0x38 != 0,
                                           entries[i].field_0x3C);
                    }
                }
            }
            if (entries[i].field_0x40 > 0) {
                fn_80328DDC(entries[i].field_0x40);
            }
            if (entries[i].field_0x44 > 1) {
                UnkSingleton_8000DCC0::Instance()->SetFarPlane(entries[i].field_0x44);
            }
            return true;
        }
    }
    return true;
}

UnkManager_80170D8C::~UnkManager_80170D8C() {
    fn_8017409C();
}

bool UnkManager_80170D8C::fn_8017411C() {
    sprintf(field_0x10, "event/event%04d.scr", TPjsEventActionData::s_eventId);
    UnkFileRequest_80045044 request;
    request.path = field_0x10;
    request.data = 0;
    request.field_0x8 = 0;
    request.userData = this;
    request.callback = fn_80173FA8;
    UnkFogData_8016A4C8::Instance()->field_0x8 = true;
    field_0xC = UnkSingleton_8000DCC0::Instance()->field_0x0->farPlane;
    UnkSingleton_8000DCC0::Instance()->SetFarPlane(30000.0f);
    if (UnkFileManager_800371D8::Instance()->LoadAsync(&request, 1)) {
        m_state = STATE_LOADING;
        return true;
    }
    m_state = STATE_NONE;
    return false;
}

bool UnkManager_80170D8C::fn_8017409C() {
    m_state = STATE_NONE;
    UnkFogData_8016A4C8::Instance()->field_0x8 = false;
    UnkSingleton_8000DCC0::Instance()->SetFarPlane(field_0xC);
    if (field_0x8 != 0) {
        fn_80049B34(field_0x8);
        field_0x8 = 0;
        return true;
    }
    return false;
}

/* The file name of the event's song, built by Update (placeholder name). */
static char lbl_80580240[0x20];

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
    lbl_8057D6A0.field_0xC.field_0x28 = 60;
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
        int song = fn_801D7B0C();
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
    lbl_8057D6A0.field_0xC.field_0x28 = 3;
    s_keyIndex = -1;
    fn_8025D144(UnkManagerSingleton_80014B90::Instance(), this);
    fn_801D4C18(UnkSoundManagerSingleton_80053164::Instance());
    lbl_805EF948 = 0;
    fn_80015344(false);
    if (lbl_8051CE88[0] != 0) {
        lbl_8051CE88[0]->field_0x40 = 2;
    }
}

void TPjsEventActionManager::fn_801738E4() {
    Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->ReleaseAll();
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

UnkManager_80170D8C::UnkManager_80170D8C() {
    field_0x8 = 0;
}
