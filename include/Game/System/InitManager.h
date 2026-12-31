#ifndef GAME_SYSTEM_INITMANAGER_H
#define GAME_SYSTEM_INITMANAGER_H

#include <dolphin/types.h>
#include "Game/System/Singleton.h"
#include "layout_check.h"

/* InitManager: the table that tasks register with while they load. It has no RTTI; the North
 * American Xbox release prints "InitManager :: something is deleted that was not entered", in
 * Japanese, when Unregister (0x1AF10; USA (GUPE8P) 0x8025D144) finds no record of the owner, and
 * passes this in ecx to Register (0x1AE90), Unregister (0x1AF10), HasActive (0x1AF90), and the
 * constructor (0x1AFC0). Its accessor (USA 0x80014B90) is a Singleton<T, CreateStatic<T>
 * >::Instance copy in ResourceOneFile.cpp. It holds 128 records, then the index of the record
 * to try next. Its constructor (0x8025D240) clears the records and that index and leaves the word
 * at 0x1C04 as it is. In Japan (GUPJ8P) and PAL (GUPP8P) Register and Unregister also call
 * BeginCriticalRegion before the search and EndCriticalRegion after it. Method and Record names
 * are inferred from their bodies and the Xbox message. */
class InitManager {
  public:
    /* A record of InitManager: Register sets m_used and stores owner and field_0x8; the rest is
     * not read by the recovered functions. */
    struct Record {
        /* 0x0 */ u8 m_used;
        /* 0x4 */ void *m_owner;
        /* 0x8 */ int field_0x8;
        /* 0xC */ u8 field_0xC[0x38 - 0xC];
    };

    InitManager();

    /* Returns true if any active record has a matching field_0x8 value (USA (GUPE8P) 0x8025D104).
     * In the PS2 release (SLUS-21261), HasActive masks value to one byte (0x52CB60) and loads
     * field_0x8 as one byte (0x52CB84), showing that value is an enumeration there (0 and 1 are
     * registered, 2 is queried; meaning unknown, kept as int). */
    bool HasActive(int value);
    /* Takes the first free record, starting at m_next: sets m_used and stores owner and value.
     * Returns true, or false when all 128 records are taken (behaviour from its body; no caller
     * uses the result, so its type is inferred from the 1 and 0 it returns). The body does not
     * read name. Every caller passes a string for it ("Player", "File Loading", "EventManager",
     * ...) and 0 or 1 for value, which the GameCube body stores as a word (SLUS-21261 stores it as
     * one byte at 0x52CD3C; kept as int because the values' meanings are unknown); the callers pass
     * objects of several classes as owner, and the body only stores the pointer (USA (GUPE8P)
     * 0x8025D1C4). */
    bool Register(void *owner, int value, const char *name);
    /* Frees the record whose m_owner is owner: clears m_used and returns true, or returns false
     * when no record in use holds owner (USA (GUPE8P) 0x8025D144; result type inferred as for
     * Register). */
    bool Unregister(void *owner);

    /* 0x0000 */ Record m_records[128];
    /* 0x1C00 */ int m_next;
    /* 0x1C04 */ u8 field_0x1C04[0x1C08 - 0x1C04];
};
CHECK_SIZEOF(InitManager::Record, 0x38);
CHECK_SIZEOF(InitManager, 0x1C08);

typedef Sonicteam::System::Singleton<InitManager, Sonicteam::System::CreateStatic<InitManager> >
    InitManagerSingleton;

#endif
