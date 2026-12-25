#ifndef GAME_INITMANAGER_H
#define GAME_INITMANAGER_H

#include <dolphin/types.h>
#include "Game/Singleton.h"
#include "layout_check.h"

/* A record of InitManager (placeholder name): fn_8025D1C4 sets the byte at 0x0 and stores
 * the owner at 0x4 and its argument at 0x8; the rest is not read by the recovered functions. */
struct UnkManagerRecord_80014B90 {
    /* 0x0 */ u8 m_used;
    /* 0x4 */ void *m_owner;
    /* 0x8 */ int field_0x8;
    /* 0xC */ u8 field_0xC[0x38 - 0xC];
};
CHECK_SIZEOF(UnkManagerRecord_80014B90, 0x38);

/* InitManager: the table that tasks register with while they load. It has no RTTI; the North
 * American Xbox release prints "InitManager :: something is deleted that was not entered", in
 * Japanese, when the function at 0x1AF10 (USA (GUPE8P) 0x8025D144) finds no record of the owner.
 * Its accessor (USA 0x80014B90) is a Singleton<T, CreateStatic<T> >::Instance copy in
 * Game/ResourceOneFile.cpp. It holds 128 records, then the index of the record to try next. Its
 * constructor (0x8025D240) clears the records and that index and leaves the word at 0x1C04 as it
 * is. In Japan (GUPJ8P) and PAL (GUPP8P) fn_8025D1C4 and fn_8025D144 also call BeginCriticalRegion
 * before the search and EndCriticalRegion after it. */
class InitManager {
  public:
    InitManager();

    /* 0x0000 */ UnkManagerRecord_80014B90 m_records[128];
    /* 0x1C00 */ int m_next;
    /* 0x1C04 */ u8 field_0x1C04[0x1C08 - 0x1C04];
};
CHECK_SIZEOF(InitManager, 0x1C08);

typedef Sonicteam::System::Singleton<InitManager, Sonicteam::System::CreateStatic<InitManager> >
    InitManagerSingleton;

extern "C" {
/* Returns true if any active record in manager has a matching arg2 value (USA 0x8025D104;
 * requires manager to be non-null). */
bool fn_8025D104(InitManager *manager, int arg1);
/* Takes the first free record, starting at the index at 0x1C00: sets its byte at 0x0 and stores
 * owner at 0x4 and arg2 at 0x8. Returns true, or false when all 128 records are taken (behaviour
 * from its body; no caller uses the result, so its type is inferred from the 1 and 0 it returns).
 * The body does not read name. Every caller passes a string for it ("Player", "File Loading",
 * "EventManager", ...) and 0 or 1 for arg2, which the body stores as a word (its int type is
 * inferred); the callers pass objects of several classes as owner, and the body only stores the
 * pointer. */
bool fn_8025D1C4(InitManager *manager, void *owner, int arg2, const char *name);
/* Frees the record whose pointer at 0x4 is owner: clears its byte at 0x0 and returns true, or
 * returns false when no record in use holds owner (behaviour from its body; the result type is
 * inferred as for fn_8025D1C4). */
bool fn_8025D144(InitManager *manager, void *owner);
}

#endif
