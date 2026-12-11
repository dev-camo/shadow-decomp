/* GiGameOver (class name from RTTI): the game-over screen task and the functions that
 * StageAction::TryAgainAction calls on it. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GiGameOver.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/GiCsdHelpers.h"
#include "Game/TGameInfomation.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkLayer_8004DFB0.h"
#include "Game/UnkObject_8003F8D4.h"
#include "Game/UnkSoundManager_80053164.h"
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

bool fn_802E3B64(void) {
    if (s_instance != 0) {
        return false;
    }
    new GiGameOver(fn_801EB304(fn_8001C4F8(), 3));
    return true;
}

bool fn_802E3B3C(void) {
    if (s_instance == 0) {
        return false;
    }
    s_instance->Finish();
    return true;
}

bool fn_802E3B20(void) {
    if (s_instance != 0) {
        return s_instance->m_busy;
    }
    return false;
}

void fn_802E3B0C(bool yes) {
    if (s_instance != 0) {
        s_instance->m_yes = yes;
    }
}

void fn_802E3AEC(void) {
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
        /* Matching workaround: as in TGiPause, two statements stand for a call of a static member
         * function through the object (fn_8003F8D4()->fn_800422A8(...), inferred). */
        fn_8003F8D4();
        fn_800422A8(m_project, fn_800C02CC(s_projectName));
        m_project->LoadFile(fn_800423B8(fn_8003F8D4(), s_projectName, 0));
        m_project->fn_8036D598(0);

        RCPtr<CScene> scene = m_project->GetScene("GameOver");
        if (scene.Get() != 0) {
            if (lbl_8057D6A0.field_0xA8.field_0xA) {
                scene.Get()->SetMotion("ContinueOpen");
                m_state = 1;
            } else {
                scene.Get()->SetMotion("GameoverOpen");
                m_state = 0;
            }
            scene.Get()->fn_803659DC(Chao::CSD::MOTION_END_PAUSE);
        }

        scene = m_project->GetScene("Loop");
        if (scene.Get() != 0) {
            scene.Get()->SetMotion("Loop");
            scene.Get()->fn_803659DC(Chao::CSD::MOTION_END_WRAP);
        }
    }

    m_layer = fn_8004E24C(fn_80046178()->m_levels[15]);
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&GiGameOver::OnDraw, this, _1));
}

GiGameOver::~GiGameOver() {
    if (m_project != 0) {
        delete m_project;
    }
    s_instance = 0;
}

/* The corner colours of the "yes" and "no" nodes for each choice, and the tints that Update sets
 * in state 2 (names inferred). They are defined here, after the constructor: the original .sdata
 * holds them after the RTTI record of the binder that the constructor creates, and defined at the
 * top of the file they come before it. */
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
    case 0:
        if (IsScenePaused(scene.operator->())) {
            scene.Get()->SetMotion("ContinueOpen");
            scene.Get()->SetFrame(scene.Get()->GetMotionStart("ContinueOpen"));
            scene.Get()->fn_803659DC(Chao::CSD::MOTION_END_PAUSE);
            scene.Get()->Resume();
            m_state++;
        }
        break;
    case 1:
        if (IsScenePaused(scene.operator->())) {
            scene.Get()->SetMotion("Select");
            scene.Get()->SetFrame(scene.Get()->GetMotionStart("Select"));
            scene.Get()->fn_803659DC(Chao::CSD::MOTION_END_WRAP);
            scene.Get()->Resume();
            m_busy = false;
            m_state++;
        }
        break;
    case 2:
        if (m_confirmed) {
            scene.Get()->SetMotion("On");
            scene.Get()->SetFrame(scene.Get()->GetMotionStart("On"));
            scene.Get()->fn_803659DC(Chao::CSD::MOTION_END_PAUSE);
            scene.Get()->Resume();
            if (m_yes) {
                if (!lbl_8057D6A0.field_0xA8.field_0xA) {
                    fn_801D51A0(fn_80053164(), 0x2A, -1, -1);
                    if (lbl_8057D6A0.field_0x58.field_0x0 == 0) {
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
    case 3:
        m_wait -= dt;
        if (m_wait < 0.0f) {
            scene.Get()->SetMotion("ContinueOpen");
            scene.Get()->SetFrame(scene.Get()->GetMotionEnd("ContinueOpen"));
            scene.Get()->SetSpeed(-1.0f);
            scene.Get()->fn_803659CC(Chao::CSD::MOTION_END_PAUSE);
            scene.Get()->Resume();
            m_state++;
        }
        break;
    case 4:
        if (IsScenePaused(scene.operator->())) {
            Finish();
        }
        break;
    }

    for (int corner = 0; corner < 4; corner++) {
        if (m_yes) {
            scene.Get()->fn_803666B4("yes").Get()->SetColor(corner, s_yesChosen);
            scene.Get()->fn_803666B4("no").Get()->SetColor(corner, s_noUnchosen);
        } else {
            scene.Get()->fn_803666B4("yes").Get()->SetColor(corner, s_yesUnchosen);
            scene.Get()->fn_803666B4("no").Get()->SetColor(corner, s_noChosen);
        }
    }

    if (m_state == 2) {
        if (m_yes) {
            scene.Get()->fn_803666B4("yes").Get()->ClearTint();
            scene.Get()->fn_803666B4("no").Get()->SetTint(s_noTint);
        } else {
            scene.Get()->fn_803666B4("yes").Get()->SetTint(s_yesTint);
            scene.Get()->fn_803666B4("no").Get()->ClearTint();
        }
    }

    m_project->fn_8036DAD4();
}

void GiGameOver::OnDraw(RednerDrawArgs &args) {
    if (m_project != 0) {
        m_project->Draw();
    }
}
