#ifndef GAME_SYSTEM_DISCERROR_H
#define GAME_SYSTEM_DISCERROR_H

#include <dolphin/types.h>

/* GameCube disc-error screen and reset-button handling (DiscError.cpp; file, function and
 * global variable names inferred from bodies and callers). While a disc error lasts,
 * ShowDiscErrorScreen stops sound and movies, borrows a buffer for the IPL font, draws the drive
 * state's message in the console's language with that font and waits until the disc can be read
 * again. */

#ifdef __cplusplus
extern "C" {
#endif

/* Buffer that EffectTask allocates for its effect pool (USA (GUPE8P) 0x805F0B88). The disc-error
 * screen saves its contents to ARAM and borrows it for the IPL font when RwMalloc fails. */
extern void *g_effectPoolBuffer;
/* GetDiscErrorThreadQueue is declared in Thread.h. */

/* Installs ResetPreRetraceCallback as the VI pre-retrace callback and keeps the callback it
 * replaces. */
void InstallResetPreRetraceCallback(void);
/* The VI pre-retrace callback: notes a reset button press, then calls the replaced callback. */
void ResetPreRetraceCallback(u32 retraceCount);
/* Handles the reset button. While it is held, only notes the press. After a press, blacks out
 * the screen, stops the rumble and the sound once, and then, unless deferReset is set or the
 * memory card is busy, resets the console. When the sound manager is running and the error
 * screen is shown, that is an immediate hot reset. Otherwise it is a hot reset when no drive
 * state needs the player any more but one did within the last 8 seconds (8,000,000 microseconds),
 * and a restart if not. */
#ifdef __cplusplus
void HandleResetButton(bool deferReset);
#endif
/* The file system's error callback: for a drive state from 2 (waiting) to 6 (wrong disc), shows
 * the error screen on the file system's thread or sleeps other threads until it ends. Always
 * returns TRUE. Declared with int, the type behind the file system's RwBool and RwInt32. */
int DiscErrorFileSystemCallback(int error, void *data);
/* Shows the error screen until the drive no longer reports no disc, cover open, wrong disc,
 * retry or a fatal error. */
void CheckDiscError(void);
/* The error screen: draws the drive state's message until DVDCheckDisk succeeds, then restores
 * the borrowed memory, wakes the waiting threads and resumes the sound or movie. Always returns
 * 1 (the parameters are not read; both callers pass 4 and 0). */
s32 ShowDiscErrorScreen(s32 arg0, s32 arg1);
/* Copies the font buffer back from ARAM, unless it came from RwMalloc, in which case it frees
 * it. */
void ShutdownDiscErrorDisplay(void);
/* Prepares the error screen: turns the video back on (VISetBlack(GX_FALSE)), gets the font
 * buffer, loads the IPL font, clears the frame buffers and sets up GX to draw text. Always
 * returns 1. */
s32 InitDiscErrorDisplay(void);
/* The ARAM transfer completion callback: clears g_discErrorAramBusy. */
void DiscErrorAramCallback(u32 request);
/* Draws the message for a drive state (status) in a language and shows the frame. language must
 * be 0 to 6: 0 is Japanese, 1 to 6 the six message arrays (English, German, French, Spanish,
 * Italian, Dutch); it is not range-checked. */
void DrawDiscErrorMessage(s32 status, s32 language);
/* Draws text centred in the video mode, moved by (x, y): the widest line and the total height
 * centre the block, and every line starts at the same left edge. A space advances half the
 * font's width. */
void DrawDiscErrorText(const char *text, u32 color, s32 x, s32 y);
/* Draws one glyph cell of the loaded font sheet at (x, y), from texel (s, t). */
void DrawDiscErrorGlyph(s32 x, s32 y, s32 s, s32 t, u32 color);
/* Loads a font sheet image as texture 0 and its texel scale as texture matrix 0. */
void LoadDiscErrorFontTexture(void *image);
/* Copies the frame to the next frame buffer, shows it and swaps the buffers. */
void PresentDiscErrorFrame(void);
/* Invalidates the vertex cache and all textures. */
void InvalidateDiscErrorCache(void);
/* Allocates the ARAM block for the font buffer. */
void AllocDiscErrorAramBuffer(void);
/* Remembers the current thread and initializes the thread queues. */
void InitDiscErrorThreads(void);

#ifdef __cplusplus
}
#endif

#endif
