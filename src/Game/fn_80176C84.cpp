#include "Game/HandleUser.h"
#include "Game/PlayerManage.h"
#include "Game/PlayerShadow.h"
#include "Game/TStageInitalizeTask.h"
#include "Game/TStageKeyNoInput.h"
#include "Game/Task.h"
#include "Game/PlayerUtility.h"
#include "Game/NowLoading.h"
#include "Game/GameState.h"
#include "Game/StageActionManager.h"
#include "Game/StageManager.h"
#include "Game/StageStatus.h"
/* Matching workaround: nothing in this file uses the next two headers. The first copies of the
 * instance pointers of UnkManager_80178678 and UnkObject_80208D4C (USA (GUPE8P) 0x805EF310 and
 * 0x805EF314) stand between the .sbss of Game/StageAction.cpp and that of Game/StageManager.cpp.
 * This file and Game/StageInfoTable.cpp, the table of the stages, are linked there, so one of them
 * includes both classes (see Game/Singleton.h). That it is this one is inferred. Revisit if
 * something shows which file it is. The compiler emits these pointers in reverse order of the
 * classes' declarations, so StageTitleTask.h, which declares UnkObject_80208D4C, comes first. */
#include "Game/StageTitleTask.h"
#include "Game/UnkManager_80178678.h"
#include "Game/TBGReadManager.h"
#include "Game/TBlockManage.h"
#include "Game/UnkObject_80051734.h"
#include "Game/StageInfoTable.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "layout_check.h"

extern "C" {
/* External helper (signature inferred from call site). */
}

extern s32 lbl_805EFC20;

/* Matching workaround: nothing uses these two vectors. The file's static initialiser is empty
 * (0x801773A8), so it defines objects whose constructor does nothing; the linker removed the
 * objects and kept the initialiser. The E3 2005 prototype (G9SJ8P) still has 0x18 bytes that
 * nothing refers to at the start of this file's .bss (0x8049B6C8), the size of two vectors. Revisit
 * if a build that uses them turns up. */
static Vector3 s_unusedVector0;
static Vector3 s_unusedVector1;

const char *lbl_805E6970 = "TStageInitalizeTask";

/* Defined below; declared in Game/PlayerManage.h. */

TStageInitalizeTask::~TStageInitalizeTask() {}

TStageInitalizeTask::TStageInitalizeTask(Task *parent, u32 pendingMask) : Task(parent) {
    m_name = lbl_805E6970;
    m_pendingMask = pendingMask;
    m_blockTriggered = 0;
    m_waitFrames = 0;
    m_countdown = 0x1E;
    g_gameState.currentStage.SetStopped(true);
    SetUpdateWhilePaused();
}

void TStageInitalizeTask::Update(float dt) {
    (void)dt;
    m_countdown--;
    if (m_countdown == 0) {
        TBGReadManager::SetPaused(false);
    }
    if (m_blockTriggered == 0 && (m_pendingMask & 3) != 0) {
        if (TBlockManage::s_instances[0] != 0) {
            m_startPos = StageStatus::Instance()->m_savePoints.GetCurrentPosition(0);
            TBlockManage::s_instances[0]->SetPosition(&m_startPos);
            TBlockManage::s_instances[0]->ForceUpdate();
            m_blockTriggered = 1;
        } else {
            return;
        }
    }
    if ((m_pendingMask & 1) != 0) {
        if (fn_80176FE8(true)) {
            m_pendingMask &= ~1U;
        }
    }
    if ((m_pendingMask & 2) != 0) {
        if (fn_80176FE8(false)) {
            m_pendingMask &= ~2U;
        }
    }
    if (m_pendingMask == 0) {
        m_waitFrames++;
        if (m_waitFrames >= 3) {
            StageManager *stageMgr = GetStageManager();
            if (stageMgr != 0) {
                stageMgr->m_isInitialized = true;
                NowLoading::Hide();
                PlayerManager::Instance()->HidePlayers();
                PlayerManager::Instance()->ShowPlayers();
            }
            lbl_805EFC20 = 1;
            Finish();
        }
    }
}

/* Polls block readiness and, when ready, optionally spawns players and updates the block target
 * position. Native input requirements on the ready path:
 * - When spawnPlayers is true, FindRecord must return a non-null stage record for
 *   g_gameState.currentStage.stageId (dereferenced immediately without a null check).
 * - On the ready path in every region, TBlockManage::s_instances[0] must hold a live object:
 *   TBlockManage::SetPosition stores through its first argument without a null check, and in USA
 *   (GUPE8P) the readiness check tests the handle-derived TBlockManage pointer rather than
 *   TBlockManage::s_instances[0]. */
bool TStageInitalizeTask::fn_80176FE8(bool spawnPlayers) {
#if defined(VERSION_GUPE8P)
    UnkHandle_80039ED4 handle = TBlockManage::GetHandle(0);
    TBlockManage *blockManager = dynamic_cast<TBlockManage *>(fn_80045A98(handle));
#else
    TBlockManage *blockManager = TBlockManage::s_instances[0];
#endif
    if (blockManager != 0 && blockManager->m_loaded != 0 &&
        (blockManager->m_loading | (blockManager->m_waitFrames != 0)) == 0) {
        if (spawnPlayers == true) {
            const StageInfo *record =
                StageInfoTable::Instance()->FindRecord(g_gameState.currentStage.stageId);
            if ((record->flags & StageInfo::FLAG_TWO_PLAYER) == 0) {
                Player::Shadow::Spawn(CHARACTER_SHADOW, 0, 0);
            } else {
                UnkCharacterId char0 = g_gameState.sequence.characters[0];
                UnkCharacterId char1 = g_gameState.sequence.characters[1];
                if (char0 > CHARACTER_2P_CANNON_GREEN || char0 < CHARACTER_SHADOW) {
                    char0 = CHARACTER_SHADOW;
                }
                if (char1 > CHARACTER_2P_CANNON_GREEN || char1 < CHARACTER_SHADOW) {
                    char1 = CHARACTER_SHADOW;
                }
                Player::Shadow::Spawn(char0, 0, 0);
                Player::Shadow::Spawn(char1, 1, 1);
            }
            fn_80176E84(spawnPlayers);
        }
        const StageInfo *current = StageInfoTable::Instance()->FindRecord(-1);
        if (current != 0 && (current->flags & StageInfo::FLAG_LAST_BOSS) != 0) {
            ChangePlayerToSuper(g_player1Id);
        }
        TBlockManage::s_instances[0]->SetPosition(0);
        return true;
    }
    return false;
}

extern "C" void fn_80176E84(bool useOffset) {
    StageStatus *stageStatus = StageStatus::Instance();
    if (GetStageManager()->m_isEventOnly || g_gameState.sequence.isFlashback) {
        Vector3 pos(-100000.0f, -100000.0f, -100000.0f);
        WarpPlayer(g_player1Id, pos, stageStatus->m_savePoints.GetCurrentRotation(g_player1Id));
    } else if (useOffset == true) {
        WarpPlayer(g_player1Id, stageStatus->m_savePoints.GetCurrentPosition(g_player1Id),
                   stageStatus->m_savePoints.GetCurrentRotation(g_player1Id));

        const Vector3 &pos1 =
            stageStatus->m_savePoints.GetCurrentPosition(g_player2Id) + Vector3(10.0f, 0.0f, 0.0f);
        WarpPlayer(g_player2Id, pos1, stageStatus->m_savePoints.GetCurrentRotation(g_player2Id));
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
    m_delayFrames = 0x3C;
    SetUpdateWhilePaused();
}

void TStageKeyNoInput::Update(float dt) {
    if (NowLoading::IsShown() != 0) {
        return;
    }
    if (m_delayFrames == 0) {
        if ((UnkObjectSingleton_80051734::Instance()->GetElement(4).held & 1) != 1 &&
            (UnkObjectSingleton_80051734::Instance()->GetElement(4).held & 2) != 2 &&
            (UnkObjectSingleton_80051734::Instance()->GetElement(4).held & 8) != 8 &&
            (UnkObjectSingleton_80051734::Instance()->GetElement(4).held & 0x10) != 0x10 &&
            0.0f == UnkObjectSingleton_80051734::Instance()->GetElement(4).stick.x &&
            0.0f == UnkObjectSingleton_80051734::Instance()->GetElement(4).stick.y) {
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
