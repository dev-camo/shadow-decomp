#ifndef GAME_UNKMANAGER_80178678_H
#define GAME_UNKMANAGER_80178678_H

#include "Game/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The object through which stage events are started (placeholder name after its accessor, USA
 * (GUPE8P) 0x80178678; the class has no RTTI). In Game/StageManager.cpp's .sbss a guard byte
 * follows the static object at a distance of 4 (0x805EF328, 0x805EF32C), which gives its size. */
class UnkManager_80178678 : public Sonicteam::System::Singleton<UnkManager_80178678> {
  public:
    /* The StageManager constructor stores its bool argument here, as it does in field_0x29, and
     * fn_8025DBC0 passes it to the StageTriggerEventTask it creates (meaning unknown). */
    /* 0x0 */ bool field_0x0;
    /* 0x1 */ u8 field_0x1[0x4 - 0x1];
};
CHECK_SIZEOF(UnkManager_80178678, 0x4);

extern "C" {
/* Pops an event matching arg1 from UnkManager_801D3140; when found, requests stage action 4,
 * launches the event, and returns true (USA 0x8025DBC0; returns false if no matching entry;
 * requires manager non-null). */
bool fn_8025DBC0(UnkManager_80178678 *manager, int arg1);
}

#endif
