#ifndef GAME_CAMERARENDER_H
#define GAME_CAMERARENDER_H

#include "Game/HandleUser.h"
#include "Game/Task.h"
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
    /* Passes field_0x30 and a null world to the SetRenderState of UnkManager_8003A840 (placeholder
     * name; declared as a member because it reads field_0x30 through its argument, inferred). */
    void fn_801D01B4();

    static const char *s_name;

    /* The flags passed to the constructor, which come from the creating function's table. */
    /* 0x30 */ u32 field_0x30;
    /* Not touched by this file; the creating function allocates 0x98 bytes. */
    /* 0x34 */ u8 field_0x34[0x98 - 0x34];
};
CHECK_SIZEOF(CameraRender, 0x98);

/* Cleared by RenderStart's constructor; three functions in other files store 0 or 1 here and
 * nothing reads it (meaning unknown; defined in this file because it occupies the unit's .sbss
 * range, inferred). */
extern u8 lbl_805EF948;

#endif
