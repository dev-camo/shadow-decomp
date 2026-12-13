#ifndef GAME_TMOVIEMANAGER_H
#define GAME_TMOVIEMANAGER_H

#include "CRI/mwsfd.h"
#include "Game/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* TMovieManager (class name from RTTI; vtable at USA (GUPE8P) 0x8051CDDC), a Task subclass. Beyond
 * the Task base (0x00..0x28), only the copy of the current Sofdec frame record that the update
 * (0x80036B0C) keeps and StageSequence::MovieTest::phaseImpl::Draw and StageMovie::Draw read is
 * mapped (0xA0 in USA, 0xA8 in Japan and PAL); the native lifetime is not recovered. */
class TMovieManager : public Task {
  public:
#if defined(VERSION_GUPE8P)
    /* 0x028 */ u8 field_0x028[0xA0 - 0x28];
#else
    /* 0x028 */ u8 field_0x028[0xA8 - 0x28];
#endif
    /* 0x0A0 (USA) / 0x0A8 (JP/PAL) */ MWS_FRM m_frame; /* name inferred */

  private:
    /* Reconstruction safeguards: only borrowed through lbl_805EE0B0; native construction,
     * copying, assignment, and destruction are not recovered. */
    TMovieManager();
    TMovieManager(const TMovieManager &);
    TMovieManager &operator=(const TMovieManager &);
    ~TMovieManager();
};
/* The size fn_80036E78 allocates (0x8003714C in USA). */
#if defined(VERSION_GUPE8P)
CHECK_SIZEOF(TMovieManager, 0x130);
#else
CHECK_SIZEOF(TMovieManager, 0x138);
#endif

/* The TMovieManager instance: fn_80036E78 stores the new object here (0x80037194). The destructor
 * (0x80036D68), fn_80036E78 and fn_8003727C store 0 here on other paths. Name and defining file
 * unknown. */
extern TMovieManager *lbl_805EE0B0;

extern "C" {
/* Starts Sofdec playback of SFD file path (requires NUL-terminated path); returns true if a
 * TMovieManager was created and stored in lbl_805EE0B0 (behavior inferred from callers). */
bool fn_80036E78(const char *path, int arg1, int arg2, int arg3);
/* Draws the active movie frame (requires lbl_805EE0B0 non-null; behavior inferred from callers). */
void fn_80036570(int arg0, int arg1, float arg2, float arg3);
}

#endif
