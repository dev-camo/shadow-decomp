#ifndef GAME_EVENT_EVENTMOVIEMANAGER_H
#define GAME_EVENT_EVENTMOVIEMANAGER_H

#include <dolphin/types.h>
#include <vector>
#include "Game/Event/EventMovieKind.h"
#include "Game/System/Singleton.h"
#include "Game/Stage/StageId.h"
#include "layout_check.h"

/* An event movie and the stage that follows it (name and field names inferred: the stage sequences
 * play "E%04d.sfd" for eventId and start StageManager(stageNumber) when stageNumber > 0). The movie
 * table of EventMovieManager.cpp holds these, and entries copy them as one 8-byte block. */
struct EventMovie {
    /* 0x0 */ s32 eventId;
    /* 0x4 */ s32 stageNumber;
};
CHECK_SIZEOF(EventMovie, 0x8);

/* 0xC-byte entry stored in EventMovieManager's std::vector: a queued event movie and the kind it
 * was queued with (EVENT_MOVIE_PRE_STAGE or EVENT_MOVIE_POST_STAGE; GetNext takes EVENT_MOVIE_ANY
 * to accept either). */
struct EventMovieEntry {
    /* 0x00 */ EventMovie movie;
    /* 0x08 */ EventMovieKind kind;
};
CHECK_SIZEOF(EventMovieEntry, 0xC);

/* The number of an event movie in EventMovieManager.cpp's table, which is also its bit in the save
 * data's set of watched movies (names inferred). It is an enumeration because the PS2 release
 * (SLUS-21261) narrows the result of GetMovieBit to a signed byte (0x5264A0 and 0x5264BC), and its
 * callers sign-extend it at each use (0x64E624 and 0x64E64C). */
enum EventMovieBit {
    /* The movie is not in the table. */
    EVENT_MOVIE_BIT_NONE = -1,
    EVENT_MOVIE_BIT_COUNT = 86
};

/* 0xC-byte singleton container holding a std::vector<EventMovieEntry> reserved to 16 entries
 * (class, entry, and method names inferred from EventMovie, the North American Xbox release message
 * "event playback table [%04 - %04d] is missing" in Japanese at 0x46DCF8, and the callers; original
 * class name unknown). Its instance pointer is in the .sbss of EventControl.cpp (USA (GUPE8P)
 * 0x805EF2C8), which only calls GetMovieBit. In the North American Xbox release, GetGoalEventId
 * (0x226D20), SetAllKinds (0x226DC0), GetNext (0x226E50), and QueueStageMovies (0x227290) receive
 * this in ecx (Clear is inlined), while GetMovieBit (0x226CB0) takes no this pointer. */
class EventMovieManager : public Sonicteam::System::Singleton<EventMovieManager> {
  public:
    EventMovieManager() {
        m_entries.reserve(0x10);
    }
    ~EventMovieManager() {}

    /* Clears m_entries (USA (GUPE8P) 0x8025D6FC). */
    void Clear();
    /* Populates m_entries for the transition from prevStage to nextStage (USA (GUPE8P)
     * 0x8025D504). */
    void QueueStageMovies(Stage::Id prevStage, Stage::Id nextStage);
    /* Checks whether the first entry of m_entries matches filter (EVENT_MOVIE_ANY accepts any
     * kind); if so, copies it to outEntry (erasing it when pop is true) and returns true (USA
     * (GUPE8P) 0x8025D41C; outEntry may be null, then nothing is copied). */
    bool GetNext(EventMovieEntry *outEntry, EventMovieKind filter, bool pop);
    /* Sets the kind of every entry in m_entries to kind (USA (GUPE8P) 0x8025D38C). */
    void SetAllKinds(EventMovieKind kind);
    /* Returns the number of the event that plays at the goal of the current stage: the one that
     * shows Shadow with this character (CharacterId; every value but CHARACTER_SONIC to
     * CHARACTER_DOOMS_EYE means Shadow alone) and the stage's Chaos Emerald, or event 900 when
     * there is no such event. The stages for two players and the last boss have events of their
     * own. Returns 0 when the stage has no record. (USA (GUPE8P) 0x8025D2C4.) */
    int GetGoalEventId(int character);
    /* Returns the bit that records event movie eventId in the save data's set of watched movies, or
     * EVENT_MOVIE_BIT_NONE when the movie has none (USA (GUPE8P) 0x8025D280; meaning inferred from
     * its callers in StageMovie.cpp and StaffRollMovies.cpp). */
    static EventMovieBit GetMovieBit(s32 eventId);

    /* 0x00 */ std::vector<EventMovieEntry> m_entries;
};
CHECK_SIZEOF(EventMovieManager, 0xC);

#endif
