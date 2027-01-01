#ifndef GAME_SYSTEM_MOVIEMANAGER_H
#define GAME_SYSTEM_MOVIEMANAGER_H

#include "CRI/crimwsfd.h"
#include "Game/System/Task.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Called by the TMovieManager destructor with the argument given to PlayMovie (type inferred: the
 * destructor passes the stored argument as the only argument). */
typedef void (*TMovieManagerCallback)(void *arg);

/* TMovieManager (class name from RTTI; vtable at USA (GUPE8P) 0x8051CDDC), the task that shows a
 * Sofdec movie: PlayMovie creates the player and this task, Update decodes the current frame into a
 * ring of textures, and DrawMovie draws the newest texture as a screen quad. There is one instance
 * at a time (g_movieManager). */
class TMovieManager : public Task {
  public:
    /* Inline (expanded in PlayMovie, no out-of-line copy). Outside the USA it also saves
     * g_gameState.frameTime.noFrameWait and sets it, so that the game does not wait for its frame
     * period while the movie plays (meaning of the flag from UpdateFrameTime); the destructor
     * restores it. This holds for both consoles: the PS2's releases for Japan, Europe and Korea
     * allocate 0x10 bytes more than the one for the USA. */
    TMovieManager(Task *parent, TMovieManagerCallback callback, void *callbackArg);
    virtual ~TMovieManager();
    /* Copies the current frame into the next texture of the ring and finishes the task when the
     * movie has ended or failed (if m_finishAtEnd is set). */
    virtual void Update(float dt);

    /* Creates the texture ring on the first frame, then decodes frame into the next texture (name
     * inferred, USA 0x800367A8). frame must be a frame mwPlyGetCurFrm returned (unchecked). */
    void UploadFrame(MwsfdFrmObj *frame);

    /* 0x028 */ RwRaster *m_rasters[2]; /* the texture ring; the size mode says how many are used */
    /* 0x030 */ RwIm2DVertex m_vertices[4]; /* the screen quad as a triangle strip */
    /* 0x090 */ bool m_finishAtEnd;         /* name inferred; always set by the constructor */
    /* 0x094 */ int m_rasterIndex;          /* the texture holding the newest frame */
    /* 0x098 */ TMovieManagerCallback m_callback;
    /* 0x09C */ void *m_callbackArg;
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    /* 0x0A0 */ bool m_savedNoFrameWait;    /* name inferred */
    /* 0x0A1 */ u8 field_0xA1[0xA8 - 0xA1]; /* not accessed in this file */
#endif
    /* the last frame shown (name inferred) */
    /* 0x0A0 (USA) / 0x0A8 (JP/PAL) */ MwsfdFrmObj m_frame;
};
/* The size PlayMovie allocates (0x8003714C in USA). */
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
CHECK_SIZEOF_GC(TMovieManager, 0x130);
CHECK_SIZEOF_PS2(TMovieManager, 0x1D0);
#else
CHECK_SIZEOF_GC(TMovieManager, 0x138);
CHECK_SIZEOF_PS2(TMovieManager, 0x1E0);
#endif

/* The greatest size of a movie's pictures, which selects the settings of the player (names
 * inferred). All callers of PlayMovie pass MOVIE_SIZE_640X480. */
enum MovieSize { MOVIE_SIZE_640X480, MOVIE_SIZE_256X256, MOVIE_SIZE_128X128, MOVIE_SIZE_COUNT };

/* The TMovieManager instance, or null when no movie plays (defined in MovieManager.cpp). */
extern TMovieManager *g_movieManager;

/* The names of the functions below are inferred from their bodies. PlayMovie needs the library that
 * InitializeMovieSystem prepared, and SetMovieVolume the player that PlayMovie created (both
 * unchecked). DrawMovie, PauseMovie, ResumeMovie and IsMoviePaused do nothing while no movie
 * plays. */
/* Prepares the Sofdec library for a display refresh rate of 50 Hz (refreshMode 1) or 59.94 Hz
 * (any other value) and makes parent the parent of later movie tasks. Returns true. */
bool InitializeMovieSystem(Task *parent, int refreshMode);
/* Finishes the movie task, if any, and shuts the Sofdec library down. */
void FinalizeMovieSystem(void);
/* Starts playing the SFD file path (NUL-terminated, at most 31 characters), whose pictures are at
 * most as big as size, and creates the movie task, which calls callback with callbackArg when it is
 * destroyed (callback may be null). Returns false when the file does not exist or the player cannot
 * be created. It must not be called while a movie plays: the old task is only marked finished, and
 * when it is destroyed it destroys the new player (unchecked). */
bool PlayMovie(const char *path, MovieSize size, TMovieManagerCallback callback, void *callbackArg);
/* Draws the newest movie frame scaled by scaleX and scaleY with its top left corner at (x, y).
 * Returns false when there is no movie or no frame yet. */
bool DrawMovie(int x, int y, float scaleX, float scaleY);
/* Sets the movie's volume (0.0f silent to 1.0f full, unchecked) and returns the previous one in the same
 * scale, or returns -1.0f when the movie has ended or failed. */
float SetMovieVolume(float volume);
/* Pauses a playing movie and silences it, saving its volume for ResumeMovie. */
void PauseMovie(void);
/* Resumes a paused movie with the volume PauseMovie saved. */
void ResumeMovie(void);
/* Returns whether a movie is paused (and has neither ended nor failed). Its one caller tests the
 * whole result word, so it returns BOOL. */
BOOL IsMoviePaused(void);

#endif
