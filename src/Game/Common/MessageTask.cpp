/* MessageTask (class name from RTTI) and MessageManager. File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Common/MessageTask.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Random.h"
#include "Game/System/Render.h"
#include "Game/Common/MessageManager.h"
#include "Game/System/TMessageDisp.h"
#include "Game/Sound/AudioManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* Each row gives x, y and two font heights. The last height is for Japanese (names inferred).
 * Update reads the rows at offsets 0, 0x10 and 0x20 from one base register. A single
 * three-by-four array changes the addressing. */
static float s_normalLayout[4] = {0.56f, 0.18f, 0.038f, 0.04f};
static float s_bossLayout[4] = {0.55f, 0.22f, 0.038f, 0.04f};
static float s_cutsceneLayout[4] = {0.61f, 0.18f, 0.04f, 0.04f};

MessageTask::MessageTask(Task *parent)
    : Task(parent), m_elapsed(0.0f), m_idChanged(false), m_entry(0) {
    m_name = "MessageTask";
    MessageManager::Instance()->Clear();
    MessageManager *manager = MessageManager::Instance();
    manager->m_drawEnabled = true;
    SetUpdateWhilePaused();
}

MessageTask::~MessageTask() {
    MessageManager::Instance()->Clear();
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

    if (MessageManager::Instance()->m_useCutsceneLayout) {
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

    MessageManager *manager = MessageManager::Instance();
    boost::shared_ptr<TMessageDisp> messageDisp = manager->m_messageDisp.lock();

    if (messageDisp) {
        bool started = false;
        s32 voiceId;

        if (manager->m_queue.empty() && manager->m_currentId < 0) {
            MessageManager::Instance()->m_currentPriority = -1;
            return;
        }

        std::vector<MessageRequest>::iterator request = manager->m_queue.begin();

        if (request != manager->m_queue.end()) {
            const MessageEntry *entry =
                messageDisp->FindEntry(request->id, request->branch, request->index);

            if (entry) {
                if (manager->m_currentId == -1 || !m_entry || entry->priority > m_entry->priority ||
                    (manager->m_currentId != request->id && entry->priority == m_entry->priority)) {
                    if (manager->m_currentId != request->id) {
                        m_idChanged = true;
                    } else {
                        m_idChanged = false;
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
            MessageManager::Instance()->m_currentPriority = -1;
            return;
        }

        messageDisp->m_fontHeight = m_fontHeight;

        if (manager->m_drawEnabled) {
            m_entry =
                messageDisp->DrawMessage(manager->m_currentId, manager->m_currentBranch,
                                         manager->m_currentIndex, m_x, m_y, &voiceId, m_idChanged);
        } else {
            m_entry = messageDisp->FindEntry(manager->m_currentId, manager->m_currentBranch,
                                             manager->m_currentIndex);
            voiceId = m_entry->voiceId;
        }

        if (m_entry) {
            s32 duration = m_entry->duration;

            if (duration == 0) {
                duration = 180;
            }

            MessageManager::Instance()->m_currentPriority = m_entry->priority;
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

/* Reserves room for 64 messages. */
MessageManager::MessageManager() {
    m_queue.reserve(64);
}

void MessageManager::Open(boost::weak_ptr<TMessageDisp> messageDisp) {
    Close();
    m_messageDisp = messageDisp;
    m_task = new MessageTask(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteFront));
    m_currentId = -1;
    m_currentVoiceId = -1;
    m_disableCount = 0;
    m_useCutsceneLayout = false;
    m_currentPriority = -1;
}

void MessageManager::Close() {
    if (m_task) {
        m_task->Finish();
        m_task = 0;
    }

    m_messageDisp.reset();
}

int MessageManager::EntryMessage(int id, int branch, int unused, int index) {
    if (m_disableCount != 0) {
        return -1;
    }

    boost::shared_ptr<TMessageDisp> messageDisp = m_messageDisp.lock();

    if (messageDisp) {
        const MessageEntry *entry = messageDisp->FindEntry(id, branch, 0);

        if (!entry || entry->priority < m_currentPriority) {
            return -1;
        }
    }

    Clear();

    for (; index < MAX_ENTRIES; index++) {
        MessageRequest request;

        request.id = id;
        request.branch = branch;
        request.index = index;
        m_queue.push_back(request);
    }

    return id * 1000 + branch * 100;
}

int MessageManager::EntryMessageRandom(int id, int unused) {
    if (m_disableCount != 0) {
        return -1;
    }

    boost::shared_ptr<TMessageDisp> messageDisp = m_messageDisp.lock();
    int index;

    if (messageDisp) {
        for (index = 0; index < MAX_ENTRIES; index++) {
            if (!messageDisp->FindEntry(id, 0, index)) {
                break;
            }
        }
    } else {
        return -1;
    }

    if (index == MAX_ENTRIES) {
        return -1;
    }

    if (messageDisp) {
        const MessageEntry *entry = messageDisp->FindEntry(id, 0, 0);

        if (!entry || entry->priority < m_currentPriority) {
            return -1;
        }
    }

    MessageRequest request;

    request.index = RandomInt(index);
    request.id = id;
    request.branch = 0;

    m_queue.push_back(request);
    return id * 1000;
}

void MessageManager::Clear() {
    m_queue.clear();
    AudioManager::Instance()->StopSerif(m_currentVoiceId);
    m_currentId = -1;
}

bool MessageManager::IsFinished(int number) {
    if (number < 0) {
        if (m_queue.empty()) {
            return false;
        }
        return true;
    }

    if (number == m_currentId * 1000 + m_currentBranch * 100) {
        return false;
    }

    for (std::vector<MessageRequest>::iterator request = m_queue.begin(); request != m_queue.end();
         request++) {
        if (number == request->id * 1000 + request->branch * 100) {
            return false;
        }
    }

    return true;
}

int GetMessageBranch(Mission::Type::Id missionType) {
    return missionType;
}

void MessageManager::Disable() {
    m_disableCount++;
}

void MessageManager::Enable() {
    m_disableCount--;
}
