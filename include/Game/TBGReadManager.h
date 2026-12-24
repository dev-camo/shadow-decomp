#ifndef GAME_TBGREADMANAGER_H
#define GAME_TBGREADMANAGER_H

#include <dolphin/types.h>
#include "Game/Singleton.h"
#include "Game/Task.h"
#include "Game/Thread.h"
#include "Game/UnkFileManager_800371D8.h"
#include "layout_check.h"

/* The background file reader (class names from RTTI; function and member names inferred). Its
 * functions are in Game/TBGReadManager.cpp. UnkFileManager_800371D8::LoadAsync queues a request;
 * TBGReadManager opens the file of the first queued request and starts a TBGRead thread that reads
 * it; the thread then creates a TFileControlAsycManager task, which closes the file and calls the
 * request's callback on the task thread. */

/* A queued request (placeholder name; member names inferred): an entry of 0x60 bytes from
 * fn_80049B90 that keeps copies of the request and of its path. */
struct UnkFileQueueEntry_800454F8 {
    /* 0x00 */ UnkFileQueueEntry_800454F8 *next;
    /* 0x04 */ UnkFileRequest_80045044 request; /* request.path points to path */
    /* 0x1C */ char path[0x40];
    /* 0x5C */ int queue;
};
CHECK_SIZEOF(UnkFileQueueEntry_800454F8, 0x60);

/* Starts one reading thread at a time for the queued requests and shows the "File Loading"
 * indicator while requests are queued. */
class TBGReadManager : public Task {
  public:
    /* A task under the file manager's m_parent; it empties the three queues. */
    TBGReadManager();
    virtual ~TBGReadManager();
    /* When no reading thread runs and reading is not paused, opens the file of the first entry in
     * the first non-empty queue, starts a TBGRead for it when the file opened, and removes the
     * entry. */
    virtual void Update(float dt);

    /* Pauses (true) or resumes (false) the background reading and prints which. */
    static void SetPaused(bool paused);
    /* Registers this task with UnkManager_80014B90 as "File Loading" while loading is true and
     * removes it otherwise; it does nothing when the state does not change. */
    void SetLoading(bool loading);
    /* Appends a copy of request to queue (requires 0 <= queue < 3) and returns true. When the
     * allocation fails it returns false, but only after it has written to the null entry and
     * linked it into the queue (the entry is not checked for null first). */
    static bool Enqueue(UnkFileRequest_80045044 *request, int queue);

    /* 0x28 */ bool m_loading; /* whether "File Loading" is registered */
};
CHECK_SIZEOF(TBGReadManager, 0x30);

/* The thread that reads one queued file in chunks of 0x2000 bytes. */
class TBGRead : public SonicteamUSA::System::Thread {
  public:
    /* Copies the request and the path (at most 0x40 bytes with its terminator; not checked) and
     * keeps file, which TBGReadManager opened. Counts the running threads. */
    TBGRead(UnkFileRequest_80045044 *request, RtFile *file);
    virtual ~TBGRead();
    /* Waits on fn_8032BAE0's queue when there is one, reads the file into the request's buffer,
     * stores the number of bytes read in the request and creates the TFileControlAsycManager
     * task. Returns false: the thread runs one step. */
    virtual bool Step();
    /* Creates the TFileControlAsycManager task that finishes the read on the task thread. */
    void PostNotice();

    /* 0x330 */ UnkFileRequest_80045044 m_request;
    /* 0x348 */ RtFile *m_file;
    /* 0x34C */ char m_path[0x40];
};
CHECK_SIZEOF(TBGRead, 0x390);

/* The task that finishes a read on the task thread: its first update closes the file, calls the
 * request's callback, forgets the thread and marks itself finished. */
class TFileControlAsycManager : public Task {
  public:
    TFileControlAsycManager(TBGRead *thread, Task *parent, UnkFileRequest_80045044 *request,
                            RtFile *file);
    virtual ~TFileControlAsycManager();
    virtual void Update(float dt);

    /* Creates the task under the file manager's m_parent. */
    static void Create(TBGRead *thread, UnkFileRequest_80045044 *request, RtFile *file);

    /* 0x28 */ UnkFileRequest_80045044 m_request;
    /* 0x40 */ RtFile *m_file;
    /* 0x44 */ TBGRead *m_thread;
};
CHECK_SIZEOF(TFileControlAsycManager, 0x48);

/* A static object of 0x30 zero bytes without a constructor (placeholder name after its accessor,
 * USA (GUPE8P) 0x801E6488). Only fn_801E59C4 reaches it, which creates the game's singletons, so
 * nothing but the size is known. That the class belongs in this header is inferred: its instance
 * pointer is the .sbss of Game/UnkFileManager_800371D8.cpp (USA 0x805EE130), the first file that
 * includes it (see Game/Singleton.h). */
class UnkObject_801E6488 : public Sonicteam::System::Singleton<UnkObject_801E6488> {
  public:
    /* 0x0 */ u8 field_0x0[0x30];
};
CHECK_SIZEOF(UnkObject_801E6488, 0x30);

#endif
