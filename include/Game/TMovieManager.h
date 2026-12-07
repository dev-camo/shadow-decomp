#ifndef GAME_TMOVIEMANAGER_H
#define GAME_TMOVIEMANAGER_H

#include "Game/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* TMovieManager (class name from RTTI; vtable at USA (GUPE8P) 0x8051CDDC), a Task subclass. Beyond
 * the Task base (0x00..0x28), only the Sofdec frame-info fields read by
 * StageSequence::MovieTest::phaseImpl::Draw and StageMovie::Draw (0xA4..0x12C in USA, shifted by
 * +0x8 to 0xAC..0x134 in Japan and PAL) are mapped; the full object size and native lifetime are
 * not recovered. */
class TMovieManager : public Task {
  public:
#if defined(VERSION_GUPE8P)
    /* 0x028 */ u8 field_0x028[0xA4 - 0x28];
#else
    /* 0x028 */ u8 field_0x028[0xAC - 0x28];
#endif
    /* 0x0A4 (USA) / 0x0AC (JP/PAL) */ s32 m_frmid; /* name from MovieTest ("frmid") */
    /* 0x0A8 / 0x0B0 */ u8 field_0x0A8[0x4];
    /* 0x0AC / 0x0B4 */ s32 m_width;  /* name from MovieTest ("width") */
    /* 0x0B0 / 0x0B8 */ s32 m_height; /* name from MovieTest ("height") */
    /* 0x0B4 / 0x0BC */ s32 m_xMb;    /* name from MovieTest ("x_mb") */
    /* 0x0B8 / 0x0C0 */ s32 m_yMb;    /* name from MovieTest ("y_mb") */
    /* 0x0BC / 0x0C4 */ u8 field_0x0BC[0x4];
    /* 0x0C0 / 0x0C8 */ s32 m_fps;         /* name from MovieTest ("fps") */
    /* 0x0C4 / 0x0CC */ s32 m_fno;         /* name from MovieTest ("fno") */
    /* 0x0C8 / 0x0D0 */ s32 m_time;        /* name from MovieTest ("time") */
    /* 0x0CC / 0x0D4 */ s32 m_tunit;       /* name from MovieTest ("tunit") */
    /* 0x0D0 / 0x0D8 */ s32 m_concatCnt;   /* name from MovieTest ("concat_cnt") */
    /* 0x0D4 / 0x0DC */ s32 m_fnoPerFile;  /* name from MovieTest ("fno_per_file") */
    /* 0x0D8 / 0x0E0 */ s32 m_timePerFile; /* name from MovieTest ("time_per_file") */
    /* 0x0DC / 0x0E4 */ s32 m_errcnt;      /* name from MovieTest ("errcnt") */
    /* 0x0E0 / 0x0E8 */ s32 m_rcvcnt;      /* name from MovieTest ("rcvcnt") */
    /* 0x0E4 / 0x0EC */ u8 field_0x0E4[0x4];
    /* 0x0E8 / 0x0F0 */ s32 m_usrdatsize; /* name from MovieTest ("usrdatsize") */
    /* 0x0EC / 0x0F4 */ u8 field_0x0EC[0x40];
    /* 0x12C / 0x134 */ s32 m_sudSize; /* name from MovieTest ("sud_size") */

  private:
    /* Reconstruction safeguards: only borrowed through lbl_805EE0B0; native construction,
     * copying, assignment, and destruction are not recovered. */
    TMovieManager();
    TMovieManager(const TMovieManager &);
    TMovieManager &operator=(const TMovieManager &);
    ~TMovieManager();
};
/* Checks only the mapped prefix up to m_sudSize, not the full TMovieManager size. */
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
