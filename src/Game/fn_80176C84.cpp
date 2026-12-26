#include "Game/HandleUser.h"
#include "Game/PlayerManage.h"
#include "Game/PlayerShadow.h"
#include "Game/TStageInitalizeTask.h"
#include "Game/TStageKeyNoInput.h"
#include "Game/Task.h"
#include "Game/fn_800B8000.h"
#include "Game/NowLoading.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80074470.h"
#include "Game/StageStatus.h"
/* Matching workaround: nothing in this file uses the next two headers. The first copies of the
 * instance pointers of UnkManager_80178678 and UnkObject_80208D4C (USA (GUPE8P) 0x805EF310 and
 * 0x805EF314) stand between the .sbss of Game/StageAction.cpp and that of Game/StageManager.cpp.
 * This file and Game/fn_80176BE4.cpp, the table of the stages, are linked there, so one of them
 * includes both classes (see Game/Singleton.h). That it is this one is inferred. Revisit if
 * something shows which file it is. The compiler emits these pointers in reverse order of the
 * classes' declarations, so StageTitleTask.h, which declares UnkObject_80208D4C, comes first. */
#include "Game/StageTitleTask.h"
#include "Game/UnkManager_80178678.h"
#include "Game/TBGReadManager.h"
#include "Game/TBlockManage.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include "layout_check.h"

extern "C" {
/* External helper (signature inferred from call site). */
void fn_800B7E44(s32 playerId);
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
            StageManager *stageMgr = fn_80177D14();
            if (stageMgr != 0) {
                stageMgr->field_0x14 = 1;
                NowLoading::Hide();
                fn_800A8D9C(UnkManager_80074194::Instance());
                fn_800A8DFC(UnkManager_80074194::Instance());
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
            const UnkRecord_80176C3C *record =
                UnkObject_800B74B4::Instance()->FindRecord(g_gameState.currentStage.stageId);
            if ((record->field_0x8 & 4) == 0) {
                fn_800AD298(CHARACTER_SHADOW, 0, 0);
            } else {
                UnkCharacterId char0 = g_gameState.sequence.characters[0];
                UnkCharacterId char1 = g_gameState.sequence.characters[1];
                if (char0 > CHARACTER_2P_CANNON_GREEN || char0 < CHARACTER_SHADOW) {
                    char0 = CHARACTER_SHADOW;
                }
                if (char1 > CHARACTER_2P_CANNON_GREEN || char1 < CHARACTER_SHADOW) {
                    char1 = CHARACTER_SHADOW;
                }
                fn_800AD298(char0, 0, 0);
                fn_800AD298(char1, 1, 1);
            }
            fn_80176E84(spawnPlayers);
        }
        const UnkRecord_80176C3C *current = UnkObject_800B74B4::Instance()->FindRecord(-1);
        if (current != 0 && (current->field_0x8 & 8) != 0) {
            fn_800B7E44(lbl_805EE588);
        }
        TBlockManage::s_instances[0]->SetPosition(0);
        return true;
    }
    return false;
}

extern "C" void fn_80176E84(bool useOffset) {
    StageStatus *stageStatus = StageStatus::Instance();
    if (fn_80177D14()->field_0x29 != 0 || g_gameState.sequence.isFlashback) {
        Vector3 pos(-100000.0f, -100000.0f, -100000.0f);
        fn_800B7F88(lbl_805EE588, pos, stageStatus->m_savePoints.GetCurrentRotation(lbl_805EE588));
    } else if (useOffset == true) {
        fn_800B7F88(lbl_805EE588, stageStatus->m_savePoints.GetCurrentPosition(lbl_805EE588),
                    stageStatus->m_savePoints.GetCurrentRotation(lbl_805EE588));

        const Vector3 &pos1 =
            stageStatus->m_savePoints.GetCurrentPosition(lbl_805E4968) + Vector3(10.0f, 0.0f, 0.0f);
        fn_800B7F88(lbl_805E4968, pos1, stageStatus->m_savePoints.GetCurrentRotation(lbl_805E4968));
    } else {
        fn_800B7F88(lbl_805EE588, stageStatus->m_savePoints.GetCurrentPosition(lbl_805EE588),
                    stageStatus->m_savePoints.GetCurrentRotation(lbl_805EE588));
        fn_800B7F88(lbl_805E4968, stageStatus->m_savePoints.GetCurrentPosition(lbl_805E4968),
                    stageStatus->m_savePoints.GetCurrentRotation(lbl_805E4968));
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
        if ((UnkObjectSingleton_80051734::Instance()->GetElement(4).flags & 1) != 1 &&
            (UnkObjectSingleton_80051734::Instance()->GetElement(4).flags & 2) != 2 &&
            (UnkObjectSingleton_80051734::Instance()->GetElement(4).flags & 8) != 8 &&
            (UnkObjectSingleton_80051734::Instance()->GetElement(4).flags & 0x10) != 0x10 &&
            0.0f == UnkObjectSingleton_80051734::Instance()->GetElement(4).field_0x10.x &&
            0.0f == UnkObjectSingleton_80051734::Instance()->GetElement(4).field_0x10.y) {
            m_elapsed += dt;
            if (m_elapsed >= m_timeout) {
                UnkManager_80074470 *manager = UnkManager_80074470::Instance();
                manager->field_0x10 = 2;
                UnkManager_80074470::Instance()->fn_80175EEC(StageAction::End, false);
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
