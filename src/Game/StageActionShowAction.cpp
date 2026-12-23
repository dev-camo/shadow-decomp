/* StageAction::ShowAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageActionShowAction.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/GiCsdHelpers.h"
#include "Game/TGameInfomation.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkCharacterId.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkSoundManager_80053164.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

extern "C" {
/* Returns obj->field_0x0 when non-null, otherwise null; requires obj non-null. */
TPjsEventActionManager *fn_80348F40(UnkObject_801723E0 *obj);
}

namespace StageAction {

ShowAction::ShowAction() : m_state(0) {
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);
    fn_801D4FBC(UnkSoundManagerSingleton_80053164::Instance(), 1);
    lbl_8057D6A0.field_0x60.field_0x0 = 0;
    lbl_8057D6A0.field_0xCC.field_0x5 = 0;
    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(21));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&ShowAction::OnDraw, this, _1));
    m_project = new CProject();
    if (m_project != 0) {
        TCsdSystem::Instance()->fn_800422A8(m_project, fn_800C02CC("CsdFiles/2P_Start"));
        m_project->LoadFile(TCsdSystem::Instance()->fn_800423B8("CsdFiles/2P_Start", 0));
        m_project->fn_8036D598(0);
    }
    lbl_8057D6A0.field_0x148.field_0x0[0] = 0;
    fn_801D522C(UnkSoundManagerSingleton_80053164::Instance());
}

ShowAction::~ShowAction() {
    fn_801D4EA0(UnkSoundManagerSingleton_80053164::Instance());
    lbl_8057D6A0.field_0xCC.field_0x5 = 1;
    if (m_project != 0) {
        delete m_project;
    }
    lbl_8057D6A0.field_0x148.field_0x0[0] = 1;
    fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(), "sng_stg0800.adx");
}

} // namespace StageAction

extern "C" TPjsEventActionManager *fn_80348F40(UnkObject_801723E0 *obj) {
    return obj->field_0x0 != 0 ? obj->field_0x0 : 0;
}

namespace StageAction {

void ShowAction::fn_8017458C() {
    RCPtr<CScene> scene;
    switch (m_state) {
    case 0: {
        int eventId;
        switch (lbl_8057D6A0.field_0xCC.characters[0]) {
        case CHARACTER_SHADOW:
            eventId = 0x3B6;
            break;
        case CHARACTER_2P_YELLOW:
            eventId = 0x3D2;
            break;
        case CHARACTER_2P_GUN_PINK:
            eventId = 0x3D0;
            break;
        case CHARACTER_2P_GUN_BLUE:
            eventId = 0x3CA;
            break;
        case CHARACTER_2P_CANNON_ORANGE:
            eventId = 0x3CE;
            break;
        case CHARACTER_2P_CANNON_GREEN:
            eventId = 0x3CC;
            break;
        default:
            eventId = 0x3B6;
            break;
        }
        fn_8017430C(UnkObject_801723E0::Instance(), eventId);
        TPjsEventActionManager *ev = fn_80348F40(UnkObject_801723E0::Instance());
        ev->field_0x4C = 0;
        m_state = 1;
        m_sceneStarted = false;
        fn_8034888C(0);
        break;
    }
    case 1:
        if (!m_sceneStarted) {
            if (UnkObject_801723E0::Instance()->field_0x0 != 0 &&
                fn_80044E10() != UnkManager_80044254::STATE_CLEAR) {
                break;
            }
            scene = m_project->GetScene("Start");
            if (scene.Get() != 0) {
                scene.Get()->SetMotion("1P");
                scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
                scene.Get()->SetFrame(scene.Get()->GetMotionStart("1P"));
                scene.Get()->Resume();
            }
            m_sceneStarted = true;
        } else if (UnkObject_801723E0::Instance()->field_0x0 == 0) {
            int eventId;
            switch (lbl_8057D6A0.field_0xCC.characters[1]) {
            case CHARACTER_SHADOW:
                eventId = 0x3B6;
                break;
            case CHARACTER_2P_YELLOW:
                eventId = 0x3D2;
                break;
            case CHARACTER_2P_GUN_PINK:
                eventId = 0x3D0;
                break;
            case CHARACTER_2P_GUN_BLUE:
                eventId = 0x3CA;
                break;
            case CHARACTER_2P_CANNON_ORANGE:
                eventId = 0x3CE;
                break;
            case CHARACTER_2P_CANNON_GREEN:
                eventId = 0x3CC;
                break;
            default:
                eventId = 0x3B6;
                break;
            }
            fn_8017430C(UnkObject_801723E0::Instance(), eventId);
            TPjsEventActionManager *ev = fn_80348F40(UnkObject_801723E0::Instance());
            ev->field_0x4C = 1;
            m_state = 2;
            m_sceneStarted = false;
            fn_8034888C(1);
        }
        break;
    case 2:
        if (!m_sceneStarted) {
            if (UnkObject_801723E0::Instance()->field_0x0 != 0 &&
                fn_80044E10() != UnkManager_80044254::STATE_CLEAR) {
                break;
            }
            scene = m_project->GetScene("Start");
            if (scene.Get() != 0) {
                scene.Get()->SetMotion("2P");
                scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
                scene.Get()->SetFrame(scene.Get()->GetMotionStart("2P"));
                scene.Get()->Resume();
            }
            m_sceneStarted = true;
        } else if (UnkObject_801723E0::Instance()->field_0x0 == 0) {
            fn_80173834(0.0f, 1);
            lbl_8057D6A0.field_0xC.field_0x10 = 1.0f;
            lbl_8057D6A0.field_0x60.field_0x0 = 1;
            lbl_8057D6A0.field_0x60.field_0x4[0] = 0;
            lbl_8057D6A0.field_0x60.field_0x4[1] = 1;
            m_state = 3;
            m_sceneStarted = false;
            fn_801D4EA0(UnkSoundManagerSingleton_80053164::Instance());
        }
        break;
    case 3:
        scene = m_project->GetScene("Start");
        if (!m_sceneStarted) {
            if (fn_80044E10() != UnkManager_80044254::STATE_CLEAR) {
                break;
            }
            scene = m_project->GetScene("Start");
            if (scene.Get() != 0) {
                scene.Get()->SetMotion("Start");
                scene.Get()->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
                scene.Get()->SetFrame(scene.Get()->GetMotionStart("Start"));
                scene.Get()->Resume();
            }
            m_sceneStarted = true;
        } else if (IsScenePaused(scene.operator->())) {
            m_state = 4;
        }
        break;
    case 4:
        UnkManager_80074470::Instance()->fn_80175EEC(3, true);
        break;
    }
    if (m_project != 0 && m_sceneStarted) {
        m_project->fn_8036DAD4();
    }
}

void ShowAction::OnDraw(RednerDrawArgs &args) {
    if (m_project == 0 || !m_sceneStarted) {
        return;
    }
    m_project->Draw();
}

void ShowAction::fn_8034888C(int player) {
    if (lbl_8057D6A0.field_0xCC.field_0x64 == 0) {
        switch (player) {
        case 0:
            fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), 0x1B, -1, -1);
            break;
        case 1:
            fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), 0x1D, -1, -1);
            break;
        }
    } else if (lbl_8057D6A0.field_0x144 == player) {
        fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), 0x1E, -1, -1);
    } else {
        fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), 0x20, -1, -1);
    }
}

} // namespace StageAction
