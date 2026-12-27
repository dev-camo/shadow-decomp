#ifndef GAME_STAGEMOVIE_H
#define GAME_STAGEMOVIE_H

#include "Game/StageManager.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Render;
struct RednerDrawArgs;

/* StageMovie (class name from RTTI, base StageBase::Base, vtable at USA 0x80558478): 0x58-byte
 * SFD cutscene movie playback session (constructor USA 0x802D2E4C). */
class StageMovie : public StageBase::Base {
  public:
    class SubtitlePlayer;

    /* Constructs a movie playback session for path (must be a NUL-terminated string of at most 31
     * bytes; intended format "E%04d.sfd"). path is copied into m_filename[32] via strcpy unchecked,
     * and both SubtitlePlayer and StartMovie call sscanf(path, "E%04d.sfd", ...) without checking
     * its return value, leaving eventId/m_eventId uninitialized when the scan makes no assignment
     * (callers must pass a path for which the scan assigns the event ID). Initializes m_startDelay
     * = 2, m_unskippable = true, m_state = 0, allocates the 0xC-byte SubtitlePlayer (loading
     * "Movie" message data and "event/event%04d.scr"; Draw() requires m_subtitles non-null and any
     * loaded script buffer to contain `count` complete 0x80-byte entries starting at offset 0x188),
     * calls NowLoading::Hide(), and sets UnkManager_80109D64::Instance()->m_useCutsceneLayout = 1
     * (requires UnkManager_80109D64::Instance() non-null). */
    explicit StageMovie(const char *path);
    /* Finishes the TMovieManager when there is one, clears
     * UnkManager_80109D64::Instance()->m_useCutsceneLayout = 0, destroys m_subtitles (freeing any
     * loaded script and calling UnkManager_80109D64::Instance()->Close()), and releases m_layer.
     * The bound draw callback holds a raw StageMovie * and must not outlive ~StageMovie(). */
    virtual ~StageMovie();
    /* Advances movie playback (states 0, 1 and 4 return EndMode::Running; states 2, 3 and any other
     * return EndMode::Movie):
     * - state 0: counts down m_startDelay to 0, then calls StartMovie() (which scans m_eventId from
     *   m_filename without checking sscanf; on fn_80036E78 success requires live save data
     *   UnkObject_800BB74C::Instance(), a live render layer from
     *   CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteBack)), and on the
     *   tracked-movie path EventMovieManager::GetMovieBit(m_eventId) != -1 requires 0 <= movieBit <
     *   256 for unchecked 256-bit bitset indexing); on success enters state 1 (fading in via
     *   fn_80173834(0.0f, 1)) or state 4 (m_fadeDelay = 0.5f) for event 1001 (0x3E9); on failure
     *   increments m_retryCount and enters state 2 once > 100.
     * - state 1: while lbl_805EE0B0 is live, finishes it if m_forceStop is set or (!m_unskippable
     *   && (UnkObjectSingleton_80051734::Instance()->m_states[4].pressed & 0x400) == 0x400;
     *   requires UnkObjectSingleton_80051734::Instance() non-null when skippable); once
     *   lbl_805EE0B0 is null, enters state 3 and returns EndMode::Movie.
     * - state 4: counts down m_fadeDelay by g_gameState.frameTime.character.time; when <= 0.0f,
     *   calls fn_80173834(0.0f, 1) and enters state 1. */
    virtual StageBase::EndMode::Id Update();
    /* Requests early stop by setting m_forceStop = true (honored on the next state-1 update). */
    virtual void RequestExit();

  private:
    bool StartMovie();
    void Draw(RednerDrawArgs &args);

    /* 0x08 */ boost::shared_ptr<Render> m_layer;             /* name inferred */
    /* 0x10 */ s32 m_curFrame;                                /* name inferred */
    /* 0x14 */ s32 m_prevFrame;                               /* name inferred */
    /* 0x18 */ bool m_unskippable;                            /* name inferred */
    /* 0x1C */ s32 m_eventId;                                 /* name inferred */
    /* 0x20 */ char m_filename[0x20];                         /* name inferred */
    /* 0x40 */ s32 m_startDelay;                              /* name inferred */
    /* 0x44 */ s32 m_retryCount;                              /* name inferred */
    /* 0x48 */ bool m_forceStop;                              /* name inferred */
    /* 0x4C */ float m_fadeDelay;                             /* name inferred */
    /* 0x50 */ s32 m_state;                                   /* name inferred */
    /* 0x54 */ boost::scoped_ptr<SubtitlePlayer> m_subtitles; /* name inferred */
};
CHECK_SIZEOF(StageMovie, 0x58);

#endif
