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

/* Each row gives x, y and two font heights. The last height is for Japanese.
 * Update reads the rows at offsets 0, 0x10 and 0x20 from one base register. A single
 * three-by-four array changes the addressing. */
static float lbl_80542690[4] = {0.56f, 0.18f, 0.038f, 0.04f};
static float lbl_805426A0[4] = {0.55f, 0.22f, 0.038f, 0.04f};
static float lbl_805426B0[4] = {0.61f, 0.18f, 0.04f, 0.04f};

MessageTask::MessageTask(Task *parent) : Task(parent), m_elapsed(0.0f), m_idChanged(0), m_entry(0) {
    m_name = "MessageTask";
    UnkManager_80109D64::Instance()->fn_801FABE4();
    UnkManager_80109D64 *manager = UnkManager_80109D64::Instance();
    manager->field_0x2C = 1;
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

    if (UnkManager_80109D64::Instance()->field_0x2D) {
        row = lbl_805426B0;
    } else if (g_gameState.currentStage.isBoss) {
        row = lbl_805426A0;
    } else {
        row = lbl_80542690;
    }

    m_x = row[0];
    m_y = row[1];

    if (g_gameState.languageSettings.language == LANGUAGE_JAPANESE) {
        m_fontHeight = row[3];
    } else {
        m_fontHeight = row[2];
    }

    UnkManager_80109D64 *manager = UnkManager_80109D64::Instance();
    boost::shared_ptr<TMessageDisp> data = manager->field_0xC.lock();

    if (data.get() != 0) {
        bool started = false;
        s32 voiceId;

        if (manager->field_0x0.empty() && manager->field_0x14 < 0) {
            UnkManager_80109D64::Instance()->field_0x28 = -1;
            return;
        }

        std::vector<UnkMessageRequest_801FAF00>::iterator request = manager->field_0x0.begin();

        if (request != manager->field_0x0.end()) {
            const MessageEntry *entry =
                data->FindEntry(request->id, request->branch, request->index);

            if (entry != 0) {
                if (manager->field_0x14 == -1 || m_entry == 0 ||
                    entry->priority > m_entry->priority ||
                    (manager->field_0x14 != request->id && entry->priority == m_entry->priority)) {
                    if (manager->field_0x14 != request->id) {
                        m_idChanged = 1;
                    } else {
                        m_idChanged = 0;
                    }

                    manager->field_0x14 = request->id;
                    started = true;
                    manager->field_0x18 = request->branch;
                    manager->field_0x1C = request->index;
                    m_elapsed = 0.0f;
                    manager->field_0x0.erase(request);
                } else if (entry->priority < m_entry->priority) {
                    manager->field_0x0.erase(request);
                }
            } else {
                manager->field_0x0.erase(request);
            }
        }

        if (manager->field_0x14 < 0) {
            UnkManager_80109D64::Instance()->field_0x28 = -1;
            return;
        }

        data->m_fontHeight = m_fontHeight;

        if (manager->field_0x2C) {
            m_entry = data->DrawMessage(manager->field_0x14, manager->field_0x18,
                                        manager->field_0x1C, m_x, m_y, &voiceId, m_idChanged);
        } else {
            m_entry =
                data->FindEntry(manager->field_0x14, manager->field_0x18, manager->field_0x1C);
            voiceId = m_entry->voiceId;
        }

        if (m_entry != 0) {
            s32 duration = m_entry->duration;

            if (duration == 0) {
                duration = 180;
            }

            UnkManager_80109D64::Instance()->field_0x28 = m_entry->priority;
            m_elapsed += dt;

            if (m_elapsed >= duration / 60.0f) {
                manager->field_0x14 = -1;
            }

            if (started && voiceId >= 0) {
                AudioManager::Instance()->StopSerif(manager->field_0x20);
                manager->field_0x20 = voiceId;
                AudioManager::Instance()->PlaySerif(voiceId, -1, -1);
            }
        } else {
            manager->field_0x14 = -1;
        }
    }
}

/* Constructs the vector and the weak pointer and reserves room for 64 records. */
UnkManager_80109D64::UnkManager_80109D64() {
    field_0x0.reserve(64);
}

void UnkManager_80109D64::fn_801FB0BC(const boost::weak_ptr<TMessageDisp> &data) {
    fn_801FAFFC();
    field_0xC = data;
    field_0x30 = new MessageTask(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteFront));
    field_0x14 = -1;
    field_0x20 = -1;
    m_disableCount = 0;
    field_0x2D = 0;
    field_0x28 = -1;
}

void UnkManager_80109D64::fn_801FAFFC() {
    if (field_0x30 != 0) {
        field_0x30->Finish();
        field_0x30 = 0;
    }

    field_0xC.reset();
}

int UnkManager_80109D64::EntryMessage(int id, int branch, int arg3, int index) {
    if (m_disableCount != 0) {
        return -1;
    }

    boost::shared_ptr<TMessageDisp> data = field_0xC.lock();

    if (data.get() != 0) {
        const MessageEntry *entry = data->FindEntry(id, branch, 0);

        if (entry == 0 || entry->priority < field_0x28) {
            return -1;
        }
    }

    fn_801FABE4();

    for (; index < 36; index++) {
        UnkMessageRequest_801FAF00 request;

        request.id = id;
        request.branch = branch;
        request.index = index;
        field_0x0.push_back(request);
    }

    return id * 1000 + branch * 100;
}

int UnkManager_80109D64::EntryMessageRandom(int id, int arg2) {
    if (m_disableCount != 0) {
        return -1;
    }

    boost::shared_ptr<TMessageDisp> data = field_0xC.lock();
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

        if (entry == 0 || entry->priority < field_0x28) {
            return -1;
        }
    }

    UnkMessageRequest_801FAF00 request;

    request.index = fn_8040EA90(index);
    request.id = id;
    request.branch = 0;

    field_0x0.push_back(request);
    return id * 1000;
}

void UnkManager_80109D64::fn_801FABE4() {
    field_0x0.clear();
    AudioManager::Instance()->StopSerif(field_0x20);
    field_0x14 = -1;
}

bool UnkManager_80109D64::fn_801FAAC8(int id) {
    if (id < 0) {
        return !field_0x0.empty();
    }

    if (id == field_0x14 * 1000 + field_0x18 * 100) {
        return false;
    }

    for (std::vector<UnkMessageRequest_801FAF00>::iterator request = field_0x0.begin();
         request != field_0x0.end(); request++) {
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
