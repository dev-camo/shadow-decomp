/* The background file reader: TBGReadManager starts a TBGRead thread for each queued request, and
 * the thread hands the finished read to a TFileControlAsycManager task. File name inferred from the
 * class, without its T (see VehicleCar.cpp), although the link order does not confirm it: this file
 * stands behind FileManager.cpp in the three console releases. The functions are defined in reverse
 * address order because the compiler emits them in reverse definition order. */
#include "Game/System/BGReadManager.h"
#include "Game/System/Memory.h"
#include "Game/System/InitManager.h"
#include "rw/rtfsyst.h"
#include <cstdio>
#include <cstring>
#include <dolphin/os/OSThread.h>

/* The names the tasks give themselves (variable names inferred). */
static const char *s_asyncName = "TFileControlAsycManager";
static const char *s_managerName = "TBGReadManager";

/* The number of TBGRead threads (variable name inferred). */
static int s_threadCount;
/* The queued requests, by ReadPriority (variable name inferred). */
static FileQueueEntry *s_queues[3];
/* Set while the background reading is paused (variable name inferred). */
static bool s_paused;

TFileControlAsycManager::~TFileControlAsycManager() {}

TFileControlAsycManager::TFileControlAsycManager(TBGRead *thread, Task *parent,
                                                 FileRequest *request, RtFile *file)
    : Task(parent), m_thread(NULL) {
    m_name = s_asyncName;
    SetUpdateWhilePaused();
    m_request = *request;
    m_file = file;
    m_thread = thread;
    m_flags |= FLAG_CONSTRUCTED;
}

void TFileControlAsycManager::Create(TBGRead *thread, FileRequest *request, RtFile *file) {
    new TFileControlAsycManager(thread, FileManager::Instance()->m_parent, request, file);
}

void TFileControlAsycManager::Update(float dt) {
    if (!(m_flags & FLAG_CONSTRUCTED)) {
        return;
    }

    if (m_thread) {
        m_thread = NULL;
    }
    if (m_file) {
        RwFclose(m_file);
        if (m_request.callback) {
            m_request.callback(&m_request);
        }
        m_file = NULL;
    }
    Finish();
}

TBGRead::TBGRead(FileRequest *request, RtFile *file) : Thread(0) {
    strcpy(m_path, request->path);
    m_request = *request;
    m_file = file;
    s_threadCount++;
}

TBGRead::~TBGRead() {
    s_threadCount--;
}

void TBGRead::PostNotice() {
    TFileControlAsycManager::Create(this, &m_request, m_file);
}

bool TBGRead::Step() {
    OSThreadQueue *queue = GetDiscErrorThreadQueue();
    if (queue) {
        OSSleepThread(queue);
    }

    if (m_file) {
        m_request.size =
            FileManager::Instance()->Read(m_file, &m_request.data, m_request.size, 0x2000);
    }
    PostNotice();
    return false;
}

/* Removes and frees the first entry of queue, if any.
 * Matching workaround: an inferred function (name included), of which no copy is known. The PS2
 * release (SLUS-21261) has it expanded in Update too, but cuts Update's counter to one byte for the
 * removal alone (0x4668F8), as it does to pass a ReadPriority. Written out in Update, with the
 * counter converted in the same way, 12 of its 80 words differ (USA (GUPE8P) 0x800453B8): the
 * compiler uses the queue's address again, which the original computes anew. Revisit when a release
 * with a copy turns up. */
static inline void Dequeue(ReadPriority queue) {
    FileQueueEntry *entry = s_queues[queue];
    if (entry) {
        FileQueueEntry *next = entry->next;
        FreeMemory(entry);
        s_queues[queue] = next;
    }
}

TBGReadManager::TBGReadManager() : Task(FileManager::Instance()->m_parent), m_loading(false) {
    m_name = s_managerName;
    SetUpdateWhilePaused();
    memset(s_queues, 0, sizeof(s_queues));
    s_paused = false;
}

bool TBGReadManager::Enqueue(FileRequest *request, ReadPriority queue) {
    FileQueueEntry *entry =
        static_cast<FileQueueEntry *>(AllocateMemory(sizeof(FileQueueEntry), HEAP_ETC));
    entry->queue = queue;
    entry->next = NULL;
    FileQueueEntry *last = s_queues[queue];
    if (last) {
        while (last->next) {
            last = last->next;
        }
        last->next = entry;
    } else {
        s_queues[queue] = entry;
    }
    if (!entry) {
        return false;
    }
    entry->request = *request;
    strcpy(entry->path, request->path);
    entry->request.path = entry->path;
    entry->queue = queue;
    return true;
}

void TBGReadManager::Update(float dt) {
    if (s_threadCount != 0 || s_paused) {
        return;
    }

    int queue;
    for (queue = 0; queue < 3; queue++) {
        if (s_queues[queue]) {
            break;
        }
    }
    if (queue >= 3) {
        SetLoading(false);
        return;
    }
    SetLoading(true);

    FileRequest *request = &s_queues[queue]->request;
    RtFile *file = RtFSManagerFOpen(request->path, RTFILE_ACCESS_OPEN_READ, NULL, request);
    if (file) {
        if (!request->data) {
            request->size = static_cast<s32>(file->length.supportValue);
            request->size = (request->size + 31) & ~31;
            request->data = AllocateMemory(request->size, HEAP_ETC);
        }
        TBGRead::fn_803591B8();
        (new TBGRead(request, file))->Resume();
    }

    Dequeue(static_cast<ReadPriority>(queue));
}

void TBGReadManager::SetLoading(bool loading) {
    if (m_loading != loading) {
        if (loading) {
            InitManagerSingleton::Instance()->Register(this, InitManager::KIND_1, "File Loading");
        } else {
            InitManagerSingleton::Instance()->Unregister(this);
        }
        m_loading = loading;
    }
}

void TBGReadManager::SetPaused(bool paused) {
    s_paused = paused;
    if (paused == true) {
        printf("\x97\xA0\x93\xC7\x82\xDD\x92\xE2\x8E\x7E\n"); /* "background reading stopped" */
    } else {
        printf("\x97\xA0\x93\xC7\x82\xDD\x8D\xC4\x8A\x4A\n"); /* "background reading resumed" */
    }
}

TBGReadManager::~TBGReadManager() {}
