#ifndef GAME_FN_8032BAE0_H
#define GAME_FN_8032BAE0_H

#include <dolphin/types.h>

/* The disc error screen and the reset button handling (Game/fn_8032BAE0.cpp). While a disc error
 * lasts, fn_8032BE74 stops the game's sound and movies, borrows a buffer for the IPL font, draws
 * the drive state's message in the console's language with that font and waits until the disc
 * can be read again. All names are placeholders; the behaviour comes from the bodies. */

#ifdef __cplusplus
extern "C" {
#endif

/* The buffer that EffectTask allocates for its effect pool (USA (GUPE8P) 0x805F0B88; the g_unk
 * prefix keeps it apart from other regions' lbl_805F0B88). The error screen saves it to ARAM and
 * borrows it for the font when RwMalloc fails. */
extern void *g_unk805F0B88;
/* fn_8032BAE0 is declared in Game/Thread.h. */

/* Installs fn_8032BB24 as the VI pre-retrace callback and keeps the callback it replaces. */
void fn_8032BAF8(void);
/* The pre-retrace callback: notes a reset button press, then calls the replaced callback. */
void fn_8032BB24(u32 retraceCount);
/* Handles the reset button. While it is held, only notes the press. After a press, blacks out
 * the screen, stops the rumble and the sound once, and then, unless deferReset is set or the
 * memory card is busy, resets the console. When the sound manager is running and the error
 * screen is shown, that is an immediate hot reset. Otherwise it is a hot reset when a drive
 * state needed the player within the last 8,000,000 ticks, and a restart if not. */
#ifdef __cplusplus
void fn_8032BB78(bool deferReset);
#endif
/* The file system's error callback: for a drive state from 2 (waiting) to 6 (wrong disc), shows
 * the error screen on the file system's thread or sleeps other threads until it ends. Always
 * returns TRUE. Declared with int, the type behind the file system's RwBool and RwInt32. */
int fn_8032BD7C(int error, void *data);
/* Shows the error screen until the drive no longer reports no disc, cover open, wrong disc,
 * retry or a fatal error. */
void fn_8032BDEC(void);
/* The error screen: draws the drive state's message until DVDCheckDisk succeeds, then restores
 * the borrowed memory, wakes the waiting threads and resumes the sound or movie. Always returns
 * 1 (the parameters are not read; both callers pass 4 and 0). */
s32 fn_8032BE74(s32 arg0, s32 arg1);
/* Copies the font buffer back from ARAM, unless it came from RwMalloc, in which case it frees
 * it. */
void fn_8032C0F4(void);
/* Prepares the error screen: turns the video back on (VISetBlack(GX_FALSE)), gets the font
 * buffer, loads the IPL font, clears the frame buffers and sets up GX to draw text. Always
 * returns 1. */
s32 fn_8032C190(void);
/* The ARAM transfer callback: clears g_unk805F0BAC. */
void fn_8032C594(u32 request);
/* Draws the message for a drive state (status) in a language and shows the frame. language must
 * be 0 to 6: 0 is Japanese, 1 to 6 the six message arrays (English, German, French, Spanish,
 * Italian, Dutch); it is not range-checked. */
void fn_8032C5A0(s32 status, s32 language);
/* Draws text centred in the video mode, moved by (x, y): the widest line and the total height
 * centre the block, and every line starts at the same left edge. A space advances half the
 * font's width. */
void fn_8032C8CC(const char *text, u32 color, s32 x, s32 y);
/* Draws one glyph cell of the loaded font sheet at (x, y), from texel (s, t). */
void fn_8032CA68(s32 x, s32 y, s32 s, s32 t, u32 color);
/* Loads a font sheet image as texture 0 and its texel scale as texture matrix 0. */
void fn_8032CB3C(void *image);
/* Copies the frame to the next frame buffer, shows it and swaps the buffers. */
void fn_8032CC30(void);
/* Invalidates the vertex cache and all textures. */
void fn_8032CC84(void);
/* Allocates the ARAM block for the font buffer. */
void fn_8032CCA8(void);
/* Remembers the current thread and initializes the thread queues. */
void fn_8032CCFC(void);

#ifdef __cplusplus
}
#endif

#endif
