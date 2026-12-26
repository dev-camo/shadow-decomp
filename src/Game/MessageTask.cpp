/* MessageTask (class name from RTTI) and the message functions of UnkManager_80109D64, whose
 * constructor and queue code share this file's range. File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/MessageTask.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/Render.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/TMessageDisp.h"
#include "Game/AudioManager.h"
#include "Game/fn_8040_random.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* Each row gives x, y and two font heights. The last height is for Japanese (names inferred).
 * Update reads the rows at offsets 0, 0x10 and 0x20 from one base register. A single
 * three-by-four array changes the addressing. */
static float s_normalLayout[4] = {0.56f, 0.18f, 0.038f, 0.04f};
static float s_bossLayout[4] = {0.55f, 0.22f, 0.038f, 0.04f};
static float s_cutsceneLayout[4] = {0.61f, 0.18f, 0.04f, 0.04f};

MessageTask::MessageTask(Task *parent) : Task(parent), m_elapsed(0.0f), m_idChanged(0), m_entry(0) {
    m_name = "MessageTask";
    UnkManager_80109D64::Instance()->fn_801FABE4();
    UnkManager_80109D64 *manager = UnkManager_80109D64::Instance();
    manager->m_drawEnabled = 1;
    SetUpdateWhilePaused();
}

MessageTask::~MessageTask() {
    UnkManager_80109D64::Instance()->fn_801FABE4();
}

/* A higher priority message interrupts the current one. At equal priority a different
 * message ID interrupts it, while another entry of the same message waits in the queue.
 * A missing or lower priority entry drops out of the queue.
 *
 * With the manager's drawing flag clear, the task still times the message and plays its
 * voice. This path requires a valid entry in the requested branch. Only DrawMessage
 * retries with branch zero. */
void MessageTask::Update(float dt) {
    float *row;

    if (g_gameState.currentStage.IsTimeSlowed()) {
        return;
    }

    if (UnkManager_80109D64::Instance()->m_useCutsceneLayout) {
        row = s_cutsceneLayout;
    } else if (g_gameState.currentStage.isBoss) {
        row = s_bossLayout;
    } else {
        row = s_normalLayout;
    }

    m_x = row[0];
    m_y = row[1];

    if (g_gameState.languageSettings.language == LANGUAGE_JAPANESE) {
        m_fontHeight = row[3];
    } else {
        m_fontHeight = row[2];
    }

    UnkManager_80109D64 *manager = UnkManager_80109D64::Instance();
    boost::shared_ptr<TMessageDisp> data = manager->m_messageDisp.lock();

    if (data.get() != 0) {
        bool started = false;
        s32 voiceId;

        if (manager->m_queue.empty() && manager->m_currentId < 0) {
            UnkManager_80109D64::Instance()->m_currentPriority = -1;
            return;
        }

        std::vector<UnkMessageRequest_801FAF00>::iterator request = manager->m_queue.begin();

        if (request != manager->m_queue.end()) {
            const MessageEntry *entry =
                data->FindEntry(request->id, request->branch, request->index);

            if (entry != 0) {
                if (manager->m_currentId == -1 || m_entry == 0 ||
                    entry->priority > m_entry->priority ||
                    (manager->m_currentId != request->id && entry->priority == m_entry->priority)) {
                    if (manager->m_currentId != request->id) {
                        m_idChanged = 1;
                    } else {
                        m_idChanged = 0;
                    }

                    manager->m_currentId = request->id;
                    started = true;
                    manager->m_currentBranch = request->branch;
                    manager->m_currentIndex = request->index;
                    m_elapsed = 0.0f;
                    manager->m_queue.erase(request);
                } else if (entry->priority < m_entry->priority) {
                    manager->m_queue.erase(request);
                }
            } else {
                manager->m_queue.erase(request);
            }
        }

        if (manager->m_currentId < 0) {
            UnkManager_80109D64::Instance()->m_currentPriority = -1;
            return;
        }

        data->m_fontHeight = m_fontHeight;

        if (manager->m_drawEnabled) {
            m_entry = data->DrawMessage(manager->m_currentId, manager->m_currentBranch,
                                        manager->m_currentIndex, m_x, m_y, &voiceId, m_idChanged);
        } else {
            m_entry = data->FindEntry(manager->m_currentId, manager->m_currentBranch,
                                      manager->m_currentIndex);
            voiceId = m_entry->voiceId;
        }

        if (m_entry != 0) {
            s32 duration = m_entry->duration;

            if (duration == 0) {
                duration = 180;
            }

            UnkManager_80109D64::Instance()->m_currentPriority = m_entry->priority;
            m_elapsed += dt;

            if (m_elapsed >= duration / 60.0f) {
                manager->m_currentId = -1;
            }

            if (started && voiceId >= 0) {
                AudioManager::Instance()->StopSerif(manager->m_currentVoiceId);
                manager->m_currentVoiceId = voiceId;
                AudioManager::Instance()->PlaySerif(voiceId, -1, -1);
            }
        } else {
            manager->m_currentId = -1;
        }
    }
}

/* Constructs the vector and the weak pointer and reserves room for 64 records. */
UnkManager_80109D64::UnkManager_80109D64() {
    m_queue.reserve(64);
}

void UnkManager_80109D64::Open(const boost::weak_ptr<TMessageDisp> &data) {
    Close();
    m_messageDisp = data;
    m_task = new MessageTask(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteFront));
    m_currentId = -1;
    m_currentVoiceId = -1;
    m_disableCount = 0;
    m_useCutsceneLayout = 0;
    m_currentPriority = -1;
}

void UnkManager_80109D64::Close() {
    if (m_task != 0) {
        m_task->Finish();
        m_task = 0;
    }

    m_messageDisp.reset();
}

int UnkManager_80109D64::EntryMessage(int id, int branch, int arg3, int index) {
    if (m_disableCount != 0) {
        return -1;
    }

    boost::shared_ptr<TMessageDisp> data = m_messageDisp.lock();

    if (data.get() != 0) {
        const MessageEntry *entry = data->FindEntry(id, branch, 0);

        if (entry == 0 || entry->priority < m_currentPriority) {
            return -1;
        }
    }

    fn_801FABE4();

    for (; index < 36; index++) {
        UnkMessageRequest_801FAF00 request;

        request.id = id;
        request.branch = branch;
        request.index = index;
        m_queue.push_back(request);
    }

    return id * 1000 + branch * 100;
}

int UnkManager_80109D64::EntryMessageRandom(int id, int arg2) {
    if (m_disableCount != 0) {
        return -1;
    }

    boost::shared_ptr<TMessageDisp> data = m_messageDisp.lock();
    int index;

    if (data.get() != 0) {
        for (index = 0; index < 36; index++) {
            if (data->FindEntry(id, 0, index) == 0) {
                break;
            }
        }
    } else {
        return -1;
    }

    if (index == 36) {
        return -1;
    }

    if (data.get() != 0) {
        const MessageEntry *entry = data->FindEntry(id, 0, 0);

        if (entry == 0 || entry->priority < m_currentPriority) {
            return -1;
        }
    }

    UnkMessageRequest_801FAF00 request;

    request.index = fn_8040EA90(index);
    request.id = id;
    request.branch = 0;

    m_queue.push_back(request);
    return id * 1000;
}

void UnkManager_80109D64::fn_801FABE4() {
    m_queue.clear();
    AudioManager::Instance()->StopSerif(m_currentVoiceId);
    m_currentId = -1;
}

bool UnkManager_80109D64::IsFinished(int id) {
    if (id < 0) {
        return !m_queue.empty();
    }

    if (id == m_currentId * 1000 + m_currentBranch * 100) {
        return false;
    }

    for (std::vector<UnkMessageRequest_801FAF00>::iterator request = m_queue.begin();
         request != m_queue.end(); request++) {
        if (id == request->id * 1000 + request->branch * 100) {
            return false;
        }
    }

    return true;
}

extern "C" {

int fn_801FAAC4(int arg0) {
    return arg0;
}
}

void UnkManager_80109D64::Disable() {
    m_disableCount++;
}

void UnkManager_80109D64::Enable() {
    m_disableCount--;
}
