/* StageRouteDisplay (file name inferred from the class name). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/StageRouteDisplay.h"
#include "Game/CSD/csdm.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/Common/NowLoading.h"
#include "Game/GameInfo/TGameInfomation.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/System/Fade.h"
#include "Game/System/TCsdSystem.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <cstdio>

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;
using SonicteamUSA::System::Fade::FadeManager;

StageRouteDisplay::StageRouteDisplay(s32 stageNumber)
    : StageBase::Base(StageBase::Kind::RouteDisplay), m_project(0) {
    //! @bug The constructor leaves m_elapsedTime uninitialized (no +0x14 store in USA (GUPE8P)
    //! 0x80352448, Japan (GUPJ8P) 0x80352A24, or PAL (GUPP8P) 0x80353250), and Update reads
    //! and adds g_gameState.frameTime.play.time to it before STATE_FADE_IN resets it to 0.0f.
    //! Portable builds initialize m_elapsedTime to 0.0f.
#ifndef SHADOW_MATCHING
    m_elapsedTime = 0.0f;
#endif
    if (stageNumber >= 700) {
        return;
    }
    stageNumber = (stageNumber % 100) / 10;
    if (stageNumber != 0) {
        return;
    }

    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteFront));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&StageRouteDisplay::Draw, this, _1));

    m_project = new CProject();
    TCsdSystem::Instance()->LoadTexDictionary(m_project,
                                              GetLocalizedTxdFileName("CsdFiles/RouteDisplay"));
    m_project->LoadFile(TCsdSystem::Instance()->GetProjectFileName("CsdFiles/RouteDisplay", false));
    m_project->CreateScenes(0);

    RCPtr<CScene> scene;
    scene = m_project->GetScene("IconsBG");
    scene->SetMotion("Open");
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->SetSpeed(0.0f);

    scene = m_project->GetScene("Pics");
    scene->SetMotion("Open");
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->SetSpeed(0.0f);

    scene = m_project->GetScene("Arrows");
    scene->SetMotion("Open");
    scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    scene->SetSpeed(0.0f);

    const char *stageNames[22] = {
        "0100", "0200", "0201", "0202", "0300", "0301", "0302", "0400", "0401", "0402", "0403",
        "0404", "0500", "0501", "0502", "0503", "0504", "0600", "0601", "0602", "0603", "0604",
    };
    const char *arrowNames[45] = {
        "line100-200", "line100-201", "line100-202", "line200-300", "line200-301", "line201-300",
        "line201-301", "line201-302", "line202-301", "line202-302", "line300-400", "line300-401",
        "line300-402", "line301-401", "line301-402", "line301-403", "line302-402", "line302-403",
        "line302-404", "line400-500", "line400-501", "line401-500", "line401-501", "line401-502",
        "line402-501", "line402-502", "line402-503", "line403-502", "line403-503", "line403-504",
        "line404-503", "line404-504", "line500-600", "line500-601", "line501-600", "line501-601",
        "line501-602", "line502-601", "line502-602", "line502-603", "line503-602", "line503-603",
        "line503-604", "line504-603", "line504-604",
    };

    RCPtr<CNode> node;
    char name[16];

    scene = m_project->GetScene("Pics");
    for (int i = 0; i < 22; i++) {
        std::sprintf(name, "pic%s", stageNames[i]);
        node = scene->GetNode(name);
        node->SetHidden(1);
    }
    node = scene->GetNode("cursor");
    node->SetHidden(1);

    scene = m_project->GetScene("Arrows");
    for (int i = 0; i < 45; i++) {
        node = scene->GetNode(arrowNames[i]);
        node->SetHidden(1);
    }

    int i = 0;
    s32 curStageNumber;
    s32 prevStageNumber = 0;
    SaveData *save = SaveData::Instance();
    while (i <= save->m_current.game.progress.clearedStageCount) {
        Stage::Id stage = save->m_current.game.progress.route[i];
        curStageNumber = StageInfoTable::Instance()->GetRecord(stage)->stageNumber;
        scene = m_project->GetScene("Pics");
        std::sprintf(name, "pic%04d", curStageNumber);
        node = scene->GetNode(name);
        if (!node) {
            i++;
            continue;
        }
        if (i < save->m_current.game.progress.clearedStageCount) {
            node->SetHidden(0);
        } else {
            RCPtr<CNode> cursor(scene->GetNode("cursor"));
            cursor->SetTranslation(node->GetTranslation());
        }
        if (i != 0) {
            scene = m_project->GetScene("Arrows");
            std::sprintf(name, "line%03d-%03d", prevStageNumber, curStageNumber);
            node = scene->GetNode(name);
            if (node) {
                node->SetHidden(0);
            }
        }
        prevStageNumber = curStageNumber;
        i++;
    }

    NowLoading::Hide();
    FadeIn(TRUE, 0.0f);
    m_state = STATE_FADE_IN;
}

StageRouteDisplay::~StageRouteDisplay() {
    if (m_project) {
        delete m_project;
    }
}

StageBase::EndMode::Id StageRouteDisplay::Update() {
    if (!m_project) {
        return StageBase::EndMode::Exit;
    }
    m_project->Update();
    m_elapsedTime += g_gameState.frameTime.play.time;
    RCPtr<CScene> scene;
    switch (m_state) {
    case STATE_FADE_IN:
        if (GetFadeState() == FadeManager::STATE_CLEAR) {
            scene = m_project->GetScene("IconsBG");
            scene->SetSpeed(1.0f);
            scene = m_project->GetScene("Pics");
            scene->SetSpeed(1.0f);
            scene = m_project->GetScene("Arrows");
            scene->SetSpeed(1.0f);
            m_elapsedTime = 0.0f;
            m_state = STATE_PLAYING;
        }
        break;

    case STATE_PLAYING:
        scene = m_project->GetScene("Pics");
        if (m_elapsedTime > 2.0f) {
            scene->GetNode("cursor")->SetHidden(0);
        }
        if (scene->IsPaused()) {
            scene = m_project->GetScene("IconsBG");
            if (scene->IsPaused()) {
                scene = m_project->GetScene("Arrows");
                if (scene->IsPaused()) {
                    FadeOut(FALSE, TRUE, 1.0f);
                    m_state = STATE_FADE_OUT;
                }
            }
        }
        break;

    case STATE_FADE_OUT:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            if (m_project) {
                delete m_project;
                m_project = 0;
            }
            return StageBase::EndMode::Exit;
        }
        break;
    }
    return StageBase::EndMode::Running;
}

void StageRouteDisplay::Draw(RednerDrawArgs & /* args */) {
    if (m_project) {
        m_project->Draw();
    }
}
