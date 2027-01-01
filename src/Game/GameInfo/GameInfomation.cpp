/* TGameInfomation (class name from RTTI, with Task as its only base): the parent of the in-game
 * display's tasks. File name inferred from the class, without its T (see VehicleCar.cpp).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/GameInfo/GameInfomation.h"

#include "Game/GameInfo/GiHPGaugeEnemy.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Mission/Mission.h"
#include "Game/GameInfo/GiCommandWindow.h"
#include "Game/GameInfo/GiHPGaugeBoss.h"
#include "Game/GameInfo/GiHdGage.h"
#include "Game/GameInfo/GiHissatu.h"
#include "Game/GameInfo/GiPause.h"
#include "Game/GameInfo/GiRingChallenge.h"
#include "Game/GameInfo/GiScoreDisplay.h"
#include "Game/System/Task.h"
#include "Game/System/RsFramework.h"
#include "Game/GameState/GameState.h"
#include "Game/GameInfo/ItemIcon.h"
#include "Game/Mission/MissionManager.h"
#include "Game/System/RasterCache.h"
#include "Game/System/TextureManager.h"
#include "Game/Common/TaskManager.h"
#include "boost/weak_ptr.hpp"
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>

/* The task that Create made (name inferred). */
static TGameInfomation *s_gameInfomation;
RwTexDictionary *g_numberTexDictionary;
ResultLayoutIndex g_resultLayoutIndex;
/* The pause screen's task (name inferred). */
static TGiPause *s_giPause;

TGameInfomation::TGameInfomation(Task *parent) : Task(parent) {
    m_name = "TGameInfomation";
    SetUpdateWhilePaused();
    s_giPause = 0;

    if (!g_gameState.currentStage.isEvent) {
        if (!g_numberTexDictionary) {
            g_numberTexDictionary =
                TextureManagerSingleton::Instance()->LoadTexDictionaryFile("number.txd");
        }

        if (!g_gameState.currentStage.isTwoPlayer) {
            new TGiHdGage(this);
            new TGiHissatu(this);
            if (g_gameState.currentStage.isBoss) {
                new TGiHPGaugeBoss(this);
            }

            MissionManager *manager = MissionManager::Instance();
            boost::weak_ptr<Mission::Mission> heroMission =
                manager->GetMission(Mission::Type::Hero);
            boost::weak_ptr<Mission::Mission> darkMission =
                manager->GetMission(Mission::Type::Dark);
            if (!heroMission.expired()) {
                GiMissionTarget::LoadModel(Mission::Type::Hero);
            }
            if (!darkMission.expired()) {
                GiMissionTarget::LoadModel(Mission::Type::Dark);
            }
        }

        new TGiCommandWindow(this);
        new TGiScoreDisplay(this);
        GiHPGaugeEnemy::LoadProject();
        ItemIcon::ManagerSingleton::Instance()->Initialize();
        s_giPause = new TGiPause(this);
        new TGiRingChallenge(this);
    }
}

TGameInfomation::~TGameInfomation() {
    GiMissionTarget::UnloadModels();
    GiHPGaugeEnemy::ReleaseProject();
    if (g_numberTexDictionary) {
        RasterCacheDestroyTexDictionary(g_numberTexDictionary);
        g_numberTexDictionary = 0;
    }
}

void TGameInfomation::Create() {
    if (!s_gameInfomation) {
        s_gameInfomation =
            new TGameInfomation(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene));
    }
}

void TGameInfomation::Close() {
    if (s_gameInfomation) {
        s_gameInfomation->Finish();
        s_gameInfomation = 0;
    }
}

bool TGameInfomation::ClosePause() {
    if (s_giPause) {
        s_giPause->Finish();
        s_giPause = 0;
        return true;
    }
    return false;
}

/* The buffer of GetLocalizedTxdFileName (name inferred). */
static char s_txdFileName[0x40];

const char *GetLocalizedTxdFileName(const char *name) {
    std::sprintf(s_txdFileName, "%s%s.txd", name,
                 g_languageSuffixes[g_gameState.languageSettings.language]);
    char *copy = RsPathnameCreate(s_txdFileName);
    std::strcpy(s_txdFileName, copy);
    RsPathnameDestroy(copy);
    return s_txdFileName;
}
