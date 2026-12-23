/* GiGameOver (class name from RTTI): the game-over screen task and the functions that
 * StageAction::TryAgainAction calls on it. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GiGameOver.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/TGameInfomation.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkTaskManager_8001C4F8.h"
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
    new GiGameOver(UnkTaskManager_8001C4F8::Instance()->GetLayer(3));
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
        TCsdSystem::Instance()->fn_800422A8(m_project, fn_800C02CC(s_projectName));
        m_project->LoadFile(TCsdSystem::Instance()->fn_800423B8(s_projectName, 0));
        m_project->fn_8036D598(0);

        RCPtr<CScene> scene = m_project->GetScene("GameOver");
        if (scene != NULL) {
            if (lbl_8057D6A0.field_0xA8.field_0xA) {
                scene->SetMotion("ContinueOpen");
                m_state = 1;
            } else {
                scene->SetMotion("GameoverOpen");
                m_state = 0;
            }
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }

        scene = m_project->GetScene("Loop");
        if (scene != NULL) {
            scene->SetMotion("Loop");
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
        }
    }

    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(15));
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
        if (scene->IsPaused()) {
            scene->SetMotion("ContinueOpen");
            scene->SetFrame(scene->GetMotionStart("ContinueOpen"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->Resume();
            m_state++;
        }
        break;
    case 1:
        if (scene->IsPaused()) {
            scene->SetMotion("Select");
            scene->SetFrame(scene->GetMotionStart("Select"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
            scene->Resume();
            m_busy = false;
            m_state++;
        }
        break;
    case 2:
        if (m_confirmed) {
            scene->SetMotion("On");
            scene->SetFrame(scene->GetMotionStart("On"));
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->Resume();
            if (m_yes) {
                if (!lbl_8057D6A0.field_0xA8.field_0xA) {
                    fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), 0x2A, -1, -1);
                    if (lbl_8057D6A0.field_0x58.language == LANGUAGE_JAPANESE) {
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
            scene->SetMotion("ContinueOpen");
            scene->SetFrame(scene->GetMotionEnd("ContinueOpen"));
            scene->SetSpeed(-1.0f);
            scene->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            scene->Resume();
            m_state++;
        }
        break;
    case 4:
        if (scene->IsPaused()) {
            Finish();
        }
        break;
    }

    for (int corner = 0; corner < 4; corner++) {
        if (m_yes) {
            scene->fn_803666B4("yes")->SetColor(corner, s_yesChosen);
            scene->fn_803666B4("no")->SetColor(corner, s_noUnchosen);
        } else {
            scene->fn_803666B4("yes")->SetColor(corner, s_yesUnchosen);
            scene->fn_803666B4("no")->SetColor(corner, s_noChosen);
        }
    }

    if (m_state == 2) {
        if (m_yes) {
            scene->fn_803666B4("yes")->ClearTint();
            scene->fn_803666B4("no")->SetTint(s_noTint);
        } else {
            scene->fn_803666B4("yes")->SetTint(s_yesTint);
            scene->fn_803666B4("no")->ClearTint();
        }
    }

    m_project->fn_8036DAD4();
}

void GiGameOver::OnDraw(RednerDrawArgs &args) {
    if (m_project != 0) {
        m_project->Draw();
    }
}
