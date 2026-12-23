#ifndef GAME_CAMERARENDER_H
#define GAME_CAMERARENDER_H

#include "Game/HandleUser.h"
#include "Game/Task.h"
#include "Game/fn_80051A94.h"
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

/* The two 0x20-byte timing records that RenderStart and RenderStop update (placeholder name; the
 * .bss object at 0x80573B78 in the USA release is defined outside this file and no other code
 * refers to it). */
struct UnkTiming_80573B78 {
    /* Start stores the time and Stop the time elapsed since then (names inferred). The PS2 release
     * (SLUS-21261) has a copy of each, at 0x301250 and 0x301280. */
    void Start() {
        m_startTime = fn_80051A94();
    }
    void Stop() {
        m_elapsedTime = fn_80051A94() - m_startTime;
    }

    /* Both in microseconds (names inferred). */
    /* 0x00 */ s64 m_elapsedTime;
    /* 0x08 */ s64 m_startTime;
    /* 0x10 */ u8 field_0x10[0x20 - 0x10];
};
CHECK_SIZEOF(UnkTiming_80573B78, 0x20);

extern UnkTiming_80573B78 lbl_80573B78[2];

/* Cleared by RenderStart's constructor; three functions in other files store 0 or 1 here and
 * nothing reads it (meaning unknown; defined in this file because it occupies the unit's .sbss
 * range, inferred). */
extern u8 lbl_805EF948;

extern "C" {
/* Start and stop the timing record index (USA (GUPE8P) 0x801CFFDC and 0x801CFEEC). Neither checks
 * index; the table has two records (0 and 1), and the callers here pass 0. Both are inline
 * (inferred): the only copy of each stands right behind the one function that calls it, and the PS2
 * release expands both in RenderStart's Update (0x301170). */
inline void fn_801CFFDC(int index) {
    lbl_80573B78[index].Start();
}
inline void fn_801CFEEC(int index) {
    lbl_80573B78[index].Stop();
}
}

#endif
