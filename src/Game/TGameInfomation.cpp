/* TGameInfomation (class name from RTTI, with Task as its only base). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/TGameInfomation.h"

#include "Game/GiHPGaugeEnemy.h"
#include "Game/GiMissionTarget.h"
#include "Game/Mission.h"
#include "Game/TGiCommandWindow.h"
#include "Game/TGiHPGaugeBoss.h"
#include "Game/TGiHdGage.h"
#include "Game/TGiHissatu.h"
#include "Game/TGiPause.h"
#include "Game/TGiRingChallenge.h"
#include "Game/TGiScoreDisplay.h"
#include "Game/Task.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/RsFramework.h"
#include "Game/GameState.h"
#include "Game/ItemIcon.h"
#include "Game/MissionManager.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/UnkObject_80014534.h"
#include "Game/TaskManager.h"
#include "boost/weak_ptr.hpp"
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>

extern "C" {
/* Singleton TGameInfomation task pointer (name inferred; USA 0x805EE688). */
TGameInfomation *g_gameInfomation;
/* Shared "number.txd" texture dictionary loaded by TGameInfomation (USA 0x805EE68C). */
RwTexDictionary *lbl_805EE68C;
/* Read at 0x80202BDC, by ResultTask (purpose unknown; placeholder name; USA 0x805EE690). */
u32 g_gameInfomationUnk_805EE690;
/* Active TGiPause child task pointer (name inferred; USA 0x805EE694). */
TGiPause *g_giPause;
}

static char lbl_8057A810[0x40];

TGameInfomation::TGameInfomation(Task *parent) : Task(parent) {
    m_name = "TGameInfomation";
    SetUpdateWhilePaused();
    g_giPause = 0;

    if (!g_gameState.currentStage.isEvent) {
        if (lbl_805EE68C == 0) {
            lbl_805EE68C = fn_80039650(UnkObjectSingleton_80014534::Instance(), "number.txd");
        }

        if (!g_gameState.currentStage.isTwoPlayer) {
            new TGiHdGage(this);
            new TGiHissatu(this);
            if (g_gameState.currentStage.isBoss) {
                new TGiHPGaugeBoss(this);
            }

            MissionManager *manager = MissionManager::Instance();
            boost::weak_ptr<Mission::Mission> heroMission =
                fn_800740E4(manager, Mission::Type::Hero);
            boost::weak_ptr<Mission::Mission> darkMission =
                fn_800740E4(manager, Mission::Type::Dark);
            if (!heroMission.expired()) {
                GiMissionTarget::LoadModel(Mission::Type::Hero);
            }
            if (!darkMission.expired()) {
                GiMissionTarget::LoadModel(Mission::Type::Dark);
            }
        }

        new TGiCommandWindow(this);
        new TGiScoreDisplay(this);
        fn_800BECF8();
        ItemIcon::ManagerSingleton::Instance()->Initialize();
        g_giPause = new TGiPause(this);
        new TGiRingChallenge(this);
    }
}

TGameInfomation::~TGameInfomation() {
    GiMissionTarget::UnloadModels();
    fn_800BECB0();
    if (lbl_805EE68C != 0) {
        RasterCacheDestroyTexDictionary(lbl_805EE68C);
        lbl_805EE68C = 0;
    }
}

extern "C" void fn_800C03AC(void) {
    if (g_gameInfomation == 0) {
        g_gameInfomation =
            new TGameInfomation(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene));
    }
}

extern "C" void fn_800C0388(void) {
    if (g_gameInfomation != 0) {
        g_gameInfomation->Finish();
        g_gameInfomation = 0;
    }
}

extern "C" bool fn_800C0358(void) {
    if (g_giPause != 0) {
        g_giPause->Finish();
        g_giPause = 0;
        return true;
    }
    return false;
}

extern "C" const char *fn_800C02CC(const char *name) {
    std::sprintf(lbl_8057A810, "%s%s.txd", name,
                 g_languageSuffixes[g_gameState.languageSettings.language]);
    char *copy = RsPathnameCreate(lbl_8057A810);
    std::strcpy(lbl_8057A810, copy);
    RsPathnameDestroy(copy);
    return lbl_8057A810;
}
