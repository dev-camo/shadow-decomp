/* StageAction::Result2PAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageActionResult2PAction.h"
#include "Game/CSD/CTexList.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/PlayerManage.h"
#include "Game/TGameInfomation.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkCharacterId.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80079808.h"
#include "Game/TBlockManage.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkManager_80074194.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::CTexList;
using Chao::CSD::RCPtr;

namespace StageAction {

Result2PAction::Result2PAction() {
    fn_800A8D48(UnkManager_80074194::Instance());
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);
    m_savedField0xD1 = lbl_8057D6A0.field_0xCC.field_0x5;
    UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
    mgr->field_0x14 = 1;
    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(21));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&Result2PAction::OnDraw, this, _1));
    m_project = 0;

    UnkFileRequest_80045044 req;
    req.path = fn_800C02CC("csdFiles/2P_Result");
    req.data = 0;
    req.field_0x8 = 0;
    req.userData = this;
    req.callback = &Result2PAction::OnTexListLoaded;
    UnkFileManager_800371D8::Instance()->LoadAsync(&req, 1);
    m_texListData = 0;
    m_texListSize = 0;
    m_texListLoadFailed = false;

    req.path = TCsdSystem::Instance()->fn_800423B8("csdFiles/2P_Result", 0);
    req.data = 0;
    req.field_0x8 = 0;
    req.userData = this;
    req.callback = &Result2PAction::OnProjectLoaded;
    UnkFileManager_800371D8::Instance()->LoadAsync(&req, 1);
    m_projectData = 0;
    m_projectSize = 0;
    m_projectLoadFailed = false;

    boost::shared_ptr<CharInfo> p0 = fn_800A8C54(UnkManager_80074194::Instance(), 0).lock();
    boost::shared_ptr<CharInfo> p1 = fn_800A8C54(UnkManager_80074194::Instance(), 1).lock();
    if (p0.get() != 0 && p1.get() != 0) {
        bool dead0 = fn_800B77A0(p0);
        bool dead1 = fn_800B77A0(p1);
        if (!dead0 && !dead1) {
            s32 rings0 = fn_8016F280(&fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x28);
            s32 rings1 = fn_8016F280(&fn_80178B5C(UnkManager_80079808::Instance(), 1)->field_0x28);
            if (rings0 == rings1) {
                lbl_8057D6A0.field_0x144 = -1;
                m_result = 0;
            } else if (rings0 < rings1) {
                lbl_8057D6A0.field_0xCC.field_0x64++;
                lbl_8057D6A0.field_0xCC.field_0x6C++;
                lbl_8057D6A0.field_0x144 = 1;
                m_result = 1;
            } else {
                lbl_8057D6A0.field_0xCC.field_0x64++;
                lbl_8057D6A0.field_0xCC.field_0x68++;
                lbl_8057D6A0.field_0x144 = 0;
                m_result = 1;
            }
            m_state = 0;
        } else if (dead0 && dead1) {
            lbl_8057D6A0.field_0x144 = -1;
            m_result = 0;
            m_state = 2;
        } else if (dead0) {
            lbl_8057D6A0.field_0xCC.field_0x64++;
            lbl_8057D6A0.field_0xCC.field_0x6C++;
            lbl_8057D6A0.field_0x144 = 1;
            m_result = 1;
            m_state = 4;
            m_timer = 1.0f;
        } else {
            lbl_8057D6A0.field_0xCC.field_0x64++;
            lbl_8057D6A0.field_0xCC.field_0x68++;
            lbl_8057D6A0.field_0x144 = 0;
            m_result = 1;
            m_state = 4;
            m_timer = 1.0f;
        }
    }
}

Result2PAction::~Result2PAction() {
    lbl_8057D6A0.field_0xCC.field_0x5 = m_savedField0xD1;
    fn_800A8DFC(UnkManager_80074194::Instance());
    if (m_project != 0) {
        delete m_project;
    }
    if (m_texListData != 0) {
        fn_80049B34(m_texListData);
    }
    if (m_projectData != 0) {
        fn_80049B34(m_projectData);
    }
}

void Result2PAction::fn_8017458C() {
    RCPtr<CScene> scene;
    if (m_project != 0) {
        m_project->fn_8036DAD4();
    } else if (m_texListData != 0 && m_projectData != 0) {
        m_project = new CProject();
        RCPtr<CTexList> texList(Chao::CSD::CreateTexList(0x2E525754));
        texList.Get()->LoadInDirectory(m_texListData, m_texListSize, 0);
        m_project->SetTexList(texList);
        m_project->Load(m_projectData, m_projectSize, 0);
        m_project->fn_8036D598(0);
        scene = m_project->GetScene("Result");
        scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene.Get()->SetSpeed(0.0f);
        scene = m_project->GetScene("TimeUp");
        scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        scene.Get()->SetSpeed(0.0f);
    }

    m_timer -= lbl_8057D6A0.field_0xC.field_0xC;

    switch (m_state) {
    case 0:
        if (m_project != 0) {
            scene = m_project->GetScene("TimeUp");
            scene.Get()->SetMotion("Default");
            scene.Get()->SetSpeed(1.0f);
            m_state = 1;
        }
        break;
    case 1:
        if (m_project->GetScene("TimeUp").Get()->m_paused) {
            if (m_result == 0) {
                m_state = 2;
            } else {
                fn_801D522C(UnkSoundManagerSingleton_80053164::Instance());
                lbl_8057D6A0.field_0xCC.field_0x5 = 0;
                s32 winsNeeded = lbl_8057D6A0.field_0xCC.field_0x60 / 2 + 1;
                if (lbl_8057D6A0.field_0xCC.field_0x68 == winsNeeded ||
                    lbl_8057D6A0.field_0xCC.field_0x6C == winsNeeded) {
                    static const RwRGBA kWhite = {0xFF, 0xFF, 0xFF, 0xFF};
                    fn_80204874(&kWhite);
                    m_result = 2;
                } else {
                    static const RwRGBA kBlack = {0, 0, 0, 0};
                    fn_80204874(&kBlack);
                }
                fn_80173878(1.0f, 0, 1);
                m_state = 5;
            }
        }
        break;
    case 2:
        if (m_project != 0) {
            scene = m_project->GetScene("Result");
            scene.Get()->SetMotion("Draw");
            scene.Get()->SetSpeed(1.0f);
            m_state = 3;
        }
        break;
    case 3:
        if (m_project->GetScene("Result").Get()->m_paused) {
            static const RwRGBA kBlack = {0, 0, 0, 0};
            fn_80204874(&kBlack);
            fn_80173878(1.0f, 0, 1);
            m_state = 11;
        }
        break;
    case 4:
        if (m_timer < 0.0f) {
            fn_801D522C(UnkSoundManagerSingleton_80053164::Instance());
            lbl_8057D6A0.field_0xCC.field_0x5 = 0;
            s32 winsNeeded = lbl_8057D6A0.field_0xCC.field_0x60 / 2 + 1;
            if (lbl_8057D6A0.field_0xCC.field_0x68 == winsNeeded ||
                lbl_8057D6A0.field_0xCC.field_0x6C == winsNeeded) {
                static const RwRGBA kWhite = {0xFF, 0xFF, 0xFF, 0xFF};
                fn_80204874(&kWhite);
                m_result = 2;
            } else {
                static const RwRGBA kBlack = {0, 0, 0, 0};
                fn_80204874(&kBlack);
            }
            fn_80173878(1.0f, 0, 1);
            m_state = 5;
        }
        break;
    case 5:
        if (fn_80044E10() == UnkManager_80044254::STATE_COVERED) {
            int eventId;
            switch (lbl_8057D6A0.field_0xCC.characters[lbl_8057D6A0.field_0x144]) {
            case CHARACTER_SHADOW:
                eventId = 0x3B7;
                break;
            case CHARACTER_2P_YELLOW:
                eventId = 0x3D3;
                break;
            case CHARACTER_2P_GUN_PINK:
                eventId = 0x3D1;
                break;
            case CHARACTER_2P_GUN_BLUE:
                eventId = 0x3CB;
                break;
            case CHARACTER_2P_CANNON_ORANGE:
                eventId = 0x3CF;
                break;
            case CHARACTER_2P_CANNON_GREEN:
                eventId = 0x3CD;
                break;
            default:
                eventId = 0x3B6;
                break;
            }
            fn_8017430C(UnkObject_801723E0::Instance(), eventId);
            lbl_8057D6A0.field_0x148.field_0x0[0] = 0;
            fn_800A8D9C(UnkManager_80074194::Instance());
            m_state = 6;
        }
        break;
    case 6: {
        UnkObject_801723E0 *evMgr = UnkObject_801723E0::Instance();
        TPjsEventActionManager *ev = evMgr->field_0x0 != 0 ? evMgr->field_0x0 : 0;
        if (ev != 0) {
            if (ev->field_0x28 != 5) {
                break;
            }
            fn_80172F48(ev, true);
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
            TBlockManage *obj = lbl_8051CE88[0];
            if ((obj->field_0x978 | (obj->field_0x40 != 0)) == 0) {
                UnkObject_801723E0 *evMgr = UnkObject_801723E0::Instance();
                TPjsEventActionManager *ev = evMgr->field_0x0 != 0 ? evMgr->field_0x0 : 0;
                if (ev != 0) {
                    fn_80172F48(ev, false);
                }
                fn_80173834(0.0f, 1);
                lbl_8057D6A0.field_0x60.field_0x0 = 0;
                m_state = 8;
                m_timer = 3.8f;
            }
        }
        break;
    case 8:
        if (fn_80044E10() == UnkManager_80044254::STATE_CLEAR && m_project != 0) {
            if (m_result == 2) {
                scene = m_project->GetScene("Result");
                scene.Get()->SetMotion("Winner");
                scene.Get()->SetSpeed(1.0f);
                m_state = 10;
                if (lbl_8057D6A0.field_0xCC.field_0x60 == 1) {
                    fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), 0x28, -1, -1);
                } else if (lbl_8057D6A0.field_0xCC.field_0x60 ==
                           lbl_8057D6A0.field_0xCC.field_0x64) {
                    fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), 0x28, -1, -1);
                } else {
                    fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), 0x24, -1, -1);
                }
            } else {
                m_state = 9;
                if (lbl_8057D6A0.field_0xCC.field_0x64 == 1) {
                    fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), 0x22, -1, -1);
                } else {
                    fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), 0x26, -1, -1);
                }
            }
        }
        break;
    case 9:
        if (m_timer < 0.0f) {
            static const RwRGBA kBlack = {0, 0, 0, 0};
            fn_80204874(&kBlack);
            fn_80173878(1.0f, 0, 1);
            m_state = 11;
        }
        break;
    case 10:
        if (m_timer < 0.0f) {
            static const RwRGBA kBlack = {0, 0, 0, 0};
            fn_80204874(&kBlack);
            fn_80173878(1.0f, 0, 1);
            m_state = 11;
        }
        break;
    case 11:
        if (fn_80044E10() == UnkManager_80044254::STATE_COVERED) {
            if (m_result == 0) {
                UnkManager_80074470::Instance()->fn_80175EEC(7, true);
            } else {
                lbl_8057D6A0.field_0xCC.field_0x5 = 1;
                fn_801742E0(UnkObject_801723E0::Instance());
                if (m_result == 2) {
                    UnkManager_80074470::Instance()->fn_80175EEC(11, true);
                } else {
                    UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
                    mgr->field_0x10 = 4;
                    UnkManager_80074470::Instance()->fn_80175EEC(16, true);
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

void Result2PAction::OnTexListLoaded(UnkFileRequest_80045044 *request) {
    void *data = request->data;
    Result2PAction *self = static_cast<Result2PAction *>(request->userData);
    u32 size = request->field_0x8;
    self->m_texListData = data;
    self->m_texListSize = size;
    if (data == 0) {
        self->m_texListLoadFailed = true;
    }
}

void Result2PAction::OnProjectLoaded(UnkFileRequest_80045044 *request) {
    void *data = request->data;
    Result2PAction *self = static_cast<Result2PAction *>(request->userData);
    u32 size = request->field_0x8;
    self->m_projectData = data;
    self->m_projectSize = size;
    if (data == 0) {
        self->m_projectLoadFailed = true;
    }
}

} // namespace StageAction
