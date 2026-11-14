#ifndef GAME_UNKMANAGER_800CB69C_H
#define GAME_UNKMANAGER_800CB69C_H

#include <dolphin/types.h>

/* The manager returned by fn_800CB69C holds a table of 256 eight-byte entries whose first word is a
 * state that gadgets read and set by id (for example the electric circuit switches). Its class and
 * the original function names are unknown. */
class UnkManager_800CB69C;

extern "C" {
/* Returns the manager, constructing it on first use (behaviour inferred). */
UnkManager_800CB69C *fn_800CB69C(void);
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
}

#endif
