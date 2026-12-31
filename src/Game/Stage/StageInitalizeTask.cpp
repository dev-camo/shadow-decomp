/* The task that sets a stage up and the one that ends it when nobody plays. The file name is
 * inferred from the first class. It has no T because the files around it are linked in alphabetical
 * order, in the North American Xbox release too: StageAction.cpp (0x16DB80), StageInfoTable.cpp
 * (0x16F520), this file (0x16F5B0) and StageManager.cpp (0x16FCE0). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/System/HandleUser.h"
#include "Game/Player/PlayerManage.h"
#include "Game/Player/PlayerShadow.h"
#include "Game/Stage/StageInitalizeTask.h"
#include "Game/System/Task.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Common/NowLoading.h"
#include "Game/GameState/GameState.h"
#include "Game/Event/StageAction.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/Status/StageStatus.h"
/* Matching workaround: nothing in this file uses the next two headers. The first copies of the
 * instance pointers of StageTriggerEvent and StageTitleManager (USA (GUPE8P) 0x805EF310 and
 * 0x805EF314) stand between the .sbss of StageAction.cpp and that of StageManager.cpp.
 * This file and StageInfoTable.cpp, the table of the stages, are linked there, so one of them
 * includes both classes (see Singleton.h). That it is this one is inferred. Revisit if
 * something shows which file it is. The compiler emits these pointers in reverse order of the
 * classes' declarations, so StageTitleTask.h, which declares StageTitleManager, comes first. */
#include "Game/GameInfo/StageTitleTask.h"
#include "Game/Stage/StageTriggerEvent.h"
#include "Game/System/TBGReadManager.h"
#include "Game/System/TBlockManage.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "layout_check.h"

using Sonicteam::System::Peripheral::PadState;

/* Matching workaround: nothing uses these two vectors. The file's static initialiser is empty
 * (0x801773A8), so it defines objects whose constructor does nothing; the linker removed the
 * objects and kept the initialiser. The E3 2005 prototype (G9SJ8P) still has 0x18 bytes that
 * nothing refers to at the start of this file's .bss (0x8049B6C8), the size of two vectors. Revisit
 * if a build that uses them turns up. */
static Vector3 s_unusedVector0;
static Vector3 s_unusedVector1;

const char *TStageInitalizeTask::s_name = "TStageInitalizeTask";

TStageInitalizeTask::~TStageInitalizeTask() {}

TStageInitalizeTask::TStageInitalizeTask(Task *parent, u32 pendingSteps) : Task(parent) {
    m_name = s_name;
    m_pendingSteps = pendingSteps;
    m_blocksRequested = false;
    m_waitFrames = 0;
    m_countdown = 30;
    g_gameState.currentStage.SetStopped(true);
    SetUpdateWhilePaused();
}

void TStageInitalizeTask::Update(float dt) {
    m_countdown--;
    if (m_countdown == 0) {
        TBGReadManager::SetPaused(false);
    }
    if (!m_blocksRequested && (m_pendingSteps & (STEP_SPAWN_PLAYERS | STEP_KEEP_PLAYERS)) != 0) {
        if (TBlockManage::s_instances[0]) {
            m_startPosition = StageStatus::Instance()->m_savePoints.GetCurrentPosition(0);
            TBlockManage::s_instances[0]->SetPosition(&m_startPosition);
            TBlockManage::s_instances[0]->ForceUpdate();
            m_blocksRequested = true;
        } else {
            return;
        }
    }
    if ((m_pendingSteps & STEP_SPAWN_PLAYERS) != 0) {
        if (SetupPlayers(true)) {
            m_pendingSteps &= ~STEP_SPAWN_PLAYERS;
        }
    }
    if ((m_pendingSteps & STEP_KEEP_PLAYERS) != 0) {
        if (SetupPlayers(false)) {
            m_pendingSteps &= ~STEP_KEEP_PLAYERS;
        }
    }
    if (m_pendingSteps == 0) {
        m_waitFrames++;
        if (m_waitFrames >= 3) {
            StageManager *stageManager = GetStageManager();
            if (stageManager) {
                stageManager->m_isInitialized = true;
                NowLoading::Hide();
                PlayerManager::Instance()->HidePlayers();
                PlayerManager::Instance()->ShowPlayers();
            }
            StageAction::InitAction::s_state = StageAction::InitAction::STATE_READY;
            Finish();
        }
    }
}

/* The function does not check what it uses: with spawnPlayers the stage must have a record in the
 * table of the stages, and slot 0 must have a live block manager once the blocks are loaded. In USA
 * (GUPE8P) it looks the manager up by its handle first, which gives null when the manager is
 * gone. */
bool TStageInitalizeTask::SetupPlayers(bool spawnPlayers) {
#if defined(VERSION_GUPE8P)
    Handle handle = TBlockManage::GetSlotHandle(0);
    TBlockManage *blockManager = dynamic_cast<TBlockManage *>(FindHandleUser(handle));
#else
    TBlockManage *blockManager = TBlockManage::s_instances[0];
#endif
    if (blockManager && blockManager->m_loaded != 0 &&
        (blockManager->m_loading | (blockManager->m_waitFrames != 0)) == 0) {
        if (spawnPlayers == true) {
            const StageInfo *record =
                StageInfoTable::Instance()->FindRecord(g_gameState.currentStage.stageNumber);
            if ((record->flags & StageInfo::FLAG_TWO_PLAYER) == 0) {
                Player::Shadow::Spawn(CHARACTER_SHADOW, 0, 0);
            } else {
                CharacterId character1 = g_gameState.sequence.characters[0];
                CharacterId character2 = g_gameState.sequence.characters[1];
                if (character1 > CHARACTER_2P_CANNON_GREEN || character1 < CHARACTER_SHADOW) {
                    character1 = CHARACTER_SHADOW;
                }
                if (character2 > CHARACTER_2P_CANNON_GREEN || character2 < CHARACTER_SHADOW) {
                    character2 = CHARACTER_SHADOW;
                }
                Player::Shadow::Spawn(character1, 0, 0);
                Player::Shadow::Spawn(character2, 1, 1);
            }
            PlacePlayers(spawnPlayers);
        }
        const StageInfo *current = StageInfoTable::Instance()->FindRecord(-1);
        if (current && (current->flags & StageInfo::FLAG_LAST_BOSS) != 0) {
            ChangePlayerToSuper(g_player1Id);
        }
        TBlockManage::s_instances[0]->SetPosition(0);
        return true;
    }
    return false;
}

void PlacePlayers(bool useOffset) {
    StageStatus *stageStatus = StageStatus::Instance();
    if (GetStageManager()->m_isEventOnly || g_gameState.sequence.isFlashback) {
        Vector3 farAway(-100000.0f, -100000.0f, -100000.0f);
        WarpPlayer(g_player1Id, farAway, stageStatus->m_savePoints.GetCurrentRotation(g_player1Id));
    } else if (useOffset == true) {
        WarpPlayer(g_player1Id, stageStatus->m_savePoints.GetCurrentPosition(g_player1Id),
                   stageStatus->m_savePoints.GetCurrentRotation(g_player1Id));

        const Vector3 &besideStart =
            stageStatus->m_savePoints.GetCurrentPosition(g_player2Id) + Vector3(10.0f, 0.0f, 0.0f);
        WarpPlayer(g_player2Id, besideStart,
                   stageStatus->m_savePoints.GetCurrentRotation(g_player2Id));
    } else {
        WarpPlayer(g_player1Id, stageStatus->m_savePoints.GetCurrentPosition(g_player1Id),
                   stageStatus->m_savePoints.GetCurrentRotation(g_player1Id));
        WarpPlayer(g_player2Id, stageStatus->m_savePoints.GetCurrentPosition(g_player2Id),
                   stageStatus->m_savePoints.GetCurrentRotation(g_player2Id));
    }
}

TStageKeyNoInput::TStageKeyNoInput(Task *parent, float timeout) : Task(parent) {
    m_name = "TStageKeyNoInput";
    m_timeout = timeout;
    m_elapsed = 0.0f;
    m_delayFrames = 60;
    SetUpdateWhilePaused();
}

void TStageKeyNoInput::Update(float dt) {
    if (NowLoading::IsShown() != 0) {
        return;
    }
    if (m_delayFrames == 0) {
        if (!GamePeripheralSingleton::Instance()->IsHeld(4, PadState::BUTTON_A) &&
            !GamePeripheralSingleton::Instance()->IsHeld(4, PadState::BUTTON_B) &&
            !GamePeripheralSingleton::Instance()->IsHeld(4, PadState::BUTTON_X) &&
            !GamePeripheralSingleton::Instance()->IsHeld(4, PadState::BUTTON_Y) &&
            0.0f == GamePeripheralSingleton::Instance()->GetStickX(4) &&
            0.0f == GamePeripheralSingleton::Instance()->GetStickY(4)) {
            m_elapsed += dt;
            if (m_elapsed >= m_timeout) {
                StageActionManager *manager = StageActionManager::Instance();
                manager->m_endMode = StageBase::EndMode::Exit;
                StageActionManager::Instance()->ChangeEntry(StageAction::End, false);
                Finish();
            }
        } else {
            m_elapsed = 0.0f;
        }
    } else {
        m_delayFrames--;
    }
}

TStageKeyNoInput::~TStageKeyNoInput() {}
