#ifndef GAME_UNKMANAGER_80117514_H
#define GAME_UNKMANAGER_80117514_H

#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class TMessageDisp;

/* The 0x38-byte object that UnkManager_80117514 owns (placeholder name after its constructor at
 * USA (GUPE8P) 0x802E5B74); defined in Game/UnkManager_80117514.cpp. */
class UnkObject_802E5B74;

/* The object that the singleton accessor Sonicteam::System::Singleton<UnkManager_80117514, ...>::
 * Instance (USA (GUPE8P) 0x80117514, kept in Game/SavePoint.cpp and called from other units)
 * returns (placeholder name after that address; the original class is unknown). Its constructor
 * (0x802E5B2C) stores a new UnkObject_802E5B74 at 0x0, or null when the allocation fails; its
 * destructor (0x802E5A5C) deletes that object (invoking UnkObject_802E5B74::~UnkObject_802E5B74)
 * and clears the pointer when it is not null. */
class UnkManager_80117514 {
  public:
    UnkManager_80117514();
    ~UnkManager_80117514();

    /* 0x0 */ UnkObject_802E5B74 *field_0x0;
};
CHECK_SIZEOF(UnkManager_80117514, 0x4);

extern "C" {
/* True when the float at 0x18 of the object that the manager's first word points to equals 0,
 * without a null check (behaviour inferred from its body; meaning unknown). */
bool fn_802E5810(UnkManager_80117514 *manager);
/* Resets the state fields of manager->field_0x0 (field_0x8 = -1, field_0xC = -2, field_0x2C = 1,
 * field_0x18 = 0.0f, field_0x1C = 0) without a null check (USA 0x802E582C). NowLoading calls it
 * when it shows the loading screen. */
void fn_802E582C(UnkManager_80117514 *manager);
/* Stores id at 0x8 and arg2 and arg3 at 0x30 and 0x34 of manager->field_0x0, for ids 0x45 to 0x48
 * always and for other ids only when field_0x8 != field_0xC (USA 0x802E585C; requires manager and
 * manager->field_0x0 to be non-null). */
void fn_802E585C(UnkManager_80117514 *manager, int id, int arg2, int arg3);
/* Stores id at 0x8 and arg2 and arg3 at 0x30 and 0x34 of the object that the manager's first word
 * points to, for ids 0x45 to 0x48 always and for other ids only when its words at 0x8 and 0xC
 * differ. Then it returns 2 when the word at 0x4 of the 0x24-byte entry id of the table at
 * 0x805063C8 is not positive and the entry's word at 0x20 is 0; otherwise the object's word at
 * 0x14 when its word at 0xC equals id, or 0 (behaviour from its body; parameter types and
 * meanings inferred). id must be 0 to 0x4A (the 0xA8C-byte table holds 0x4B entries); it indexes
 * the table unchecked at 0x802E591C (USA). The manager's first word must point to the object.
 * TPauseManager passes 0x13 and 0x14 with its pad index and 0, and acts on the results 1 and 2. */
int fn_802E58B4(UnkManager_80117514 *manager, int id, int arg2, int arg3);
/* Resets manager->field_0x0->m_message via boost::weak_ptr::reset() (USA 0x802E5958; requires
 * manager and manager->field_0x0 to be non-null). */
void fn_802E5958(UnkManager_80117514 *manager);
/* Assigns message to manager->field_0x0->m_message via boost::weak_ptr::operator=() (USA
 * 0x802E597C; requires manager and manager->field_0x0 to be non-null). */
void fn_802E597C(UnkManager_80117514 *manager, const boost::weak_ptr<TMessageDisp> &message);
/* Creates SaveCycle::MessageDrawTask under level 16 of UnkLayerManager_80046178::Instance() and
 * stores it in manager->field_0x0->field_0x28 when that pointer is null (USA 0x802E59A0; requires
 * manager and manager->field_0x0 to be non-null). */
void fn_802E59A0(UnkManager_80117514 *manager);
}

#if !defined(VERSION_GUPE8P)
/* Japan and PAL only (0x80342284 in Japan, 0x80342AB0 in PAL; the USA build has no copy): returns
 * the word at 0x2C of each of two objects that two static pointers hold, or 0 for a null pointer,
 * combined with a bitwise or (behaviour inferred from its body; meaning unknown). */
extern "C" int fn_80342284(void);
#endif

#endif
