#ifndef GAME_UNKMANAGER_801D3140_H
#define GAME_UNKMANAGER_801D3140_H

#include <dolphin/types.h>
#include <vector>
#include "Game/Singleton.h"
#include "layout_check.h"

/* An event movie and the stage that follows it (name and field names inferred: the stage
 * sequences play "E%04d.sfd" for eventId and start StageManager(stageId) when stageId > 0). The
 * movie table of Game/fn_8025D104.cpp holds these, and entries copy them as one 8-byte block. */
struct EventMovie {
    /* 0x0 */ s32 eventId;
    /* 0x4 */ s32 stageId;
};
CHECK_SIZEOF(EventMovie, 0x8);

/* 0xC-byte entry stored in UnkManager_801D3140's std::vector: a queued event movie and the kind
 * it was queued with (0 or 1; fn_8025D41C takes 2 to accept either). */
struct UnkEntry_801D3140 {
    /* 0x00 */ EventMovie movie;
    /* 0x08 */ s32 kind; /* signed: compared with cmpw by fn_8025D41C */
};
CHECK_SIZEOF(UnkEntry_801D3140, 0xC);

/* 0xC-byte singleton container holding a std::vector<UnkEntry_801D3140> reserved to 16 entries
 * (placeholder name; original class name unknown). Its instance pointer is in the .sbss of
 * Game/fn_80174234.cpp (USA (GUPE8P) 0x805EF2C8), which only calls fn_8025D280. */
class UnkManager_801D3140 : public Sonicteam::System::Singleton<UnkManager_801D3140> {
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
/* Sets the kind of every entry in manager->m_entries to value (USA 0x8025D38C; requires manager
 * to be non-null). */
void fn_8025D38C(UnkManager_801D3140 *manager, s32 value);
/* Searches manager->m_entries for an entry matching filter, copies it to outEntry (erasing it
 * when pop is true), and returns true if found (USA 0x8025D41C; requires manager to be non-null;
 * outEntry may be null, then nothing is copied). */
bool fn_8025D41C(UnkManager_801D3140 *manager, UnkEntry_801D3140 *outEntry, int filter, bool pop);
/* Returns whether fn_8025D41C finds an entry in the manager with no output, filter 0 and no pop
 * (USA 0x8025DD20; behaviour from its body). */
bool fn_8025DD20(void);
/* Returns the bit that records event movie eventId in the save data's set of watched movies, or -1
 * when the movie has none (meaning inferred from its callers in Game/StageMovie.cpp and
 * Game/StaffRollMovies.cpp). */
int fn_8025D280(s32 eventId);
}

#endif
