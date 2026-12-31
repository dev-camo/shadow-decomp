/* ShootingGame::ManagerTask (class name from RTTI) and the shooting game table that it owns: one
 * entry per gadget "Id", shared by the balloon generators (PARK_BALLOON) and the score gadget
 * (SHOOTING_PANEL). File name inferred from the class. Method names marked "(name inferred)" in
 * the header are not original. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Gadget/Circus/ShootingGameManagerTask.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Common/DebugMissionClearCollision.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Gadget/Circus/Gong.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/shared_ptr.hpp"

using Gong::CSD::GongCSD;
using ShootingGame::GameEntry;
using ShootingGame::GameTable;
using ShootingGame::ManagerTask;

GameTable::GameTable() {
    Clear();
}

void GameTable::AddCount(int id, int delta) {
    if (0 <= id && id < kGameEntryCount) {
        m_entries[id].m_count += delta;

        if (delta <= 0) {
            AudioManager::Instance()->Play(SE_Z4060_RINGMINUS, 0, 0);
        }
    }
}

s32 GameTable::GetCount(int id) const {
    if (0 <= id && id < kGameEntryCount) {
        return m_entries[id].m_count;
    }

    return 0;
}

void GameTable::Start(int id) {
    if (0 <= id && id < kGameEntryCount) {
        m_entries[id].m_count = 0;
        m_entries[id].m_state = GameEntry::STATE_STARTED;
        m_entries[id].m_flags.Clear();
        AudioManager::Instance()->Play(SE_Z4054_FANFARE1, 0, 0);
    }
}

void GameTable::Finish(int id, boost::weak_ptr<CharInfo> player) {
    if (0 <= id && id < kGameEntryCount) {
        m_entries[id].m_state = GameEntry::STATE_FINISHED;

        if (!m_entries[id].m_flags.Test(GameEntry::FLAG_FINISHED)) {
            if (!player.expired()) {
                if (boost::shared_ptr<CharInfo> character = player.lock()) {
                    int count = m_entries[id].m_count;
                    GongCSD::Motion motion = GongCSD::MOTION_NONE;
                    int amount;

                    if (count < 0) {
                        amount = -50;
                        motion = GongCSD::MOTION_RING_MINUS_50;
                    } else if (count <= 3) {
                        amount = 0;
                    } else if (count <= 7) {
                        amount = 5;
                        motion = GongCSD::MOTION_RING_5;
                    } else if (count <= 11) {
                        amount = 10;
                        motion = GongCSD::MOTION_RING_10;
                    } else if (count <= 15) {
                        amount = 15;
                        motion = GongCSD::MOTION_RING_15;
                    } else {
                        amount = 50;
                        motion = GongCSD::MOTION_RING_50;
                    }

                    SendGetItemCommand(character, ITEM_RING, amount, false);
                    GongCSD::Create(motion);
                }
            }

            m_entries[id].m_flags.Set(GameEntry::FLAG_FINISHED);
        }
    }
}

void GameTable::Reset(int id) {
    if (0 <= id && id < kGameEntryCount) {
        m_entries[id].m_count = 0;
        m_entries[id].m_state = GameEntry::STATE_RESET;
        m_entries[id].m_flags.Clear();
    }
}

void GameTable::SetHitMotionEnded(int id) {
    if (0 <= id && id < kGameEntryCount) {
        m_entries[id].m_flags.Set(GameEntry::FLAG_HIT_MOTION_ENDED);
    }
}

bool GameTable::HasHitMotionEnded(int id) const {
    if (0 <= id && id < kGameEntryCount) {
        return m_entries[id].m_flags.Test(GameEntry::FLAG_HIT_MOTION_ENDED);
    }

    return false;
}

void GameTable::SetRange(int id, MotionRange *range) {
    if (0 <= id && id < kGameEntryCount) {
        m_entries[id].m_startFrame = range->startFrame;
        m_entries[id].m_endFrame = range->endFrame;
        m_entries[id].m_currentFrame = range->currentFrame;
        m_entries[id].m_speed = range->speed;
    }
}

float GameTable::GetCurrentFrame(int id) const {
    if (0 <= id && id < kGameEntryCount) {
        return m_entries[id].m_currentFrame;
    }

    return 0.0f;
}

GameTable *ManagerTask::s_table;
ManagerTask *ManagerTask::s_instance;

void ManagerTask::Init() {
    s_table = new GameTable;
    s_instance = Create();
}

void ManagerTask::Release() {
    if (s_instance) {
        s_instance->Finish();
        s_instance = 0;
    }

    if (s_table) {
        delete s_table;
        s_table = 0;
    }
}

ManagerTask::~ManagerTask() {}

void ManagerTask::Update(float dt) {
    if (StageActionManager::Instance()->m_actionId != StageAction::Play &&
        StageActionManager::Instance()->IsStageReset()) {
        if (s_table) {
            s_table->Clear();
        }
    }
}

const char *ManagerTask::s_name = "ShootingGame::ManagerTask";

ManagerTask *ManagerTask::Create() {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::System);

    return new ManagerTask(parent);
}
