#ifndef GAME_UNKTASKGROUP_801D0A78_H
#define GAME_UNKTASKGROUP_801D0A78_H

#include "Game/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* A group of three words, the first two of which are tasks (placeholder name). The constructor
 * (0x801D0A78) clears the three words, then allocates 0x24 bytes for a PJSCamera::PJSCameraFactory,
 * constructs it only when the allocation succeeds and passes the result (null on failure) to
 * fn_8000D1E0 together with the manager that fn_80009548 returns. fn_801D0940 creates the two
 * tasks, and each task's destructor clears its pointer. The destructor (0x801D09F8) sets bit 0 of the
 * flags (0x4) of the tasks at 0x0 and 0x4 and clears the pointers. RainEffect's Create takes its
 * parent task from field_0x4. The constructor and destructor are out of line. */
class UnkTaskGroup_801D0A78 {
  public:
    UnkTaskGroup_801D0A78();
    ~UnkTaskGroup_801D0A78();
    /* When field_0x8 and both task pointers are 0, creates a PJSCamera::PJSCameraPreTask in
     * field_0x0 and a PJSCamera::PJSCameraPostTask in field_0x4, each with the task that
     * fn_801EB304 returns for layer 0x12 as its parent and each constructed only when its 0x28-byte
     * allocation succeeds (otherwise that pointer stays 0). Then increments field_0x8 in every
     * case. */
    void fn_801D0940();

    /* 0x00 */ Task *field_0x0;
    /* 0x04 */ Task *field_0x4;
    /* 0x08 */ u32 field_0x8;
};
CHECK_SIZEOF(UnkTaskGroup_801D0A78, 0xC);

/* The pointer to the task group that GetTaskGroup (Game/GetTaskGroup.h) constructs on first use:
 * GetTaskGroup stores the group's address here the first time and returns this pointer. No other
 * code reads or writes it. Game/PlayerControlBukuu.cpp defines it (see there). */
extern UnkTaskGroup_801D0A78 *lbl_805EE558;

extern "C" {
/* Calls GetTaskGroup and fn_80099954 (both construct their object on first use). */
void fn_801D0AD8(void);
}

#endif
