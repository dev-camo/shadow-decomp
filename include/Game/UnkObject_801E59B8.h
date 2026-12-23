#ifndef GAME_UNKOBJECT_801E59B8_H
#define GAME_UNKOBJECT_801E59B8_H

#include "Game/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* An 8-byte object (placeholder name, after its constructor, which clears the first word).
 * fn_801E5860 and fn_801E590C create the next GameSystem from it. The member names are the
 * addresses of the functions. The Singleton base, whose static object is the only instance, is
 * inferred from the copy of its instance pointer in Game/StageManager.cpp (USA (GUPE8P)
 * 0x805EF338), which does not call the accessor. */
class UnkObject_801E59B8 : public Sonicteam::System::Singleton<UnkObject_801E59B8> {
  public:
    UnkObject_801E59B8();

    /* Stores 4 in field_0x0 and returns it. */
    int fn_801E5840();
    /* Returns 4 and reads nothing (the parameter is inferred from the callers, which pass 0). */
    int fn_801E5850(int arg);
    void fn_801E5858(int kind);
    /* Creates the GameSystem that field_0x0 selects and clears field_0x0. Only kinds 1
     * (WaitInitialize), 4 (Advertise) and 5 (StageSequence::Manager) construct anything; any other
     * kind, 13 included, creates nothing, and field_0x0 is cleared in every case. The frame loop
     * (fn_801E1EB8) calls it after deleting the ended GameSystem and uses the new current one on
     * the next frame without a null test, so field_0x0 must hold 1, 4 or 5 by then. */
    void fn_801E5860();
    /* The same for kind instead of field_0x0 (parameter meaning inferred from its switch);
     * fn_801E2234 calls it with 1 to create the first GameSystem. */
    void fn_801E590C(int kind);

    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ u8 field_0x4[0x8 - 0x4];
};
CHECK_SIZEOF(UnkObject_801E59B8, 0x8);

/* Calls 85 different singleton accessors and other start-up functions in a fixed order, 104 calls
 * in all (fn_801E2234 calls it at start-up). Nineteen are called twice, among them the LightColli
 * manager's accessor and GadgetMultiTrigerManagerSingleton::Instance. Each accessor creates its
 * object on first use, so a repeated call returns the object the first call created. */
extern "C" void fn_801E59C4(void);

#endif
