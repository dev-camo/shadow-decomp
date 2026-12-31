#ifndef GAME_COMMON_NOWLOADING_H
#define GAME_COMMON_NOWLOADING_H

#include "Game/System/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct RwCamera;
struct RwRaster;

/* The task that draws the loading screen while NowLoading shows it (class name from RTTI; task name
 * "NowLoadingThread"). It renders through a camera of its own into the raster it was given, at most
 * once every 16683 microseconds (one frame at 59.94 Hz): the stage title of StageTitleManager for a
 * stage number of 0 or more, otherwise LoadingCsdProject's project. */
class CNowLoadingThread : public Task {
  public:
    /* For a stage number of 0 or more, StageTitleManager also loads that stage's title. The camera
     * that RwCameraCreate creates and its new frame are used without a null check, and every other
     * member function relies on m_camera being set. */
    CNowLoadingThread(RwRaster *raster, int stageNumber);
    virtual ~CNowLoadingThread();
    /* Calls Draw (behaviour from its body). */
    virtual void Update(float dt);
    /* Draws the loading screen when at least 16683 microseconds have passed since the last draw
     * and the camera's update begins, then shows the raster; always returns true (behaviour from
     * its body; the name and return type are inferred). It sets the vertex alpha, z test, z write
     * and cull mode render states for the draw and restores them afterwards, but leaves the texture
     * raster state cleared. */
    virtual bool Draw();
    /* Marks the task finished (Task::Finish; name inferred from its body). */
    void Stop();

    /* 0x28 */ RwCamera *m_camera;
    /* The number of the stage whose StageTitleManager title is shown, or a negative value for
     * LoadingCsdProject's project (name inferred). */
    /* 0x2C */ int m_stageNumber;
    /* Set to 1 by the constructor; nothing in this file reads it (meaning unknown). */
    /* 0x30 */ int field_0x30;
    /* Set to 0 by the constructor; for a stage number of 0 or more, the destructor closes the
     * StageTitleManager title when it is 0 and destroys it otherwise (name inferred). The North
     * American Xbox release also has a function that hides the screen at once (0x59890, called at
     * 0x258C6; the GameCube releases have no copy). It requests REQUEST_HIDE, sets this member (at
     * 0x28 there) to 1 and calls NowLoading::Update(0). */
    /* 0x34 */ int m_destroyTitle;
    /* psMicroTimer at the last draw, in microseconds (name inferred). */
    /* 0x38 */ u64 m_lastDrawTime;
};
CHECK_SIZEOF(CNowLoadingThread, 0x40);

/* The task that shows and hides the loading screen (class name from RTTI; task name
 * "NowLoadingTask"). InitializeGame creates the only one; the constructor stores it in a static
 * pointer that IsShown, Hide and Show read. Show requests the screen and Hide hides it; Update acts
 * on the requests, which keeps the task suspended (FLAG_SUSPENDED) while there is nothing to do.
 * Show, Hide and IsShown use cdecl in the North American Xbox release (0x597F0, 0x59840 and
 * 0x59870), which does not distinguish static member functions from free functions; names and
 * static-member placement are inferred from their bodies. */
class NowLoading : public Task {
  public:
    /* Bits of m_requests (names inferred). */
    enum { REQUEST_SHOW = 0x1, REQUEST_HIDE = 0x2 };

    NowLoading(Task *parent);
    virtual ~NowLoading();
    /* Hides the screen on REQUEST_HIDE: finishes the thread and suspends this task again. Otherwise
     * shows it on REQUEST_SHOW: suspends the Render root of TaskManager and creates the thread with
     * the raster at 0x10 of CameraScreenManager. Otherwise, while the screen is shown, switches the
     * StageTitleManager title when m_stageNumber changed to 0 or more (behaviour from its body). */
    virtual void Update(float dt);

    /* Returns 1 while the NowLoading task exists and has a thread (the loading screen is shown),
     * otherwise 0 (behaviour from its body). */
    static int IsShown();
    /* Hides the loading screen: requests REQUEST_HIDE while it is shown, or else cancels a pending
     * REQUEST_SHOW and suspends the task again; does nothing without a NowLoading task (behaviour
     * from its body). */
    static void Hide();
    /* Requests the loading screen for the stage with the number stageNumber, or for -1 (the CSD
     * project) when g_gameState.currentStage.isBoss or currentStage.isTwoPlayer is set: wakes the
     * task with REQUEST_SHOW when no screen is shown, otherwise cancels a pending REQUEST_HIDE;
     * does nothing without a NowLoading task (behaviour from its body). */
    static void Show(int stageNumber);

    /* 0x28 */ CNowLoadingThread *m_thread;
    /* REQUEST_SHOW and REQUEST_HIDE. */
    /* 0x2C */ u32 m_requests;
    /* The number of the stage that Show requested, or -1 (name inferred). */
    /* 0x30 */ s32 m_stageNumber;
    /* The number of the stage whose title the thread shows, or -1 (name inferred). */
    /* 0x34 */ s32 m_shownStageNumber;
};
CHECK_SIZEOF(NowLoading, 0x38);

#endif
