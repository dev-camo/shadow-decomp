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
    /* Passes field_0x30 and a null world to the SetRenderState of fn_8003A840's object
     * (placeholder name; declared as a member because it reads field_0x30 through its argument,
     * inferred). */
    void fn_801D01B4();

    static const char *s_name;

    /* The flags passed to the constructor, which come from the creating function's table. */
    /* 0x30 */ u32 field_0x30;
    /* Not touched by this file; the creating function allocates 0x98 bytes. */
    /* 0x34 */ u8 field_0x34[0x98 - 0x34];
};
CHECK_SIZEOF(CameraRender, 0x98);

/* The two 0x20-byte timing records that RenderStart and RenderStop update (placeholder name; the
 * .bss object at 0x80573B78 in the USA release is defined outside this file and no other code
 * refers to it). */
struct UnkTiming_80573B78 {
    /* RenderStop stores the microseconds elapsed since field_0x8. */
    /* 0x00 */ s64 field_0x0;
    /* RenderStart stores the time in microseconds. */
    /* 0x08 */ s64 field_0x8;
    /* 0x10 */ u8 field_0x10[0x20 - 0x10];
};
CHECK_SIZEOF(UnkTiming_80573B78, 0x20);

extern UnkTiming_80573B78 lbl_80573B78[2];

/* Cleared by RenderStart's constructor; three functions in other files store 0 or 1 here and
 * nothing reads it (meaning unknown; defined in this file because it occupies the unit's .sbss
 * range, inferred). */
extern u8 lbl_805EF948;

extern "C" {
/* Store the microseconds elapsed since record index's field_0x8 in its field_0x0, and the time in
 * microseconds in its field_0x8. Neither checks index; the table has two records (0 and 1), and
 * the callers here pass 0. */
void fn_801CFEEC(int index);
void fn_801CFFDC(int index);
}

#endif
