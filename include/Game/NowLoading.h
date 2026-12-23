#ifndef GAME_NOWLOADING_H
#define GAME_NOWLOADING_H

#include "Game/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct RwCamera;
struct RwRaster;

/* The task that draws the loading screen while NowLoading shows it (class name from RTTI; task
 * name "NowLoadingThread"). It renders through a camera of its own into the raster it was given,
 * at most once every 16683 microseconds (one frame at 59.94 Hz): the stage title of
 * UnkObject_80208D4C for a stage of 0 or more, otherwise UnkObject_802BE4C0's project. */
class CNowLoadingThread : public Task {
  public:
    /* A stage of 0 or more also has UnkObject_80208D4C load that stage's title. The camera that
     * RwCameraCreate creates and its new frame are used without a null check, and every other
     * member function relies on m_camera being set. */
    CNowLoadingThread(RwRaster *raster, int stage);
    virtual ~CNowLoadingThread();
    /* Calls fn_802BE528 (behaviour from its body). */
    virtual void Update(float dt);
    /* Draws the loading screen when at least 16683 microseconds have passed since the last draw
     * and the camera's update begins, then shows the raster; always returns true (behaviour from
     * its body; the return type is inferred). It sets the vertex alpha, z test, z write and cull
     * mode render states for the draw and restores them afterwards, but leaves the texture raster
     * state cleared. */
    virtual bool fn_802BE528();
    /* Marks the task finished (Task::Finish; behaviour from its body). */
    void fn_802BEA60();

    /* 0x28 */ RwCamera *m_camera;
    /* The stage whose UnkObject_80208D4C title is shown, or a negative value for
     * UnkObject_802BE4C0's project (name inferred). */
    /* 0x2C */ int m_stage;
    /* Set to 1 by the constructor; nothing in this file reads it (meaning unknown). */
    /* 0x30 */ int field_0x30;
    /* Set to 0 by the constructor; for a stage of 0 or more, the destructor starts the
     * UnkObject_80208D4C title when it is 0 and resets it otherwise (meaning unknown). */
    /* 0x34 */ int field_0x34;
    /* fn_80051328 at the last draw, in microseconds (name inferred). */
    /* 0x38 */ u64 m_lastDrawTime;
};
CHECK_SIZEOF(CNowLoadingThread, 0x40);

/* The task that shows and hides the loading screen (class name from RTTI; task name
 * "NowLoadingTask"). fn_801E2234 creates the only one; the constructor stores it in a static
 * pointer that fn_802BEB68, fn_802BEB90 and fn_802BEBE0 read. fn_802BEBE0 requests the screen
 * and fn_802BEB90 hides it; Update acts on the requests, which keeps the task suspended (Task
 * flag 0x4, with which fn_8004EC68 skips it) while there is nothing to do. */
class NowLoading : public Task {
  public:
    /* Bits of m_requests (names inferred). */
    enum { REQUEST_SHOW = 0x1, REQUEST_HIDE = 0x2 };

    NowLoading(Task *parent);
    virtual ~NowLoading();
    /* Hides the screen on REQUEST_HIDE: finishes the thread and suspends this task again.
     * Otherwise shows it on REQUEST_SHOW: suspends the task layer 5 of UnkTaskManager_8001C4F8 and
     * creates the thread with the raster at 0x10 of UnkSingleton_8000DCC0. Otherwise, while the
     * screen is shown, switches the UnkObject_80208D4C title when m_stage changed to 0 or more
     * (behaviour from its body). */
    virtual void Update(float dt);

    /* 0x28 */ CNowLoadingThread *m_thread;
    /* REQUEST_SHOW and REQUEST_HIDE. */
    /* 0x2C */ u32 m_requests;
    /* The stage that fn_802BEBE0 requested, or -1 (name inferred). */
    /* 0x30 */ int m_stage;
    /* The stage that the thread shows (name inferred). */
    /* 0x34 */ int m_shownStage;
};
CHECK_SIZEOF(NowLoading, 0x38);

extern "C" {
/* Returns 1 while the NowLoading task exists and has a thread (the loading screen is shown),
 * otherwise 0 (behaviour from its body). */
int fn_802BEB68(void);
/* Hides the loading screen: requests REQUEST_HIDE while it is shown, or else cancels a pending
 * REQUEST_SHOW and suspends the task again; does nothing without a NowLoading task (behaviour
 * from its body). */
void fn_802BEB90(void);
/* Requests the loading screen for stage, or for -1 (the CSD project) when lbl_8057D6A0's
 * field_0xA8.field_0x9 or field_0xA8.field_0xA is set: wakes the task with REQUEST_SHOW when no
 * screen is shown, otherwise cancels a pending REQUEST_HIDE; does nothing without a NowLoading
 * task (behaviour from its body). */
void fn_802BEBE0(int stage);
}

#endif
