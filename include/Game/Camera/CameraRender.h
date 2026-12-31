#ifndef GAME_CAMERA_CAMERARENDER_H
#define GAME_CAMERA_CAMERARENDER_H

#include "Game/System/HandleUser.h"
#include "Game/System/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The five camera render tasks (class names and bases from RTTI). One function (USA (GUPE8P)
 * 0x801E47FC) creates all of them; member names are inferred. */

/* Switches the screen camera's matrix to or from 2D. */
class CameraMatrixChangeFor2D : public Task {
  public:
    CameraMatrixChangeFor2D(Task *parent, bool set2D);
    virtual ~CameraMatrixChangeFor2D();
    virtual void Update(float dt);

    /* Selects the task name "CameraMatrix->Set2D" (true) or "CameraMatrix->Reset2D" (false) and
     * the call Update makes (name inferred). */
    /* 0x28 */ bool m_set2D;
};
CHECK_SIZEOF(CameraMatrixChangeFor2D, 0x30);

class RenderStop : public Task {
  public:
    RenderStop(Task *parent);
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(RenderStop, 0x28);

class RenderStart : public Task {
  public:
    RenderStart(Task *parent);
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(RenderStart, 0x28);

class CameraRenderClose : public Task, public HandleUser {
  public:
    CameraRenderClose(Task *parent);
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(CameraRenderClose, 0x30);

class CameraRender : public Task, public HandleUser {
  public:
    CameraRender(Task *parent, u32 flags);
    virtual void Update(float dt);
    /* Sets the render states of the task's level (name inferred; a member because it reads
     * m_renderFlags through its argument). */
    void SetRenderState();

    static const char *s_name;

    /* What LandManager::SetRenderState gets (RenderStateFlag), from the table of the levels in
     * RenderStatic.cpp. */
    /* 0x30 */ u32 m_renderFlags;
    /* Not touched by this file; the creating function allocates 0x98 bytes. */
    /* 0x34 */ u8 field_0x34[0x98 - 0x34];
};
CHECK_SIZEOF(CameraRender, 0x98);

/* Requests a thread yield during UpdateFrameTime (name inferred; defined in CameraRender.cpp
 * because it occupies the unit's .sbss range). RenderStart's constructor clears it;
 * NowLoading::Update sets it on a show request and clears it on a hide request;
 * TPjsEventActionManager independently sets it in its constructor and clears it in its destructor.
 * Nothing reads it in the three GameCube releases (USA (GUPE8P) 0x805EF948, Japan (GUPJ8P)
 * 0x805EFF50, PAL (GUPP8P) 0x805F09F0). In the North American Xbox release, UpdateFrameTime
 * (0x56FC0) tests the corresponding byte (0x54C770 at 0x570A9) and calls the NtYieldExecution
 * wrapper (0x2ADDC9, kernel ordinal 238) when set. In the PS2 release (SLUS-21261),
 * UpdateFrameTime tests the corresponding byte (0x9C2478 at 0x2CC3E8) and calls the delay routine
 * at 0x10EAD8 for 100 microseconds when NowLoading::IsShown (0x5AD050) returns nonzero or 300
 * microseconds otherwise. */
extern bool g_yieldOnFrameUpdate;

#endif
