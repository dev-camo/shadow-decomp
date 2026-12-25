#ifndef GAME_UNKMANAGER_800CB69C_H
#define GAME_UNKMANAGER_800CB69C_H

#include "Game/Singleton.h"
#include "Game/UnkBitFlags_80014E04.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* One entry of the manager's table (placeholder name after its constructor at 0x80169310). */
struct UnkEntry_80169310 {
    UnkEntry_80169310() : state(0), flags(0) {}

    /* 0x0 */ u32 state;
    /* 0x4 */ UnkBitFlags_80014E04 flags;
};
CHECK_SIZEOF(UnkEntry_80169310, 0x8);

/* A table of 256 eight-byte entries whose first word is a state that gadgets read and set by id
 * (for example the electric circuit switches). Placeholder name after its accessor, USA (GUPE8P)
 * 0x800CB69C; the class has no RTTI and the original function names are unknown. */
class UnkManager_800CB69C : public Sonicteam::System::Singleton<UnkManager_800CB69C> {
  public:
    /* Matching workaround: this empty constructor is inferred. CreateStatic's Create (0x800CB6D0)
     * constructs the object with no code, and without a constructor the compiler expands Create in
     * the accessor. Revisit when a source for the original class is found. */
    UnkManager_800CB69C() {}
    /* Does nothing (0x800CB71C): the table is deleted by fn_80169258. */
    ~UnkManager_800CB69C() {}

    /* 0x0 */ UnkEntry_80169310 *m_entries;
};
CHECK_SIZEOF(UnkManager_800CB69C, 0x4);

extern "C" {
/* Returns the state of entry id, or 0 when there is no table or id is outside 0-255 (behaviour
 * inferred). */
u32 fn_8016904C(UnkManager_800CB69C *manager, int id);
/* Sets the state of entry id and bit 0 of the flag word after it; ignored when there is no table
 * or id is outside 0-255 (behaviour inferred). */
void fn_8016907C(UnkManager_800CB69C *manager, int id, u32 state);
/* Sets the state of entry id; ignored when there is no table or id is outside 0-255 (behaviour
 * inferred). */
void fn_801690D0(UnkManager_800CB69C *manager, int id, u32 state);
/* Sets bit 1 of the flag word of every entry whose bit 0 is set; does nothing when there is no
 * table (behaviour from its body). */
void fn_801690F8(UnkManager_800CB69C *manager);
/* Deletes the manager's table and clears its pointer; fn_801692A0 allocates a new table of 256
 * entries, constructed by 0x80169310 (behaviour from their bodies). */
void fn_80169258(UnkManager_800CB69C *manager);
void fn_801692A0(UnkManager_800CB69C *manager);
/* SetManager::Continue calls the first, SetManager::Restart the second (defined in
 * Game/fn_8016904C.cpp). */
void fn_80169174(UnkManager_800CB69C *manager);
void fn_801691F4(UnkManager_800CB69C *manager);
}

#endif
