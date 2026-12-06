#ifndef GAME_UNKOBJECT_801E59B8_H
#define GAME_UNKOBJECT_801E59B8_H

#include <dolphin/types.h>
#include "layout_check.h"

/* An 8-byte object (placeholder name, after its constructor, which clears the first word). The
 * game reaches the only one through Sonicteam::System::Singleton. fn_801E5860 and fn_801E590C
 * create the next GameSystem from it. The member names are the addresses of the functions. */
class UnkObject_801E59B8 {
  public:
    UnkObject_801E59B8();

    /* Stores 4 in field_0x0 and returns it. */
    int fn_801E5840();
    /* Returns 4 and reads nothing (the parameter is inferred from the callers, which pass 0). */
    int fn_801E5850(int arg);
    void fn_801E5858(int kind);
    /* Creates the GameSystem that field_0x0 selects and clears field_0x0. */
    void fn_801E5860();
    /* Creates the GameSystem that kind selects and clears field_0x0 (parameter meaning inferred
     * from its switch). */
    void fn_801E590C(int kind);

    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ u8 field_0x4[0x8 - 0x4];
};
CHECK_SIZEOF(UnkObject_801E59B8, 0x8);

/* Calls the accessor of every singleton of the game once (fn_801E2234 calls it at start-up). */
extern "C" void fn_801E59C4(void);

#endif
