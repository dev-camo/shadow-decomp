#ifndef GAME_UNKMANAGER_801D3140_H
#define GAME_UNKMANAGER_801D3140_H

#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

/* 0xC-byte POD entry stored in UnkManager_801D3140's std::vector (element size 0xC from
 * vector::max_size() = 0x15555555 and the 3-word copy in allocator::construct; fields unknown). */
struct UnkEntry_801D3140 {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u32 field_0x8;
};
CHECK_SIZEOF(UnkEntry_801D3140, 0xC);

/* 0xC-byte singleton container holding a std::vector<UnkEntry_801D3140> reserved to 16 entries
 * (placeholder name; original class name unknown). */
class UnkManager_801D3140 {
  public:
    UnkManager_801D3140() {
        m_entries.reserve(0x10);
    }
    ~UnkManager_801D3140() {}

    /* 0x00 */ std::vector<UnkEntry_801D3140> m_entries;
};
CHECK_SIZEOF(UnkManager_801D3140, 0xC);

extern "C" {
/* Clears manager->m_entries (USA 0x8025D6FC; requires manager to be non-null). */
void fn_8025D6FC(UnkManager_801D3140 *manager);
/* Populates manager->m_entries for the transition from prevStage to nextStage (USA 0x8025D504;
 * requires manager to be non-null). */
void fn_8025D504(UnkManager_801D3140 *manager, s32 prevStage, s32 nextStage);
/* Looks up the goal event ID for the given parameter (USA 0x8025D2C4; requires manager non-null). */
int fn_8025D2C4(UnkManager_801D3140 *manager, int arg1);
/* Sets field_0x8 = value on every entry in manager->m_entries (USA 0x8025D38C; requires manager
 * to be non-null). */
void fn_8025D38C(UnkManager_801D3140 *manager, s32 value);
/* Searches manager->m_entries for an entry matching filter, copies it to outEntry (erasing it
 * when pop is true), and returns true if found (USA 0x8025D41C; requires manager to be non-null;
 * outEntry may be null, then nothing is copied). */
bool fn_8025D41C(UnkManager_801D3140 *manager, UnkEntry_801D3140 *outEntry, int filter, bool pop);
/* Returns whether fn_8025D41C finds an entry in the manager with no output, filter 0 and no pop
 * (USA 0x8025DD20; behaviour from its body). */
bool fn_8025DD20(void);
}

#endif
