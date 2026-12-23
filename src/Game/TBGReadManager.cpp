/* The background file reader: TBGReadManager starts a TBGRead thread for each queued request, and
 * the thread hands the finished read to a TFileControlAsycManager task. The functions are defined
 * in reverse address order because the compiler emits them in reverse definition order. */
#include "Game/TBGReadManager.h"
#include "Game/UnkManager_80014B90.h"
#include "rw/rtfsyst.h"
#include <cstdio>
#include <cstring>
#include <dolphin/os/OSThread.h>

/* The names the tasks give themselves (variable names inferred). */
static const char *s_asyncName = "TFileControlAsycManager";
static const char *s_managerName = "TBGReadManager";

/* The queued requests; queue 0 is read first (variable name inferred). */
static UnkFileQueueEntry_800454F8 *s_queues[3];
/* The number of TBGRead threads (variable name inferred). */
static int s_threadCount;
/* Set while the background reading is paused (variable name inferred). */
static bool s_paused;

TFileControlAsycManager::~TFileControlAsycManager() {}

TFileControlAsycManager::TFileControlAsycManager(TBGRead *thread, Task *parent,
                                                 UnkFileRequest_80045044 *request, RtFile *file)
    : Task(parent), m_thread(NULL) {
    m_name = s_asyncName;
    SetUpdateWhilePaused();
    m_request = *request;
    m_file = file;
    m_thread = thread;
    m_flags |= 0x8000;
}

void TFileControlAsycManager::Create(TBGRead *thread, UnkFileRequest_80045044 *request,
                                     RtFile *file) {
    new TFileControlAsycManager(thread, UnkFileManager_800371D8::Instance()->m_parent, request,
                                file);
}

void TFileControlAsycManager::Update(float dt) {
    if (m_flags & 0x8000) {
        if (m_thread != NULL) {
            m_thread = NULL;
        }
        if (m_file != NULL) {
            RwFclose(m_file);
            if (m_request.callback != NULL) {
                m_request.callback(&m_request);
            }
            m_file = NULL;
        }
        Finish();
    }
}

TBGRead::TBGRead(UnkFileRequest_80045044 *request, RtFile *file) : Thread(0) {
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
    OSThreadQueue *queue = fn_8032BAE0();
    if (queue != NULL) {
        OSSleepThread(queue);
    }
    RtFile *file = m_file;
    if (file != NULL) {
        m_request.field_0x8 = UnkFileManager_800371D8::Instance()->Read(
            file, &m_request.data, m_request.field_0x8, 0x2000);
    }
    PostNotice();
    return false;
}

/* Removes and frees the first entry of queue, if any (name inferred). Matching workaround: Update
 * computes the queue's address again for the removal (USA 0x800454C0) instead of reusing the one it
 * read the request through, and the E3 2005 prototype (G9SJ8P) does the same with member queues.
 * The compiler does this when the removal is a separate inline function whose index has another
 * type than Update's counter: s32 there and int here (the bytes fix neither type, only that they
 * differ). Written in Update, or with the same type, the address is reused. Revisit if the original
 * queue types or the helper are found. */
static inline void Dequeue(int queue) {
    UnkFileQueueEntry_800454F8 *entry = s_queues[queue];
    if (entry != NULL) {
        UnkFileQueueEntry_800454F8 *next = entry->next;
        fn_80049B34(entry);
        s_queues[queue] = next;
    }
}

TBGReadManager::TBGReadManager()
    : Task(UnkFileManager_800371D8::Instance()->m_parent), m_loading(false) {
    m_name = s_managerName;
    SetUpdateWhilePaused();
    memset(s_queues, 0, sizeof(s_queues));
    s_paused = false;
}

bool TBGReadManager::Enqueue(UnkFileRequest_80045044 *request, int queue) {
    UnkFileQueueEntry_800454F8 *entry = static_cast<UnkFileQueueEntry_800454F8 *>(
        fn_80049B90(sizeof(UnkFileQueueEntry_800454F8), 2));
    entry->queue = queue;
    entry->next = NULL;
    UnkFileQueueEntry_800454F8 *last = s_queues[queue];
    if (last != NULL) {
        while (last->next != NULL) {
            last = last->next;
        }
        last->next = entry;
    } else {
        s_queues[queue] = entry;
    }
    if (entry == NULL) {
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

    s32 queue; /* Matching workaround: as above (s32, see Dequeue) */
    for (queue = 0; queue < 3; queue++) {
        if (s_queues[queue] != NULL) {
            break;
        }
    }
    if (queue >= 3) {
        SetLoading(false);
        return;
    }
    SetLoading(true);

    UnkFileRequest_80045044 *request = &s_queues[queue]->request;
    RtFile *file = RtFSManagerFOpen(request->path, RTFILE_ACCESS_OPEN_READ, NULL, request);
    if (file != NULL) {
        if (request->data == NULL) {
            request->field_0x8 = static_cast<s32>(file->length.supportValue);
            request->field_0x8 = (request->field_0x8 + 31) & ~31;
            request->data = fn_80049B90(request->field_0x8, 2);
        }
        TBGRead::fn_803591B8();
        (new TBGRead(request, file))->Resume();
    }

    Dequeue(queue);
}

void TBGReadManager::SetLoading(bool loading) {
    if (m_loading != loading) {
        if (loading) {
            fn_8025D1C4(UnkManagerSingleton_80014B90::Instance(), this, 1, "File Loading");
        } else {
            fn_8025D144(UnkManagerSingleton_80014B90::Instance(), this);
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
